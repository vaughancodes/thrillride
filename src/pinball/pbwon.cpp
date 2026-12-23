// pbwon.cpp (name unknown): WON internet high-score client.  WONDLL.dll is loaded on demand;
// the WON C API is resolved by name with GetProcAddress.
// Flow: Init (directory servers -> auth + contest server lists, verifier key), then per request
// log in, make one contest DB call and close the auth handle again.
// PBWonTable/PBWonScore are the same records as HighScoreTable/HighScore (pbint.h) seen from the
// network side: m_score/m_id are the low/high halves of the 64-bit score, m_stamp the PlayTimes.
// Functions return 1 on success, negative error codes (see MapError) otherwise.
#include <windows.h>
#include <string.h>
#include "pinball/pbsys_won.h"

typedef int(__cdecl* WONFn)();
typedef void(__cdecl* WONSetFromStringFn)(WONIPAddress* addr, const char* s);
typedef int(__cdecl* WONDirQueryFn)(WONIPAddress* dirs, unsigned short numDirs, int, const char* path,
                                    const char* name, int flags, int timeout, WONIPAddress* out,
                                    unsigned short* numOut);
typedef void*(__cdecl* WONLoginFn)(int* err, WONIPAddress* auths, unsigned short numAuths,
                                   const char* user, const char* community, const char* pw, int,
                                   int timeout);
typedef int(__cdecl* WONLoadKeyFn)(const char* file);
typedef int(__cdecl* WONContestFn)(WONIPAddress* servers, unsigned short num, void* handle, int timeout,
                                   int type, PBWonProduct* product, unsigned short dataSize, void* data,
                                   unsigned short* replySize, void* reply);
typedef void(__cdecl* WONCloseFn)(void* handle);
typedef int(__cdecl* WONProfileFn)(void* handle, WONIPAddress* servers, int num,
                                   const char* profile, int timeout);

const char* g_wonDllName = "WONDLL.dll";                     // 0x00472fc0
const char* g_wonAuthPath = "/TitanServers/Auth/";           // 0x00472fd0
const char* g_wonAuthName = "AuthServer";                    // 0x00472fd4
const char* g_wonContestPath = "/TitanServers/Contest/";     // 0x00472fd8
const char* g_wonContestName = "TitanContestServer";         // 0x00472fdc
const char* g_wonProfilePath = "/TitanServers/Profile/";     // 0x00472fe0
const char* g_wonProfileName = "TitanProfileServer";         // 0x00472fe4

struct PBWonErr {
    int won;
    int result;
};
extern PBWonErr g_wonErrors[];       // 0x00472fe8, terminated by won == 100002

static WONSetFromStringFn s_WONIPAddressSetFromString;       // 0x00489750
static WONFn s_WONIPAddressSetFromStringAndPort;             // 0x00489754
static WONDirQueryFn s_WONDirQueryServerListA;               // 0x00489758
static WONLoginFn s_WONAuthLoginNewAccountA;                 // 0x0048975c
static WONFn s_WONAuthChangePasswordA;                       // 0x00489760
static WONLoginFn s_WONAuthLoginA;                           // 0x00489764
static WONLoadKeyFn s_WONAuthLoadVerifierKeyFromFileA;       // 0x00489768
static WONFn s_WONAuthLoadVerifierKeyFromRegistryA;          // 0x0048976c
static WONFn s_WONAuthSetVerifierKey;                        // 0x00489770
static WONContestFn s_WONContestDBCall;                      // 0x00489774
static WONCloseFn s_WONAuthCloseHandle;                      // 0x00489778
static WONFn s_WONInitialize;                                // 0x0048977c
static WONFn s_WONTerminate;                                 // 0x00489780
static WONProfileFn s_WONProfileCreate;                      // 0x00489784
extern int g_authDirFlags, g_contestDirFlags, g_profileDirFlags;   // 0x00489788, 0x0048978c, 0x00489790 dir-query flags
// all WON calls use a 10000 ms timeout

