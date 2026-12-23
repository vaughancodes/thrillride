// Unnamed source file after pbswitchtable.cpp: error reporting, launch helpers
// CD check.  The original file name is unknown.
// Also: 8-bit palette fades/remaps, colour-value mapping, number formatting with thousands
// separators (European mode swaps ',' for '.'), shell/browser launch and movie playback.
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include "pinball/pbsys.h"
#include "pinball/tbbuffer.h"

static volatile bool s_inAssert;     // stops an assert inside the message box recursing
static char s_formatBuf[512];        // PBFormat result; overwritten by the next call

extern int g_bitDepth; // screen bit depth
struct PBRectU {
    int x, y, w, h;
    PBRectU(int ax, int ay, int aw, int ah) { x = ax; y = ay; w = aw; h = ah; }
    ~PBRectU() {}
};
class TBPalette {                    // 0x804 bytes
public:
    TBPalette(const TBPalette* src);
    ~TBPalette() {}
    unsigned int Match(PALETTEENTRY* pe, int first, int count);
    char hdr[0x400];
    PALETTEENTRY entries[256];       // +0x400
    int x800;
};
struct PBSurfaceC {
    virtual void Destroy();                          // +0x00 (deleting dtor slot)
    virtual void Update(PBRectU* r);                 // +0x04
    virtual void Lock(int a); virtual void Unlock(int a);
    virtual void RealizePalette(int a);                         // +0x10
    virtual void SetPalette(TBPalette* pal);         // +0x14
    char pad04[0x0c - 4];
    unsigned char* m_bits;           // +0x0c
    TBPalette* m_palette;            // +0x10
    char pad14[0x2c - 0x14];
    int m_pitch;                     // +0x2c
    int m_width;                     // +0x30
    int m_height;                    // +0x34
    int m_mode;                      // +0x38: 1 = 8-bit palettised
    void SetColor(unsigned int c);
    void UpdateAll();
};
unsigned int __fastcall PBLerpByte(unsigned int a, unsigned int b, unsigned int t, unsigned int max);

// 8-bit only: fade palette entries first..first+count-1 toward (r,g,b), the blend going from
// `from` to `to` (out of 256) in `step`s, showing a frame each step. pal itself isn't changed.
void __fastcall PBFadePalette(PBSurfaceC* buf, TBPalette* pal, int first, int count, int from,
                              int to, int step, int r, int g, int b)
{
    if (g_bitDepth != 8)
        return;
    TBPalette tmp(pal);
    int end = to + step;
    for (int v = from; v != end; v += step) {
        for (int i = 0; i < count; i++) {
            PALETTEENTRY* e = &pal->entries[first + i];
            PALETTEENTRY* d = &tmp.entries[first + i];
            d->peRed = PBLerpByte(e->peRed, r, v, 0x100);
            d->peGreen = PBLerpByte(e->peGreen, g, v, 0x100);
            d->peBlue = PBLerpByte(e->peBlue, b, v, 0x100);
        }
        buf->SetPalette(&tmp);
        buf->RealizePalette(0);
        {
            PBRectU rc(0, 0, buf->m_width, buf->m_height);
            buf->Update(&rc);
        }
        TBPumpMessages(-0x22, 1);
    }
}

// a + (b - a) * t / max, done unsigned, clamped to 255.
unsigned int __fastcall PBLerpByte(unsigned int a, unsigned int b, unsigned int t, unsigned int max)
{
    unsigned int v = (max - t) * a / max + b * t / max;
    return v > 255 ? 255 : (unsigned char)v;
}

// 8-bit only: repaint pixels that use the Windows reserved colours (0-9, 246-255) with the
// closest of entries 10..245, so a palette fade (which only touches 10..245) covers the whole
// screen.
void __fastcall PBRemapPalette(PBSurfaceC* buf, TBPalette* pal)
{
    unsigned char remap[256];
    if (buf->m_mode != 1)
        return;
    for (int i = 0; i < 256; i++) {
        remap[i] = i;
        if (i < 10 || i > 245) {
            PALETTEENTRY pe = pal->entries[i];
            remap[i] = pal->Match(&pe, 10, 0xec);
        }
    }
    for (int y = 0; y < buf->m_height; y++) {
        unsigned char* p = buf->m_bits + y * buf->m_pitch;
        for (int x = buf->m_width; x > 0; x--) {
            *p = remap[*p];
            p++;
        }
    }
    buf->UpdateAll();
}

