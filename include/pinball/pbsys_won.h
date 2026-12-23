// WON (World Opponent Network) internet high-score client: Pinball.exe.
// WONDLL.dll is loaded at run time and its C API resolved with GetProcAddress.
#ifndef PBSYS_WON_H
#define PBSYS_WON_H

struct WONIPAddress {                // 8 bytes (WON SDK)
    unsigned long ip;
    unsigned short port;
    unsigned short pad;
};

struct PBWonProduct {                // 16 bytes passed to WONContestDBCall
    int a, b, c, d;
};

// 16-byte block; all-zero by default (checked "all four set" when uploading).
struct PBWonStamp {
    int a, b, c, d;
    PBWonStamp() { a = 0; b = 0; c = 0; d = 0; }
};

// One high-score slot (0x60 bytes).
struct PBWonScore {
    // PBWonScore::PBWonScore (thiscall, ret 0x30; last arg unused)
    PBWonScore(int score = 0, int id = 0, PBWonStamp stamp = PBWonStamp(), int level = 0,
               short lightsOut = 0, const char* name = 0, const char* extra = 0, short rank = 0,
               int unused = 0);
    int m_score;                 // +0x00
    int m_id;                    // +0x04
    PBWonStamp m_stamp;          // +0x08 (zeroed; the stamp argument is ignored)
    int m_level;                 // +0x18 balls per game (BALLS column)
    short m_lightsOut;           // +0x1c LIGHTS OUT column
    short m_rank;                // +0x1e world rank from the WON reply (RANK column)
    char m_name[0x28];           // +0x20
    char m_extra[0x18];          // +0x48
};

// Score table for one table/contest: 4 rows x 5 entries + 3 "top" records (0x85c bytes).
struct PBWonTable {
    // PBWonTable::PBWonTable
    PBWonTable(int s0, const char* n0, const char* p0, int s1, const char* n2, const char* p2,
               int s2, const char* n1, const char* p1);
    PBWonScore m_scores[4][5];       // +0x000
    int m_ringsCount;            // +0x780 record holders (HighScoreTable::ext): most brass rings
    char m_ringsName[0x28];      // +0x784
    char m_ringsExtra[0x18];     // +0x7ac
    int m_photosCount;           // +0x7c4 most ride photos
    char m_photosName[0x28];     // +0x7c8
    char m_photosExtra[0x18];    // +0x7f0
    int m_thrillsCount;          // +0x808 most thrill points
    char m_thrillsName[0x28];    // +0x80c
    char m_thrillsExtra[0x18];   // +0x834
    char pad84c[0x85c - 0x84c];
};

// Thin wrapper over the WONDLL C API.
class PBWon {
public:
    PBWon();
    ~PBWon();
    int Init(const PBWonProduct* product, const char* community, const char* dirServers,
             const char* keyFile);
    int Shutdown();
    int CreateAccount(const char* user, const char* pw, const char* profile);
    int ContestCall(const char* user, const char* pw, void* reply, unsigned short* replySize,
                    void* data, unsigned short dataSize, int type);
    int MapError(int err);

    char m_open;                 // +0x000 (compared with 1)
    PBWonProduct m_product;      // +0x004
    struct HINSTANCE__* m_hDll;  // +0x014 (never set: Init keeps the handle in a local)
    char* m_community;           // +0x018
    WONIPAddress m_dirServers[20];   // +0x01c
    WONIPAddress m_authServers[20];  // +0x0bc
    WONIPAddress m_contestServers[20];   // +0x15c
    WONIPAddress m_profileServers[20];   // +0x1fc
    unsigned short m_numDir;     // +0x29c
    unsigned short m_numAuth;    // +0x29e
    unsigned short m_numContest; // +0x2a0
    unsigned short m_numProfile; // +0x2a2
};

// Game-side high-score client (used by pbinetscore PBInet_Connect / PBInet_NewAccount).
class PBWonScores {
public:
    PBWonScores();
    ~PBWonScores();
    int Exchange(const char* user, const char* pw, PBWonTable* in, PBWonTable* out);
    void ShowError(int err);
    void CopyName(char* dst, const char* src);

    PBWon m_won;                 // +0x000
};

void __fastcall PBShowMessage(int id);   // pbinetscore

#endif
