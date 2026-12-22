// Statically linked MSVC 6 CRT pieces that sit inside the TBL6B code range
// (fpinit.c, cmiscdat.c, toupper.c, dllcrt0.c). Built from the VC6 CRT sources' logic.
#include <windows.h>
#include <locale.h>

#pragma optimize("s", on)   // DECOMP: size-optimised codegen reproduces these CRT objects

extern "C" {
typedef void (__cdecl *PFV)(void);
extern PFV _cfltcvt_tab[6];
void __cdecl _cfltcvt(void);
void __cdecl _cropzeros(void);
void __cdecl _fassign(void);
void __cdecl _forcdecpt(void);
void __cdecl _positive(void);
int __cdecl _ms_p5_mp_test_fdiv(void);
void __cdecl _setdefaultprecision(void);
extern int _adjust_fdiv;

extern LCID __lc_handle[];
extern long __unguarded_readlc_active;
extern int __setlc_active;
void __cdecl _lock(int);
void __cdecl _unlock(int);
extern int __mb_cur_max;
extern unsigned short* _pctype;
int __cdecl _isctype(int, int);
int __cdecl __crtLCMapStringA(LCID, DWORD, LPCSTR, int, LPSTR, int, int, BOOL);
int __cdecl _toupper_lk(int c);
void __cdecl _cfltcvt_init(void);

extern unsigned int _osver, _winver, _winmajor, _winminor;
extern char* _acmdln;
extern char* _aenvptr;
extern int __proc_attached;
extern int _C_Termination_Done;
int __cdecl _heap_init(int);
void __cdecl _heap_term(void);
int __cdecl _mtinit(void);
void __cdecl _mtterm(void);
void __cdecl _freeptd(void*);
char* __cdecl __crtGetEnvironmentStringsA(void);
void __cdecl _ioinit(void);
void __cdecl _ioterm(void);
void __cdecl _setargv(void);
void __cdecl _setenvp(void);
void __cdecl _cinit(void);
void __cdecl _cexit(void);

// FP startup: install the float-format hooks, check for the Pentium FDIV bug,
// set the default x87 precision and clear pending exceptions.
// FUNCTION: TBL6B 0x10002430
// SYMBOL: __fpmath
void __cdecl _fpmath(void)
{
    _cfltcvt_init();
    _adjust_fdiv = _ms_p5_mp_test_fdiv();
    _setdefaultprecision();
    __asm fnclex
}

// No-op since the x87 status is cleared in _fpmath (kept for old callers).
// FUNCTION: TBL6B 0x10002447
// SYMBOL: __fpclear
void __cdecl _fpclear(void)
{
}

// Fill the printf/scanf float conversion table.
// FUNCTION: TBL6B 0x10002448
// SYMBOL: __cfltcvt_init
void __cdecl _cfltcvt_init(void)
{
    _cfltcvt_tab[0] = (PFV)_cfltcvt;
    _cfltcvt_tab[1] = (PFV)_cropzeros;
    _cfltcvt_tab[2] = (PFV)_fassign;
    _cfltcvt_tab[3] = (PFV)_forcdecpt;
    _cfltcvt_tab[4] = (PFV)_positive;
    _cfltcvt_tab[5] = (PFV)_cfltcvt;
}

// "C" locale: plain ASCII. Otherwise take the locale lock only while setlocale is running.
// FUNCTION: TBL6B 0x10002480
int __cdecl toupper(int c)
{
    int local_lock_flag;

    if (__lc_handle[LC_CTYPE] == 0) {
        if (c >= 'a' && c <= 'z')
            c = c - ('a' - 'A');
        return c;
    }

    InterlockedIncrement(&__unguarded_readlc_active);
    if (__setlc_active) {
        InterlockedDecrement(&__unguarded_readlc_active);
        _lock(0x13);
        local_lock_flag = 1;
    } else
        local_lock_flag = 0;

    c = _toupper_lk(c);

    if (local_lock_flag)
        _unlock(0x13);
    else
        InterlockedDecrement(&__unguarded_readlc_active);

    return c;
}

// toupper with the locale already locked; handles DBCS lead bytes via LCMapString.
// FUNCTION: TBL6B 0x100024ef
// SYMBOL: __toupper_lk
int __cdecl _toupper_lk(int c)
{
    int size;
    unsigned char inbuffer[3];
    unsigned char outbuffer[3];

    if (__lc_handle[LC_CTYPE] == 0) {
        if (c >= 'a' && c <= 'z')
            c = c - ('a' - 'A');
        return c;
    }

    if (c < 256) {
        if (!(__mb_cur_max > 1 ? _isctype(c, 2) : _pctype[c] & 2))
            return c;
    }

    if (_pctype[(unsigned char)(c >> 8 & 0xff)] & 0x8000) {
        inbuffer[0] = (unsigned char)(c >> 8 & 0xff);
        inbuffer[1] = (unsigned char)c;
        inbuffer[2] = 0;
        size = 2;
    } else {
        inbuffer[0] = (unsigned char)c;
        inbuffer[1] = 0;
        size = 1;
    }

    if (0 == (size = __crtLCMapStringA(__lc_handle[LC_CTYPE], LCMAP_UPPERCASE,
                                       (LPCSTR)inbuffer, size, (LPSTR)outbuffer, 3, 0, TRUE)))
        return c;

    if (size == 1)
        return (int)outbuffer[0];
    else
        return (int)outbuffer[0] | ((int)outbuffer[1] << 8);
}

// DLL CRT startup/shutdown (dllcrt0.c): heap, TLS, stdio, args and static constructors.
// FUNCTION: TBL6B 0x100025bb
// SYMBOL: __CRT_INIT@12
BOOL WINAPI _CRT_INIT(HANDLE hDllHandle, DWORD dwReason, LPVOID lpreserved)
{
    if (dwReason == DLL_PROCESS_ATTACH) {
        _osver = GetVersion();

        if (!_heap_init(1))
            return FALSE;

        _winminor = (_osver >> 8) & 0x00FF;
        _winmajor = _osver & 0x00FF;
        _winver = (_winmajor << 8) + _winminor;
        _osver = (_osver >> 16) & 0x00FFFF;

        if (!_mtinit()) {
            _heap_term();
            return FALSE;
        }

        _acmdln = (char*)GetCommandLineA();
        _aenvptr = (char*)__crtGetEnvironmentStringsA();

        _ioinit();
        _setargv();
        _setenvp();
        _cinit();

        ++__proc_attached;
    } else if (dwReason == DLL_PROCESS_DETACH) {
        if (__proc_attached > 0) {
            __proc_attached--;
            if (_C_Termination_Done == FALSE)
                _cexit();
            _ioterm();
            _mtterm();
            _heap_term();
        } else
            return FALSE;
    } else if (dwReason == DLL_THREAD_DETACH)
        _freeptd(NULL);

    return TRUE;
}
}