unsigned int __fastcall PBMapColor(PBSurfaceC* s, unsigned int c);
void __fastcall SetFadeImage(int which, TBBuffer* img);
void __fastcall PBFadeScreen(TBBuffer* surf, bool unused, float speed);
void __fastcall PBInit_FlushMusic();
void __fastcall PBQueueMusic(int track, int mode, int slot);
void __fastcall PBInit_UpdateSound();
bool __fastcall PBInit_SoundBusyB();         // = PBInit_SoundBusy (caller tests al)
void __fastcall PBArle_ShadeMask(const char* fmt, int mask);
void __fastcall PBDraw_LoadBackground(const char* name);
void __fastcall PBDraw_Restore(PBRectU* r, unsigned int flags);
void __fastcall PBLight_DrawAll();
void __fastcall ResetFlippers(bool both, bool current);
void __fastcall PBPlaySound(int id, int pan, int volPct, bool b1, bool b2, int delay);
class TBInput {
public:
    static void Update();
    static int __fastcall SetCursor(unsigned int id, unsigned int prio);
};
extern TBBuffer* g_backBuf;
extern TBBuffer* g_frontBuf;

// Table API +0xe8: end-of-game screen reset. Fade to black, stop the music, wait until the
// sounds have finished (at least ~100 polls), reload the table background (<table>B.TBB),
// redraw lights and flippers, then fade back in.
void __fastcall PBApi_ResetScreen()
{
    char path[0x50];
    SetFadeImage(1, g_backBuf);
    g_backBuf->Clear(PBMapColor((PBSurfaceC*)g_backBuf, 0x1000000));
    SetFadeImage(2, g_backBuf);
    PBFadeScreen(g_backBuf, false, 4.0f);
    SetFadeImage(1, g_backBuf);
    PBInit_FlushMusic();
    PBQueueMusic(0x53, 0, -1);
    PBQueueMusic(0x54, 0, -1);
    PBQueueMusic(0x55, 0, -1);
    int i = 0;
    while (1) {
        if (!TBPumpMessages(-0x22, 1))
            PBQuit();
        TBInput::Update();
        TBInput::SetCursor((unsigned int)-1, (unsigned int)-1);
        TBInput::SetCursor(0, 0);
        PBInit_UpdateSound();
        if (!PBInit_SoundBusyB() && i > 100)
            break;
        i++;
    }
    PBArle_ShadeMask(0, 0);
    PBGetTableFilename(path, PBFormat("B.TBB"));
    TBBuffer::SetCurrent(g_frontBuf);
    PBDraw_LoadBackground(path);
    TBBuffer::SetCurrent(g_backBuf);
    {
        PBRectU r(0, 0, g_tbCurBuffer->width, g_tbCurBuffer->height);
        PBDraw_Restore(&r, 4);
        PBLight_DrawAll();
        ResetFlippers(true, false);
    }
    PBPlaySound(0xd02, 0, 100, false, false, -1);
    SetFadeImage(2, g_backBuf);
    PBFadeScreen(g_backBuf, false, 2.0f);
}

struct PBZoneU { char pad[0x114]; char dirty; };      // view of PBZone (pbtblapi.h)
struct PB3DBlock10;                                   // z-buffer block (pb3d.cpp)
struct PBZBuffer { char pad[0x10]; void* m_data; };
extern int g_numFlippers;
extern PBZoneU** g_flippers;
extern PBZBuffer* g_zbuf;
extern void* g_zBuffer;
PBZBuffer* __fastcall LoadZBuffer(const char* name);
void __fastcall FreeZBuffer(PBZBuffer* b);
void __fastcall PBArle_LoadAndDraw(const char* name, int frame);

