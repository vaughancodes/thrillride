// Span blenders for a 565 screen, plain alpha set (TBSelectBlend, 0x4486e0, puts these in the
// slots at 0x48dac8.. when the format is 565 and neither 0x1000 nor 0x2000 is set). Source art
// is 555. alpha is a float 0..1; when it is exactly 1.0 the copy/fill fast path runs, else it is
// turned into a 16.16 factor and every channel becomes dst + (src - dst) * factor.
// DECOMP: C with inline __asm; __fastcall, register params homed to locals.
typedef unsigned short TBPix16;
struct TBRGB { int r, g, b; };

extern "C" float g_tbOne;            // 0x00466400 1.0f
extern "C" float g_tbFixed565;       // 0x00474c90 65536.0f
extern "C" int g_tbBlend565Factor;   // 0x004918bc blend factor in 16.16 (per pixel for the alpha/mask blends)

// n 555 pixels onto 565 dst. At alpha 1 this is a straight 555 -> 565 conversion (red/green
// shifted up one bit, the new low green bit 0).
// FUNCTION: PINBALL 0x00457130
void __fastcall TBBlend555To565(TBPix16* src, TBPix16* dst, int n, float alpha)
{
    TBPix16* s = src;
    TBPix16* d = dst;
    if (alpha == g_tbOne) {
        __asm {
            mov ecx, n
            test ecx, ecx
            je short done1
            mov edi, d
            mov esi, s
            xor eax, eax
        loop1:
            mov ax, word ptr [esi]
            mov ebx, eax
            and eax, 0xffffffe0
            and ebx, 0x1f
            shl eax, 1
            add eax, ebx
            add esi, 2
            mov word ptr [edi], ax
            add edi, 2
            dec ecx
            jne short loop1
        done1:
        }
        return;
    }
    __asm {
        mov ebx, n
        test ebx, ebx
        je done2
        fld alpha
        fld dword ptr [g_tbFixed565]
        fmulp st(1), st
        mov esi, s
        mov edi, d
        fistp dword ptr [g_tbBlend565Factor]
        push ebp
    loop2:
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shr eax, 2
        shr ecx, 3
        and eax, 0x1f
        and ecx, 0x1f
        sub eax, ecx
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        mov ebp, eax
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 6
        shr eax, 4
        shr ecx, 5
        and eax, 0x3e
        and ecx, 0x3f
        sub eax, ecx
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        add ebp, eax
        mov al, byte ptr [esi]
        mov cl, byte ptr [edi]
        shl ebp, 5
        and eax, 0x1f
        and ecx, 0x1f
        sub eax, ecx
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        add eax, ebp
        mov word ptr [edi], ax
        add esi, 2
        add edi, 2
        dec ebx
        jne short loop2
        pop ebp
    done2:
    }
}

// Fill n 565 pixels with colour (r, g, b: 0..255 each), blended by alpha. At alpha 1 it packs the
// colour once and stores two pixels per dword.
// FUNCTION: PINBALL 0x00457220
void __fastcall TBBlendFill565(TBPix16* dst, int n, int r, int g, int b, float alpha)
{
    int c = n;
    TBPix16* d = dst;
    if (alpha == g_tbOne) {
        __asm {
            mov eax, r
            mov ecx, g
            mov edx, b
            and eax, 0xfff8
            shl eax, 5
            and ecx, 0xfffc
            or eax, ecx
            shl eax, 3
            sar edx, 3
            or eax, edx
            mov alpha, eax
            mov ebx, c
            test ebx, ebx
            je short done1
            mov ax, word ptr alpha
            mov edi, d
            shl eax, 0x10
            mov ecx, c
            mov ax, word ptr alpha
            mov ebx, ecx
            shr ecx, 1
            je short odd1
        loop1:
            mov dword ptr [edi], eax
            add edi, 4
            dec ecx
            jne short loop1
        odd1:
            test ebx, 1
            je short done1
            mov word ptr [edi], ax
        done1:
        }
        return;
    }
    __asm {
        _emit 0x56 // push esi -- DECOMP: hidden from the compiler, the original saves esi only here
        mov ebx, c
        test ebx, ebx
        je short done2
        fld alpha
        fld dword ptr [g_tbFixed565]
        fmulp st(1), st
        mov edi, d
        xor ecx, ecx
        fistp dword ptr [g_tbBlend565Factor]
    loop2:
        mov eax, r
        mov cl, byte ptr [edi + 1]
        shr eax, 3
        shr ecx, 3
        and ecx, 0x1f
        sub eax, ecx
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        _emit 0x8b
        _emit 0xf0 // mov esi, eax
        mov eax, g
        mov cx, word ptr [edi]
        shr eax, 2
        shr ecx, 5
        and ecx, 0x3f
        _emit 0xc1
        _emit 0xe6
        _emit 0x06 // shl esi, 6
        sub eax, ecx
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        _emit 0x03
        _emit 0xf0 // add esi, eax
        mov eax, b
        mov cl, byte ptr [edi]
        shr eax, 3
        and ecx, 0x1f
        sub eax, ecx
        _emit 0xc1
        _emit 0xe6
        _emit 0x05 // shl esi, 5
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        _emit 0x03
        _emit 0xc6 // add eax, esi
        mov word ptr [edi], ax
        add edi, 2
        dec ebx
        jne short loop2
    done2:
        _emit 0x5e // pop esi
    }
}

