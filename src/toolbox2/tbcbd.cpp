// TBClipboard: clipboard access through a temp file (%TEMP%\Toolbox.cbd), so data can be
// read and written with the normal TBBFile chunk calls. Reading copies the clipboard data
// into the file on Open; writing copies the file onto the clipboard on Close. Formats other
// than "Text" are registered by name and stored with a leading u32 byte count.
#include "toolbox2/tbbmp2.h"

char* __fastcall TBFullPath(const char* dir, const char* name);    // 0x0044e350
char* __fastcall TBStrChrN(const char* s, char c);                 // 0x004332b0
char* __fastcall TBStrNCpy(char* dst, const char* src, int n);     // 0x00433140
int __fastcall TBStrCmp(const char* a, const char* b);             // 0x00433210
extern HWND g_tbHwnd;                                              // 0x00489b28

// FUNCTION: PINBALL 0x00456a70
bool TBClipboard::Open(const char* format, const char* mode)
{
    if (!mode)
        return false;
    char tmp[300];
    GetTempPathA(300, tmp);
    char* path = TBFullPath(tmp, "Toolbox.cbd");
    m_write = TBStrChrN(mode, 'r') == 0;
    m_textFile = 0;
    memset(m_format, 0, sizeof(m_format));
    TBStrNCpy(m_format, format, sizeof(m_format) - 1);
    if (!m_write) {
        if (!OpenClipboard(g_tbHwnd))
            return false;
        UINT fmt;
        if (TBStrCmp(m_format, "Text") == 0)
            fmt = CF_TEXT;
        else
            fmt = RegisterClipboardFormatA(m_format);
        HANDLE h = GetClipboardData(fmt);
        unsigned int* p = 0;
        if (h)
            p = (unsigned int*)GlobalLock(h);
        if (!p) {
            CloseClipboard();
            return false;
        }
        TBFile f;
        if (!f.Open(path, "wb")) {
            GlobalUnlock(h);
            CloseClipboard();
            return false;
        }
        if (fmt == CF_TEXT)
            f.WriteString((const char*)p, 0);
        else
            f.Write(p + 1, *p);
        f.Close();
        GlobalUnlock(h);
        CloseClipboard();
    }
    return TBFile::Open(path, mode);
}

int __fastcall TBMakeDir(const char* path);                         // 0x004580e0
char* __fastcall TBStrRChr(const char* s, char c);                  // 0x00433340
char* __fastcall TBStrCpy(char* dst, const char* src);              // 0x00433110

// FUNCTION: PINBALL 0x00456c20
int TBClipboard::Close()
{
    TBFile f;
    int r = TBFile::Close();
    char tmp[300];
    GetTempPathA(300, tmp);
    char* path = TBFullPath(tmp, "Toolbox.cbd");
    if (m_write) {
        unsigned int* p = 0;
        unsigned int n;
        HGLOBAL h;
        if (!OpenClipboard(g_tbHwnd))
            goto fail;   // DECOMP: no CloseClipboard on this path (as the original)
        if (f.Open(path, "rb")) {
            f.Seek(0, 2);
            n = f.Tell();
            f.Seek(0, 0);
            h = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, n + 4);   // +4: length prefix
            if (h)
                p = (unsigned int*)GlobalLock(h);
        }
        if (!p) {
            CloseClipboard();
        fail:
            return -1;
        }
        UINT fmt;
        if (TBStrCmp(m_format, "Text") == 0)
            fmt = CF_TEXT;
        else
            fmt = RegisterClipboardFormatA(m_format);
        if (fmt == CF_TEXT)
            f.Read(p, n);
        else
            *p = f.Read(p + 1, n);
        f.Close();
        GlobalUnlock(h);
        EmptyClipboard();
        SetClipboardData(fmt, h);
        TBMakeDir(path);
        if (m_textFile) {   // a plain-text version was written too (Toolbox.cbt): add it as CF_TEXT
            fputc(0, (FILE*)m_textFile);
            fclose((FILE*)m_textFile);
            m_textFile = 0;
            TBStrCpy(TBStrRChr(path, '.'), ".cbt");
            if (f.Open(path, "rb")) {
                f.Seek(0, 2);
                unsigned int len = f.Tell();
                f.Seek(0, 0);
                HGLOBAL t = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, len);
                if (t) {
                    void* q = GlobalLock(t);
                    if (q) {
                        f.Read(q, len);
                        f.Close();
                        GlobalUnlock(t);
                        SetClipboardData(CF_TEXT, t);
                    }
                }
            }
        }
        CloseClipboard();
    }
    TBMakeDir(path);
    return r;
}