// Note: the extra slot is filled from name, not extra, as in the original.
// FUNCTION: PINBALL 0x00430340
PBWonScore::PBWonScore(int score, int id, PBWonStamp stamp, int level, short lightsOut,
                       const char* name, const char* extra, short rank, int unused)
    : m_score(score), m_id(id)
{
    m_level = level;
    m_lightsOut = lightsOut;
    m_rank = rank;
    if (name) {
        strncpy(m_name, name, sizeof(m_name));
        m_name[sizeof(m_name) - 1] = 0;
    } else
        m_name[0] = 0;
    if (extra) {
        strncpy(m_extra, name, sizeof(m_extra));
        m_extra[sizeof(m_extra) - 1] = 0;
    } else
        m_extra[0] = 0;
}

// The three record holders (most rings, photos, thrills): count, name, extra string.
// FUNCTION: PINBALL 0x004303d0
PBWonTable::PBWonTable(int s0, const char* n0, const char* p0, int s1, const char* n2, const char* p2,
                       int s2, const char* n1, const char* p1)
{
    m_ringsCount = s0;
    m_photosCount = s1;
    m_thrillsCount = s2;
    if (n0) {
        strncpy(m_ringsName, n0, 0x28);
        m_ringsName[0x27] = 0;
    } else
        m_ringsName[0] = 0;
    if (p0) {
        strncpy(m_ringsExtra, p0, 0x28);
        m_ringsExtra[0x27] = 0;
    } else
        m_ringsExtra[0] = 0;
    if (n1) {
        strncpy(m_photosName, n1, 0x28);
        m_photosName[0x27] = 0;
    } else
        m_photosName[0] = 0;
    if (p1) {
        strncpy(m_photosExtra, p1, 0x28);
        m_photosExtra[0x27] = 0;
    } else
        m_photosExtra[0] = 0;
    if (n2) {
        strncpy(m_thrillsName, n2, 0x28);
        m_thrillsName[0x27] = 0;
    } else
        m_thrillsName[0] = 0;
    if (p2) {
        strncpy(m_thrillsExtra, p2, 0x28);
        m_thrillsExtra[0x27] = 0;
    } else
        m_thrillsExtra[0] = 0;
}

// FUNCTION: PINBALL 0x00430530
PBWonScores::PBWonScores()
{
}

// FUNCTION: PINBALL 0x00430540
PBWonScores::~PBWonScores()
{
}