extern "C" float g_tbAlphaScale565;  // 0x00474c94 257.0039f: 0..255 alpha byte -> 16.16 factor
extern "C" int g_tbBlend565B;        // 0x004918a4 colour blue >> 3
extern "C" int g_tbBlend565G;        // 0x004918ac colour green >> 2
extern "C" int g_tbBlend565R;        // 0x004918b0 colour red >> 3
extern "C" int g_tbBlend565Count;    // 0x004918b4 remaining pixel count

// Despite the name, src is 3 bytes per pixel: a 555 pixel (bytes 0-1) and an alpha byte
// (byte 2). Each pixel blends by its own alpha * the alpha argument.
// FUNCTION: PINBALL 0x00457330
void __fastcall TBBlend555ATo565(unsigned char* src, TBPix16* dst, int n, float alpha)
{
    unsigned char* s = src;
    TBPix16* d = dst;
    __asm {
        mov ecx, dword ptr n
        test ecx, ecx
        je l4573ea
        fld alpha
        fld dword ptr [g_tbAlphaScale565]
        fmulp st(1), st
        mov esi, dword ptr s
        mov edi, dword ptr d
        mov dword ptr [g_tbBlend565Count], ecx
        xor eax, eax
        fistp dword ptr [g_tbBlend565Factor]
        push ebp
l45736a:
        mov al, byte ptr [esi + 2]
        mul dword ptr [g_tbBlend565Factor]
        mov ebx, eax
        xor eax, eax
        xor ecx, ecx
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shr eax, 2
        shr ecx, 3
        and eax, 0x1f
        and ecx, 0x1f
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        mov ebp, eax
        dec dword ptr [g_tbBlend565Count]
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 6
        shr eax, 4
        shr ecx, 5
        and eax, 0x3e
        and ecx, 0x3f
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        add ebp, eax
        mov al, byte ptr [esi]
        mov cl, byte ptr [edi]
        shl ebp, 5
        and eax, 0x1f
        and ecx, 0x1f
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        add eax, ebp
        mov word ptr [edi], ax
        mov edx, dword ptr [g_tbBlend565Count]
        add esi, 3
        xor eax, eax
        add edi, 2
        test edx, edx
        jne short l45736a
        pop ebp
    l4573ea:
    }
}

// src is an 8-bit mask (0..255 per pixel): colour is blended into each dst pixel by
// mask * alpha.
// FUNCTION: PINBALL 0x00457400
void __fastcall TBBlendMaskFill565(unsigned char* src, TBPix16* dst, TBRGB color, int n, float alpha)
{
    unsigned char* s = src;
    TBPix16* d = dst;
    TBRGB c = color;
    __asm {
        mov ecx, dword ptr n
        test ecx, ecx
        je l4574e4
        fld alpha
        fld dword ptr [g_tbAlphaScale565]
        fmulp st(1), st
        mov esi, dword ptr s
        mov edi, dword ptr d
        mov dword ptr [g_tbBlend565Count], ecx
        xor eax, eax
        mov eax, dword ptr c.r
        shr eax, 3
        mov dword ptr [g_tbBlend565R], eax
        mov eax, dword ptr c.b
        shr eax, 3
        mov dword ptr [g_tbBlend565B], eax
        fistp dword ptr [g_tbBlend565Factor]
        push ebp
        mov eax, dword ptr c.g
        shr eax, 2
        mov dword ptr [g_tbBlend565G], eax
l45746d:
        mov al, byte ptr [esi]
        mul dword ptr [g_tbBlend565Factor]
        mov ebx, eax
        xor eax, eax
        xor ecx, ecx
        mov eax, dword ptr [g_tbBlend565R]
        mov cl, byte ptr [edi + 1]
        shr ecx, 3
        and ecx, 0x1f
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        mov ebp, eax
        dec dword ptr [g_tbBlend565Count]
        mov eax, dword ptr [g_tbBlend565G]
        mov cx, word ptr [edi]
        shl ebp, 6
        shr ecx, 5
        and ecx, 0x3f
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        add ebp, eax
        mov eax, dword ptr [g_tbBlend565B]
        mov cl, byte ptr [edi]
        shl ebp, 5
        and ecx, 0x1f
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        add eax, ebp
        mov word ptr [edi], ax
        mov edx, dword ptr [g_tbBlend565Count]
        add esi, 1
        xor eax, eax
        add edi, 2
        test edx, edx
        jne short l45746d
        pop ebp
    l4574e4:
    }
}
