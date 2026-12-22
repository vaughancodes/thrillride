// Hand-written assembly helpers (originally an .asm module; no 16-byte alignment between them).
#include "toolbox2/tbrandom2.h"

#define TB_NAKED __declspec(naked)

// Unsigned a * b / c with a 64-bit intermediate; used to scale random numbers into a range.
// FUNCTION: PINBALL 0x00457f0e
extern "C" TB_NAKED unsigned int TBMulDivU(unsigned int a, unsigned int b, unsigned int c)
{
    __asm {
        push ebp
        mov ebp, esp
        mov eax, [ebp + 8]
        mov edx, 0
        mul dword ptr [ebp + 0xc]
        div dword ptr [ebp + 0x10]
        leave
        ret
    }
}