// Uploads the local scores and downloads the world table (contest call type 12).
// Request: 4 count bytes (number of scores per list with all four stamp fields set; that many
// are sent from the top of each list), then per score stamp/score/id/m_lightsOut/name (0x42 bytes), then the three record holders (count + name).
// Reply: a rank (short) for each uploaded score, stored in its m_rank, then 4x5 world scores
// (score, id, m_lightsOut, name, extra) and the three world record holders.
// DECOMP: `int size = 4;` up front (live across the allocations) puts size in the original's stack
// slot (0.984 -> 0.997); the original stores the 4 only before the request loop (every later
// position gives size a register). Score+id are copied as one 64-bit value (m_score/m_id are the
// halves of a 64-bit score): that moves both loop IVs to the original's bases (+0x1c / +0x47).
// FUNCTION: PINBALL 0x00430550
int PBWonScores::Exchange(const char* user, const char* pw, PBWonTable* in, PBWonTable* out)
{
    if (!user || !pw)
        return -10;
    char* reply;
    int size = 4;
    char* data = new char[0x878];
    if (!data)
        return -2;
    memset(data, 0, 0x878);
    reply = new char[0x878];
    if (!reply)
        return -2;
    memset(reply, '?', 0x878);
    int replySize = 0x878;
    unsigned char counts[4];
    int g, k, n;
    PBWonScore* sc;
    for (g = 0; g < 4; g++) {
        counts[g] = 0;
        for (k = 0; k < 5; k++) {
            if (in->m_scores[g][k].m_stamp.a && in->m_scores[g][k].m_stamp.b &&
                in->m_scores[g][k].m_stamp.c && in->m_scores[g][k].m_stamp.d)
                counts[g]++;
        }
    }
    char* p = data;
    *(int*)p = *(int*)counts;
    p += 4;
    for (g = 0; g < 4; g++) {
        n = counts[g];
        if (n > 0) {
            size += n * 0x42;
            k = 0;
            do {
                *(PBWonStamp*)p = in->m_scores[g][k].m_stamp;
                p += sizeof(PBWonStamp);
                *(__int64*)p = *(__int64*)&in->m_scores[g][k].m_score;
                p += 8;
                *(short*)p = in->m_scores[g][k].m_lightsOut;
                p += 2;
                strncpy(p, in->m_scores[g][k].m_name, 0x28);
                p[0x27] = 0;
                *p = 0;
                p += 0x28;
                k++;
            } while (--n);
        }
    }
    *(int*)p = in->m_ringsCount;
    p += 4;
    strncpy(p, in->m_ringsName, 0x27);
    p[0x27] = 0;
    *p = 0;
    p += 0x28;
    *(int*)p = in->m_photosCount;
    p += 4;
    strncpy(p, in->m_photosName, 0x28);
    p[0x27] = 0;
    *p = 0;
    p += 0x28;
    *(int*)p = in->m_thrillsCount;
    p += 4;
    strncpy(p, in->m_thrillsName, 0x28);
    p[0x27] = 0;
    *p = 0;
    int r = m_won.ContestCall(user, pw, reply, (unsigned short*)&replySize, data, size + 0x84, 12);
    if (r != 1) {
        delete data;
        return r;
    }
    char* q = reply;
    for (g = 0; g < 4; g++) {
        sc = in->m_scores[g];
        for (n = counts[g]; n > 0; n--) {
            sc->m_rank = *(short*)q;
            q += 2;
            sc++;
        }
    }
    for (g = 0; g < 4; g++) {
        for (k = 0; k < 5; k++) {
            sc = &out->m_scores[g][k];
            *(__int64*)&sc->m_score = *(__int64*)q;
            q += 8;
            sc->m_lightsOut = *(short*)q;
            q += 2;
            strncpy(sc->m_name, q, 0x28);
            sc->m_name[0x27] = 0;
            q += 0x28;
            strncpy(sc->m_extra, q, 0x18);
            sc->m_extra[0x27] = 0;     // DECOMP: sic: the original terminates past m_extra (0x6f into the record)
            q += 0x18;
            CopyName(sc->m_name, sc->m_extra);
        }
    }
    out->m_ringsCount = *(int*)q;
    q += 4;
    strncpy(out->m_ringsName, q, 0x28);
    out->m_ringsName[0x27] = 0;
    q += 0x28;
    strncpy(out->m_ringsExtra, q, 0x18);
    out->m_ringsExtra[0x17] = 0;
    q += 0x18;
    out->m_photosCount = *(int*)q;
    q += 4;
    strncpy(out->m_photosName, q, 0x28);
    out->m_photosName[0x27] = 0;
    q += 0x28;
    strncpy(out->m_photosExtra, q, 0x18);
    out->m_photosExtra[0x17] = 0;
    q += 0x18;
    out->m_thrillsCount = *(int*)q;
    q += 4;
    strncpy(out->m_thrillsName, q, 0x28);
    out->m_thrillsName[0x27] = 0;
    q += 0x28;
    strncpy(out->m_thrillsExtra, q, 0x18);
    out->m_thrillsExtra[0x17] = 0;
    CopyName(out->m_ringsName, out->m_ringsExtra);
    CopyName(out->m_photosName, out->m_photosExtra);
    CopyName(out->m_thrillsName, out->m_thrillsExtra);
    delete reply;
    delete data;
    return 1;
}

// Error message for err: 0x4f35 for err > 0, 0x4f35 - err for -1..-26, 0x4f36 otherwise.
// FUNCTION: PINBALL 0x00430960
void PBWonScores::ShowError(int err)
{
    if (err > 0) {
        PBShowMessage(0x4f35);
        return;
    }
    if (err > -27 && err != 0) {
        PBShowMessage(0x4f35 - err);
        return;
    }
    PBShowMessage(0x4f36);
}