// Table API +0xe0: swap the table art. `background` reloads <table>.TBB and marks every zone
// for redraw; `zbuf` reloads the depth buffer (<table>.ZBX); then RLE image `name` frame `frame`
// is drawn if given.
void __fastcall PBApi_LoadArt(int frame, const char* name, bool zbuf, bool background)
{
    char path[0x104];
    if (background) {
        PBGetTableFilename(path, ".TBB");
        PBDraw_LoadBackground(path);
        for (int i = 0; i < g_numFlippers; i++)
            g_flippers[i]->dirty = 1;
        PBLight_DrawAll();
    }
    if (zbuf) {
        if (g_zbuf)
            FreeZBuffer(g_zbuf);
        PBGetTableFilename(path, ".ZBX");
        g_zbuf = LoadZBuffer(path);
        if (!g_zbuf)
            PBError("Invalid game resource file. Please re-install Pinball.", true);
        else
            g_zBuffer = g_zbuf->m_data;
    }
    if (frame >= 0 && name)
        PBArle_LoadAndDraw(name, frame);
}

// Game colour value -> surface colour. Layout: bits 8..30 = high-colour value, low byte =
// palette index for 8-bit modes. Bit 31 set = no fixed index: take the RGB555 in bits 8..22
// and match it against the surface palette (entries 10..245).
unsigned int __fastcall PBMapColor(PBSurfaceC* s, unsigned int c)
{
    if (s->m_mode == 1) {
        if (c & 0x80000000) {
            PALETTEENTRY pe;
            c >>= 8;
            pe.peRed = (BYTE)((unsigned short)c >> 10) << 3;
            pe.peGreen = (BYTE)(c >> 5) << 3;
            pe.peBlue = (BYTE)c << 3;
            pe.peFlags = 0;
            if (s->m_palette)
                return s->m_palette->Match(&pe, 10, 236);
            return 0x01000000 | RGB(pe.peRed, pe.peGreen, pe.peBlue);   // PALETTERGB
        }
        return c & 0xff;
    }
    return (c >> 8) & 0x7fffff;
}

void __fastcall PBSetColor(PBSurfaceC* s, unsigned int c)
{
    s->SetColor(PBMapColor(s, c));
}

// ShellExecute "open" on target (a file relative to the game dir, or a URL). Minimising first
// gets the fullscreen window out of the way. Returns false if ShellExecute failed.
bool __fastcall PBShellOpen(const char* target, bool inGameDir, bool minimizeFirst, bool minimizeAfter)
{
    char path[260];
    if (inGameDir) {
        sprintf(path, "%s\\%s", g_gameDir, target);
        target = path;
    }
    if (minimizeFirst) {
        ShowWindow(g_tbHwnd, SW_MINIMIZE);
        TBPumpMessages(0, 0);
        Sleep(250);
        TBPumpMessages(0, 0);
    }
    if ((int)ShellExecuteA(g_tbHwnd, "open", target, 0, 0, SW_SHOWNORMAL) > 32) {   // <= 32 = error code
        if (minimizeAfter)
            ShowWindow(g_tbHwnd, SW_MINIMIZE);
        return true;
    }
    return false;
}

bool __fastcall PBLaunchBrowser(const char* url)
{
    if (PBShellOpen(url, false, true, true))
        return true;
    PBMessageBox("Unable to launch Internet Browser", "OK", 0, 0, "VerdanaB18.TBF", 0x27);
    return false;
}

unsigned long __fastcall PBTotalPhysMem()
{
    MEMORYSTATUS ms;
    GlobalMemoryStatus(&ms);
    return ms.dwTotalPhys;
}

// Shows "Internal error." with msg and "File: <name> (#line)" when cond is false. Fatal:
// minimise first (the box would be hidden behind the fullscreen display), then PBQuit.
// Always returns false.
bool __fastcall PBAssert(bool cond, bool fatal, const char* file, int line, const char* msg)
{
    if (cond || s_inAssert)
        return false;
    s_inAssert = true;
    if (fatal && g_ddBuffer != 0 && g_tbHwnd != 0)
        ShowWindow(g_tbHwnd, SW_MINIMIZE);
    char buf[1024];
    buf[0] = 0;
    if (msg)
        strcat(buf, msg);
    if (file) {
        const char* p = strrchr(file, '\\');   // strip the build path
        if (p)
            file = p + 1;
        sprintf(buf + strlen(buf), "\r\n\r\n   %s %s (#%d)\r\n", "File:", file, line);
    }
    MessageBeep(0);
    MessageBoxA(g_tbHwnd, buf, "Internal error.",
                fatal ? MB_TASKMODAL | MB_ICONHAND : MB_TASKMODAL | MB_ICONEXCLAMATION);
    if (fatal)
        PBQuit();
    s_inAssert = false;
    return false;
}

