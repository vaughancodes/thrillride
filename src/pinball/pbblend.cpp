// Unnamed source file between Supt\Crypt.cpp and pbsupt.cpp (0x0042c5c0..): 16-bit (RGB555)
// pixel blend loops, mostly inline asm, selected by alpha.  Original file name unknown.
//
// Every blender has the same shape: dst[i] = a[i]*alpha/256 + b[i]*(256-alpha)/256 for n pixels,
// alpha 0..255 weighting source a.  Loops work two pixels per dword (MMX: four per qword), so n is
// expected to be even (a multiple of 4 for the MMX path).  GetBlendFunc picks the routine.
#include <windows.h>
#include "pinball/pbsys.h"

#define HALF(x) (((x) >> 1) & 0x3def3def)   // halve two packed 555 pixels; mask drops the bit that
                                            // would shift into the next channel

// 3/4 a + 1/4 b, built from halvings (a/2 + a/4 + b/4).
// FUNCTION: PINBALL 0x0042c5c0
void __fastcall Blend75(const void* a, const void* b, void* dst, int n, int alpha)
{
    __asm {
        mov esi, a
        mov ebx, b
        mov edi, dst
        mov ecx, n
        shr ecx, 1
    next:
        mov eax, [esi]
        shr eax, 1
        and eax, 0x3def3def
        mov edx, eax
        shr edx, 1
        and edx, 0x3def3def
        add eax, edx
        mov edx, [ebx]
        shr edx, 1
        and edx, 0x3def3def
        shr edx, 1
        and edx, 0x3def3def
        add eax, edx
        mov [edi], eax
        add esi, 4
        add ebx, 4
        add edi, 4
        dec ecx
        jg next
    }
}

// (a + b) / 2.
// FUNCTION: PINBALL 0x0042c620
void __fastcall Blend50(const void* a, const void* b, void* dst, int n, int alpha)
{
    __asm {
        mov esi, a
        mov ebx, b
        mov edi, dst
        mov ecx, n
        shr ecx, 1
    next:
        mov eax, [esi]
        mov edx, [ebx]
        shr eax, 1
        shr edx, 1
        and eax, 0x3def3def
        and edx, 0x3def3def
        add eax, edx
        mov [edi], eax
        add esi, 4
        add ebx, 4
        add edi, 4
        dec ecx
        jg next
    }
}

// 1/4 a + 3/4 b: Blend75 with the sources swapped.
// FUNCTION: PINBALL 0x0042c670
void __fastcall Blend25(const void* a, const void* b, void* dst, int n, int alpha)
{
    __asm {
        mov esi, b
        mov ebx, a
        mov edi, dst
        mov ecx, n
        shr ecx, 1
    next:
        mov eax, [esi]
        shr eax, 1
        and eax, 0x3def3def
        mov edx, eax
        shr edx, 1
        and edx, 0x3def3def
        add eax, edx
        mov edx, [ebx]
        shr edx, 1
        and edx, 0x3def3def
        shr edx, 1
        and edx, 0x3def3def
        add eax, edx
        mov [edi], eax
        add esi, 4
        add ebx, 4
        add edi, 4
        dec ecx
        jg next
    }
}

// alpha ~255: straight copy of a (n pixels = n*2 bytes).
// FUNCTION: PINBALL 0x0042c6d0
void __fastcall BlendCopyA(const void* a, const void* b, void* dst, int n, int alpha)
{
    if (dst != a)
        memcpy(dst, a, n * 2);
}

// alpha ~0: straight copy of b.
// FUNCTION: PINBALL 0x0042c700
void __fastcall BlendCopyB(const void* a, const void* b, void* dst, int n, int alpha)
{
    if (dst != b)
        memcpy(dst, b, n * 2);
}

typedef void (__fastcall* BlendFn)(const void* a, const void* b, void* dst, int n, int alpha);

void __fastcall BlendMMX(const void* a, const void* b, void* dst, int n, int alpha);    // 0x0042c7d0
void __fastcall BlendAlpha(const void* a, const void* b, void* dst, int n, int alpha);  // 0x0042c8a0
bool __fastcall HasMMX();
void __fastcall BlendNone(const void* a, const void* b, void* dst, int n, int alpha);

static int s_haveMMX = -1;           // 0x00472d6c  -1 = not probed yet
extern bool g_usingMMX;              // 0x00489514
extern bool g_disableMMX;            // 0x0046f69e
// Quantised blenders indexed by alpha/51 (0, 25, 50, 75, 100% of a).
static BlendFn const s_blendSteps[5] = { BlendCopyB, Blend25, Blend50, Blend75, BlendCopyA };   // 0x004676c0

// Choose a blender for alpha (0..255) at bpp.  Near-opaque/near-clear alphas become plain copies;
// only 15-bit (555) surfaces are blended, anything else gets the no-op.  flags: 1 = don't use MMX,
// 2 = use the cheap shift-and-add steps instead of a true alpha multiply.
// FUNCTION: PINBALL 0x0042c730
BlendFn __fastcall GetBlendFunc(int alpha, int bpp, int flags)
{
    if (s_haveMMX < 0) {
        s_haveMMX = HasMMX();
        if (s_haveMMX)
            g_usingMMX = true;
    }
    if (alpha > 0xfc)
        return BlendCopyA;
    if (alpha < 3)
        return BlendCopyB;
    if (bpp != 15)
        return BlendNone;
    if (flags & 2)
        return s_blendSteps[alpha / 51];
    return s_haveMMX && !(flags & 1) ? BlendMMX : BlendAlpha;
}