// Copies up to 0x27 characters of src into dst through a terminated temporary.
// FUNCTION: PINBALL 0x004309a0
void PBWonScores::CopyName(char* dst, const char* src)
{
    char tmp[0x28];
    strncpy(tmp, src, 0x27);
    tmp[0x27] = 0;
    strncpy(dst, tmp, 0x28);
}

// FUNCTION: PINBALL 0x004309d0
PBWon::PBWon()
{
    m_open = 0;
    m_hDll = 0;
    m_community = 0;
    m_numDir = 0;
    m_numAuth = 0;
    m_numContest = 0;
    m_numProfile = 0;
}

// FUNCTION: PINBALL 0x00430a00
PBWon::~PBWon()
{
    if (m_open == 1)
        Shutdown();
}

// Loads WONDLL.dll and looks up the server lists. dirServers is a ';'-separated list of
// host:port (up to 20). Errors: -10 bad args, -23 no DLL, -13 key file, -22 no servers found.
// FUNCTION: PINBALL 0x00430a10
int PBWon::Init(const PBWonProduct* product, const char* community, const char* dirServers,
                const char* keyFile)
{
    char buf[0x800];
    if (!community || !dirServers || !keyFile)
        return -10;
    m_community = new char[strlen(community) + 1];
    if (!m_community)
        return -1;
    strcpy(m_community, community);
    m_product = *product;
    // m_hDll is never set from this handle, so Shutdown neither calls WONTerminate nor frees the DLL
    HMODULE dll = LoadLibraryA(g_wonDllName);
    if (!dll) {
        Shutdown();
        return -23;
    }
    s_WONIPAddressSetFromString = (WONSetFromStringFn)GetProcAddress(dll, "WONIPAddressSetFromString");
    s_WONIPAddressSetFromStringAndPort = (WONFn)GetProcAddress(dll, "WONIPAddressSetFromStringAndPort");
    s_WONDirQueryServerListA = (WONDirQueryFn)GetProcAddress(dll, "WONDirQueryServerListA");
    s_WONAuthLoginNewAccountA = (WONLoginFn)GetProcAddress(dll, "WONAuthLoginNewAccountA");
    s_WONAuthChangePasswordA = (WONFn)GetProcAddress(dll, "WONAuthChangePasswordA");
    s_WONAuthLoginA = (WONLoginFn)GetProcAddress(dll, "WONAuthLoginA");
    s_WONAuthLoadVerifierKeyFromFileA = (WONLoadKeyFn)GetProcAddress(dll, "WONAuthLoadVerifierKeyFromFileA");
    s_WONAuthLoadVerifierKeyFromRegistryA = (WONFn)GetProcAddress(dll, "WONAuthLoadVerifierKeyFromRegistryA");
    s_WONAuthSetVerifierKey = (WONFn)GetProcAddress(dll, "WONAuthSetVerifierKey");
    s_WONContestDBCall = (WONContestFn)GetProcAddress(dll, "WONContestDBCall");
    s_WONAuthCloseHandle = (WONCloseFn)GetProcAddress(dll, "WONAuthCloseHandle");
    s_WONInitialize = (WONFn)GetProcAddress(dll, "WONInitialize");
    s_WONTerminate = (WONFn)GetProcAddress(dll, "WONTerminate");
    s_WONProfileCreate = (WONProfileFn)GetProcAddress(dll, "WONProfileCreate");
    s_WONInitialize();
    if (strlen(dirServers) >= sizeof(buf)) {
        Shutdown();
        return -1;
    }
    strncpy(buf, dirServers, sizeof(buf));
    char* p = buf;
    char* semi = p;
    m_numDir = 0;
    while (semi && m_numDir < 20) {
        semi = strchr(p, ';');
        if (semi)
            *semi = 0;
        s_WONIPAddressSetFromString(&m_dirServers[m_numDir], p);
        m_numDir++;
        p = semi + 1;
    }
    m_numAuth = 20;
    int err = s_WONDirQueryServerListA(m_dirServers, m_numDir, 0, g_wonAuthPath, g_wonAuthName,
                                       g_authDirFlags, 10000, m_authServers, &m_numAuth);
    if (err) {
        Shutdown();
        return MapError(err);
    }
    m_numContest = 20;
    err = s_WONDirQueryServerListA(m_dirServers, m_numDir, 0, g_wonContestPath, g_wonContestName,
                                   g_contestDirFlags, 10000, m_contestServers, &m_numContest);
    if (err) {
        Shutdown();
        return MapError(err);
    }
    if (m_numContest > 0 && m_numAuth > 0) {
        if (!s_WONAuthLoadVerifierKeyFromFileA(keyFile)) {
            Shutdown();
            return -13;
        }
        m_open = 1;
        return 1;
    }
    Shutdown();
    return -22;
}