// sprintf into a shared static buffer: use the result before the next PBFormat call.
char* __cdecl PBFormat(const char* fmt, ...)
{
    vsprintf(s_formatBuf, fmt, (va_list)(&fmt + 1));
    return s_formatBuf;
}

void __fastcall PBError(const char* msg, bool fatal)
{
    PBAssert(false, fatal, 0, 0, msg);
}

// out = digits with a separator every 3 digits from the right. Returns the length of out.
int __fastcall PBAddCommas(const char* digits, char* out)
{
    int len = strlen(digits);
    int lead = len % 3;
    *out = 0;
    int groups = len / 3;
    int pos = 0;
    if (lead) {
        strncat(out, digits, lead);
        pos = lead;
    }
    for (int i = groups; i; i--) {
        if (pos) {
            TBStrCat(out, g_europeanNumbers ? "." : ",");
            len++;
        }
        strncat(out, digits + pos, 3);
        pos += 3;
    }
    return len;
}

static char s_int64Buf[32];

// val with thousands separators. Built right-aligned in buf (static one if buf is 0) and
// returned with the leading padding skipped; digits that don't fit are dropped.
char* __fastcall PBFormatInt64(char* buf, int size, __int64 val)
{
    if (!buf) {
        buf = s_int64Buf;
        size = 32;
    }
    int digits = 0;
    int i = size - 1;
    bool neg = false;
    if (val < 0) {
        neg = true;
        val = -val;
    }
    char sep = g_europeanNumbers ? '.' : ',';
    memset(buf, ' ', size);
    buf[i--] = 0;
    for (;;) {
        __int64 v = val;
        if (val == 0 && digits)
            break;
        val = v / 10;
        if (i >= 0)
            buf[i--] = (char)(v % 10) + '0';
        digits++;
        if (digits % 3 == 0 && val != 0 && i >= 0)
            buf[i--] = sep;
    }
    if (neg)
        buf[i] = '-';
    while (*buf == ' ')
        buf++;
    return buf;
}

// European mode: turn the commas in "x,000"-style numbers inside text strings into '.'.
void __fastcall PBFixDecimalPoint(char* s)
{
    if (g_europeanNumbers && s) {
        char* p;
        do {
            p = strstr(s, ",000");
            if (p)
                *p = '.';
        } while (p);
    }
}

// Pump messages until every key / mouse button flag is released (sound keeps streaming).
void __fastcall PBWaitForSounds()
{
    do {
        TBPumpMessages(0, 0);
        TBSoundIdle();
    } while (g_tbMouseLeft || g_tbMouseRight || g_tbKeyCode);
}


class TBWinBuffer : public TBBuffer {
public:
    TBWinBuffer(int w, int h, int depth, int alloc);
    void SetWindow(HWND wnd);
    char m_win[0x1c];                                  // 0x60..0x7c
};

class TBAvi {
public:
    TBAvi(HWND parent, const char* file, int x, int y, int w, int h, unsigned int flags)
    {
        memset(&m_hPal, 0, 0x30);
        m_next = s_list;
        s_list = this;
        Play(parent, file, x, y, w, h, flags);
    }
    virtual ~TBAvi();                    // toolbox2
    virtual bool Play(HWND parent, const char* file, int x, int y, int w, int h, unsigned int flags);
    virtual void Stop();
    virtual bool IsPlaying();

    static TBAvi* s_list;
    HPALETTE m_hPal;     // +0x04
    HWND m_hWnd;         // +0x08
    char m_alias[0x20];  // +0x0c
    TBAvi* m_next;       // +0x2c
    int m_closed;        // +0x30
};

int __fastcall TBSound_Suspend(unsigned int id, int on);
void TBPauseInput();
extern TBBuffer* g_overlayBuf;
extern TBBuffer* g_backBuf;
extern int g_tbKeyMods;
extern int g_detailLevel; // screen width in mm-ish units (< 0x60: half-size video)

static inline void InvalidateWhole(TBBuffer* b) { b->Invalidate(&TBRect(0, 0, b->width, b->height)); }

