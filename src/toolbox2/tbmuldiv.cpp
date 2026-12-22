// Hand-written assembly helpers (originally an .asm module; no 16-byte alignment between them).
#include "toolbox2/tbrandom2.h"

#define TB_NAKED __declspec(naked)

// Returns a * b / c with a 64-bit intermediate (signed imul/idiv), like Win32 MulDiv but truncating.
// FUNCTION: PINBALL 0x00457f00
extern "C" TB_NAKED int TBMulDiv(int a, int b, int c)
{
    __asm {
        push ebp
        mov ebp, esp
        mov eax, [ebp + 8]
        imul dword ptr [ebp + 0xc]
        idiv dword ptr [ebp + 0x10]
        leave
        ret
    }
}