// FUNCTION: PINBALL 0x00430d80
int PBWon::Shutdown()
{
    if (m_hDll && s_WONTerminate)
        s_WONTerminate();
    if (m_hDll) {
        FreeLibrary(m_hDll);
        m_hDll = 0;
    }
    s_WONIPAddressSetFromString = 0;
    s_WONIPAddressSetFromStringAndPort = 0;
    s_WONDirQueryServerListA = 0;
    s_WONAuthLoginNewAccountA = 0;
    s_WONAuthChangePasswordA = 0;
    s_WONAuthLoginA = 0;
    s_WONAuthLoadVerifierKeyFromFileA = 0;
    s_WONAuthLoadVerifierKeyFromRegistryA = 0;
    s_WONAuthSetVerifierKey = 0;
    s_WONContestDBCall = 0;
    s_WONAuthCloseHandle = 0;
    s_WONInitialize = 0;
    s_WONTerminate = 0;
    s_WONProfileCreate = 0;
    m_numAuth = 0;
    m_numContest = 0;
    m_numDir = 0;
    m_numProfile = 0;
    if (m_community) {
        delete m_community;
        m_community = 0;
    }
    m_open = 0;
    return 1;
}

// Creates a WON account, then logs in with it to store the optional profile (email) string.
// FUNCTION: PINBALL 0x00430e40
int PBWon::CreateAccount(const char* user, const char* pw, const char* profile)
{
    int err;
    if (!user || !pw)
        return -10;
    if (!m_open)
        return -24;
    s_WONAuthLoginNewAccountA(&err, m_authServers, m_numAuth, user, m_community, pw, 0, 10000);
    if (err)
        return MapError(err);
    void* h = s_WONAuthLoginA(&err, m_authServers, m_numAuth, user, m_community, pw, 0, 10000);
    if (err)
        return 0;
    if (profile) {
        m_numProfile = 20;
        err = s_WONDirQueryServerListA(m_dirServers, m_numDir, 0, g_wonProfilePath, g_wonProfileName,
                                       g_profileDirFlags, 10000, m_profileServers, &m_numProfile);
        err = s_WONProfileCreate(h, m_profileServers, m_numProfile, profile, 10000);
    }
    if (h)
        s_WONAuthCloseHandle(h);
    return MapError(err);
}

// Logs in, sends data (at most 2000 bytes) to the contest server and receives the reply.
// FUNCTION: PINBALL 0x00430f80
int PBWon::ContestCall(const char* user, const char* pw, void* reply, unsigned short* replySize,
                       void* data, unsigned short dataSize, int type)
{
    int err;
    if (!user || !pw || !reply || !data || dataSize > 2000)
        return -10;
    if (!m_open)
        return -24;
    void* h = s_WONAuthLoginA(&err, m_authServers, m_numAuth, user, m_community, pw, 0, 10000);
    if (err)
        return MapError(err);
    err = s_WONContestDBCall(m_contestServers, m_numContest, h, 10000, type, &m_product, dataSize,
                             data, replySize, reply);
    if (h)
        s_WONAuthCloseHandle(h);
    return MapError(err);
}

// Translates a WON error code through g_wonErrors; unknown codes get the terminator's result.
// FUNCTION: PINBALL 0x00431080
int PBWon::MapError(int err)
{
    int i = 0;
    while (err != g_wonErrors[i].won && g_wonErrors[i].won != 100002)
        i++;
    return g_wonErrors[i].result;
}