// Plays data\<name>.avi from the CD centred on an 800x600 black screen.
// Sound is suspended and the game's buffer detached from the window during playback. Movies
// are 640x480 ("intro" is 800x600), shown at half size when g_detailLevel < 0x60.
void __fastcall PBPlayMovie(const char* name)
{
    TBSound_Suspend(-1, 1);
    TBWinBuffer* buf = new TBWinBuffer(800, 600, g_bitDepth, 1);
    buf->SetWindow(g_tbHwnd);
    if (g_overlayBuf) {
        ((TBWinBuffer*)g_overlayBuf)->SetWindow(0);
        buf->SetPalette(g_overlayBuf->palette);
    } else if (g_backBuf && g_scoreBoard) {
        ((TBWinBuffer*)g_backBuf)->SetWindow(0);
        buf->SetPalette(g_backBuf->palette);
    }
    buf->RealizePalette(0);
    buf->Clear(0);
    buf->Invalidate(&TBRect(0, 0, buf->width, buf->height));
    delete buf;
    TBPauseInput();
    TBSoundIdle();
    while (g_tbMouseLeft || g_tbMouseRight || g_tbKeyChar || g_tbKeyMods || g_tbKeyCode) {   // wait for keys up so they don't skip the movie
        TBPumpMessages(0, 0);
        TBSoundIdle();
        if (g_tbKeyMods & 0x10) {
            g_tbKeyChar = 0;
            g_tbKeyCode = 0;
            g_tbKeyMods &= ~0x10;
        }
    }
    char path[260];
    TBStrCpy(path, "\"");
    TBStrCat(path, g_cdPath);
    TBStrCat(path, "\\data\\");
    TBStrCat(path, name);
    TBStrCat(path, ".avi");
    TBStrCat(path, "\"");
    int w = 640;
    int h = 480;
    if (!_stricmp(name, "intro")) {
        w = 800;
        h = 600;
    }
    if (g_detailLevel < 0x60) {
        w /= 2;
        h /= 2;
    }
    int x = (800 - w) / 2;
    int y = (600 - h) / 2;
    TBAvi* avi = new TBAvi(0, path, x, y, w, h, 0);   // ctor plays it to the end
    delete avi;
    if (g_overlayBuf) {
        ((TBWinBuffer*)g_overlayBuf)->SetWindow(g_tbHwnd);
        g_overlayBuf->RealizePalette(0);
        InvalidateWhole(g_overlayBuf);
    } else if (g_backBuf && g_scoreBoard) {
        ((TBWinBuffer*)g_backBuf)->SetWindow(g_tbHwnd);
        g_backBuf->RealizePalette(0);
        InvalidateWhole(g_backBuf);
    }
    TBSound_Suspend(-1, 0);
}

bool __fastcall PBFindCD(const char* volume);

// Loop until a CD with this volume label is found or the user cancels the prompt. After
// OK it polls for up to 8 s while the drive spins up. Second parameter unused.
bool __fastcall PBCheckCD(const char* volume, bool)
{
    while (1) {
        if (PBFindCD(volume))
            return true;
        if (TBMsgBox(0x31, "3D Ultra Pinball: Thrillride",
                 "The CD is required to play this game.\n\nPlease insert the 3D Ultra Pinball "
                 "Thrillride CD into your CD drive and press 'OK'.") != IDOK)
            return false;
        for (int i = 0; i < 8; i++) {
            Sleep(1000);
            if (PBFindCD(volume))
                break;
        }
    }
}

static char s_cdRoot[] = "?:\\";       // drive letter patched in by PBFindCD

// Scan drives C: onwards for a CD-ROM with the given volume label; on success g_cdPath =
// "<drive>:\THRILLRIDE". Critical-error boxes are off so empty drives don't prompt.
bool __fastcall PBFindCD(const char* volume)
{
    char label[256];
    UINT oldMode = SetErrorMode(SEM_FAILCRITICALERRORS);
    s_cdRoot[0] = 'C';
    for (DWORD drives = GetLogicalDrives() >> 2; drives; drives >>= 1) {   // >> 2: skip A: and B:
        if ((drives & 1) && GetDriveTypeA(s_cdRoot) == DRIVE_CDROM) {
            GetVolumeInformationA(s_cdRoot, label, 255, 0, 0, 0, 0, 0);
            if (!_stricmp(volume, label)) {
                SetErrorMode(oldMode);
                sprintf(g_cdPath, "%s%s", s_cdRoot, "THRILLRIDE");
                return true;
            }
        }
        s_cdRoot[0]++;
    }
    SetErrorMode(oldMode);
    return false;
}