// 555 channel masks, replicated for four pixels per MMX register.
static const __int64 s_maskR = 0x7c007c007c007c00;   // 0x004676a8
static const __int64 s_maskG = 0x03e003e003e003e0;   // 0x004676b0
static const __int64 s_maskB = 0x001f001f001f001f;   // 0x004676b8

// Exact alpha blend, 4 pixels per pass: per channel, b + ((a - b) * alpha >> 8).
// FUNCTION: PINBALL 0x0042c7d0
void __fastcall BlendMMX(const void* a, const void* b, void* dst, int n, int alpha)
{
    __asm {
        mov esi, a
        mov ebx, b
        mov edi, dst
        mov ecx, n
        movd mm2, alpha
        punpcklwd mm2, mm2
        punpckldq mm2, mm2
    next:
        movq mm7, [ebx]
        movq mm6, [esi]
        movq mm0, mm7
        movq mm1, mm6
        pand mm0, s_maskR
        pand mm1, s_maskR
        psrlw mm0, 10
        psrlw mm1, 10
        psubsw mm1, mm0
        pmullw mm1, mm2
        psraw mm1, 8
        paddw mm1, mm0
        psllw mm1, 10
        movq mm3, mm7
        movq mm4, mm6
        pand mm3, s_maskG
        pand mm4, s_maskG
        psrlw mm3, 5
        psrlw mm4, 5
        psubsw mm4, mm3
        pmullw mm4, mm2
        psraw mm4, 8
        paddw mm4, mm3
        psllw mm4, 5
        pand mm7, s_maskB
        pand mm6, s_maskB
        psubsw mm6, mm7
        pmullw mm6, mm2
        psraw mm6, 8
        paddw mm6, mm7
        por mm1, mm4
        por mm1, mm6
        add esi, 8
        movq [edi], mm1
        add ebx, 8
        add edi, 8
        sub ecx, 4
        jg next
    }
}

// Same result as BlendMMX in plain C, two pixels per dword.  Each 5-bit channel at bit s:
// t = b's channel, c = a's channel, out = t + (c - t) * alpha / 256.
// DECOMP: one statement per channel with plain int temps c/t; a macro expression per channel let
// the scheduler interleave the channels (0.73).
// FUNCTION: PINBALL 0x0042c8a0
void __fastcall BlendAlpha(const void* a, const void* b, void* dst, int n, int alpha)
{
    for (int i = 0; i < n; i += 2) {
        unsigned int pb = *(const unsigned int*)b;
        unsigned int pa = *(const unsigned int*)a;
        int c, t;
        unsigned int r;
        t = pb & 0x1f; c = pa & 0x1f; r = ((c - t) * alpha >> 8) + t;
        t = (pb >> 5) & 0x1f; c = (pa >> 5) & 0x1f; r |= (((c - t) * alpha >> 8) + t) << 5;
        t = (pb >> 10) & 0x1f; c = (pa >> 10) & 0x1f; r |= (((c - t) * alpha >> 8) + t) << 10;
        t = (pb >> 16) & 0x1f; c = (pa >> 16) & 0x1f; r |= (((c - t) * alpha >> 8) + t) << 16;
        t = (pb >> 21) & 0x1f; c = (pa >> 21) & 0x1f; r |= (((c - t) * alpha >> 8) + t) << 21;
        t = (pb >> 26) & 0x1f; c = (pa >> 26) & 0x1f;
        *(unsigned int*)dst = ((((c - t) * alpha >> 8) + t) << 26) | r;
        dst = (unsigned int*)dst + 1;
        a = (const unsigned int*)a + 1;
        b = (const unsigned int*)b + 1;
    }
}

#pragma warning(disable : 4035)
// CPUID feature bit 23 (MMX).  386/486 are ruled out first since they may lack CPUID; can be
// forced off with g_disableMMX.
// FUNCTION: PINBALL 0x0042c9c0
bool __fastcall HasMMX()
{
    DWORD features = 0;
    if (!g_disableMMX) {
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        if (si.dwProcessorType != PROCESSOR_INTEL_386 && si.dwProcessorType != PROCESSOR_INTEL_486) {
            __asm {
                push eax
                push ebx
                push ecx
                push edx
                mov eax, 1
                _emit 0x0f          // cpuid (not known to this assembler)
                _emit 0xa2
                mov features, edx
                pop edx
                pop ecx
                pop ebx
                pop eax
            }
            return (features >> 23) & 1;
        }
    }
    return false;
}
#pragma warning(default : 4035)

// Used for unsupported pixel depths: leaves dst alone.
// FUNCTION: PINBALL 0x0042ca20
void __fastcall BlendNone(const void* a, const void* b, void* dst, int n, int alpha)
{
}
