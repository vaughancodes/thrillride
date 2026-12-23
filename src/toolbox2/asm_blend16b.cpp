// Span blenders for a 565 screen, additive and tinted sets (TBSelectBlend, 0x4486e0: buffer
// flags 0x1000 picks 0x4574f0..0x457920, 0x2000 picks 0x457a40..0x457df0). Same four slot
// shapes as asm_blend16.cpp: 555 copy, 555 + alpha byte copy, solid fill (dst, n, r, g, b,
// alpha), 8-bit mask (mask, dst, colour, n, alpha). Colours are 0..255 per channel.
// Additive: dst = min(max, (dst + src * alpha) * 0.9) per channel.
// Tinted: the source (or fill colour) is first averaged with the tint colour at 0x474428, then
// blended over dst by alpha as in the plain set.
// DECOMP: C with inline __asm (__fastcall; MSVC homes ecx/edx into locals because the body uses
// __asm). Generated from the original instruction stream and checked with verify.py.
// The homed copies of the ecx/edx params are the s/d locals (c/d in the fills).

struct TBRGB { int r, g, b; };
extern "C" float g_tbOne;            // 0x00466400 1.0f
extern "C" int g_tbTintR;            // 0x00474428 tint colour r, g, b (0..255; 255, 255, 255 in the image)
extern "C" int g_tbTintG;            // 0x0047442c
extern "C" int g_tbTintB;            // 0x00474430
extern "C" float g_tbFixed565;       // 0x00474c90 65536.0f
extern "C" float g_tbAlphaScale565;  // 0x00474c94 257.0039f: alpha byte 0..255 -> 16.16
extern "C" float g_tbAddScale565;    // 0x00474c98 really the int 58982 = 0.9 in 16.16 (used by integer mul)
extern "C" int g_tbBlend565MaskG;    // 0x004918a0 green * alpha (mask blends)
extern "C" int g_tbBlend565B;        // 0x004918a4 colour blue >> 3
extern "C" int g_tbBlend565MaskR;    // 0x004918a8 red * alpha (mask blends)
extern "C" int g_tbBlend565G;        // 0x004918ac colour green >> 2
extern "C" int g_tbBlend565R;        // 0x004918b0 colour red >> 3
extern "C" int g_tbBlend565Count;    // 0x004918b4 pixels left
extern "C" int g_tbBlend565MaskB;    // 0x004918b8 blue * alpha (mask blends)
extern "C" int g_tbBlend565Factor;   // 0x004918bc alpha as 16.16

// Additive: n 555 pixels added onto 565 dst.
// FUNCTION: PINBALL 0x004574f0
void __fastcall TBBlendAdd555To565(void* src, void* dst, int n, float alpha)
{
    void* s = src;
    void* d = dst;
    if (alpha == g_tbOne) {
        __asm {
        mov ebx, dword ptr n
        test ebx, ebx
        je l4575b7
        mov esi, dword ptr s
        mov edi, dword ptr d
        xor eax, eax
        push ebp
    l457527:
        xor eax, eax
        xor ecx, ecx
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shr eax, 2
        shr ecx, 3
        and eax, 0x1f
        and ecx, 0x1f
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l457552
        mov eax, 0x1f
    l457552:
        mov ebp, eax
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 6
        shr eax, 4
        shr ecx, 5
        and eax, 0x3e
        and ecx, 0x3f
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x10
        cmp eax, 0x3f
        jle short l45757e
        mov eax, 0x3f
    l45757e:
        add ebp, eax
        mov al, byte ptr [esi]
        mov cl, byte ptr [edi]
        shl ebp, 5
        and eax, 0x1f
        and ecx, 0x1f
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l4575a2
        mov eax, 0x1f
    l4575a2:
        add eax, ebp
        mov word ptr [edi], ax
        add esi, 2
        xor eax, eax
        add edi, 2
        dec ebx
        jne l457527
        pop ebp
    l4575b7:
        }
        return;
    }
    __asm {
        mov ebx, dword ptr n
        test ebx, ebx
        je l457688
        fld dword ptr alpha
        fld dword ptr [g_tbFixed565]
        fmulp st(1), st
        mov esi, dword ptr s
        mov edi, dword ptr d
        fistp dword ptr [g_tbBlend565Factor]
        push ebp
    l4575e3:
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shr eax, 2
        shr ecx, 3
        and eax, 0x1f
        and ecx, 0x1f
        mul dword ptr [g_tbBlend565Factor]
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l457613
        mov eax, 0x1f
    l457613:
        mov ebp, eax
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 6
        shr eax, 4
        shr ecx, 5
        and eax, 0x3e
        and ecx, 0x3f
        mul dword ptr [g_tbBlend565Factor]
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x10
        cmp eax, 0x3f
        jle short l457648
        mov eax, 0x3f
    l457648:
        add ebp, eax
        mov al, byte ptr [esi]
        mov cl, byte ptr [edi]
        shl ebp, 5
        and eax, 0x1f
        and ecx, 0x1f
        mul dword ptr [g_tbBlend565Factor]
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l457675
        mov eax, 0x1f
    l457675:
        add eax, ebp
        mov word ptr [edi], ax
        add esi, 2
        add edi, 2
        dec ebx
        jne l4575e3
        pop ebp
    l457688:
    }
}

// Additive fill: args dst, count, r, g, b (scaled by alpha up front).
// FUNCTION: PINBALL 0x004576a0
void __fastcall TBBlendAddFill565(void* dst, void* count, int r, int g, int b, float alpha)
{
    void* c = count;
    void* d = dst;
    if (alpha == g_tbOne) {
        __asm {
        mov ebx, dword ptr c
        test ebx, ebx
        je short l457747
        mov edi, dword ptr d
    l4576cd:
        mov cl, byte ptr [edi + 1]
        mov eax, dword ptr r
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l4576ee
        mov eax, 0x1f
    l4576ee:
        mov esi, eax
        mov cx, word ptr [edi]
        mov eax, dword ptr g
        shr ecx, 3
        shl esi, 6
        and ecx, 0xfc
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x12
        cmp eax, 0x3f
        jle short l457717
        mov eax, 0x3f
    l457717:
        add esi, eax
        mov cl, byte ptr [edi]
        mov eax, dword ptr b
        shl ecx, 3
        shl esi, 5
        and ecx, 0x1f
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l45773c
        mov eax, 0x1f
    l45773c:
        add eax, esi
        mov word ptr [edi], ax
        add edi, 2
        dec ebx
        jne short l4576cd
    l457747:
        }
        return;
    }
    __asm {
        mov ebx, dword ptr c
        test ebx, ebx
        je l457808
        fld dword ptr alpha
        fild dword ptr r
        fild dword ptr g
        fild dword ptr b
        fmul st, st(3)
        fxch st(1)
        fmul st, st(3)
        fxch st(1)
        fistp dword ptr [g_tbBlend565B]
        fxch st(1)
        fmulp st(2), st
        fistp dword ptr [g_tbBlend565G]
        fistp dword ptr [g_tbBlend565R]
        mov edi, dword ptr d
    l457788:
        mov cl, byte ptr [edi + 1]
        mov eax, dword ptr [g_tbBlend565R]
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l4577ab
        mov eax, 0x1f
    l4577ab:
        mov esi, eax
        mov cx, word ptr [edi]
        mov eax, dword ptr [g_tbBlend565G]
        shr ecx, 3
        shl esi, 6
        and ecx, 0xfc
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x12
        cmp eax, 0x3f
        jle short l4577d6
        mov eax, 0x3f
    l4577d6:
        add esi, eax
        mov cl, byte ptr [edi]
        mov eax, dword ptr [g_tbBlend565B]
        and ecx, 0x1f
        shl esi, 5
        shl ecx, 3
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l4577fd
        mov eax, 0x1f
    l4577fd:
        add eax, esi
        mov word ptr [edi], ax
        add edi, 2
        dec ebx
        jne short l457788
    l457808:
    }
}

// Additive: 3-byte src pixels (555 + alpha byte), weighted by that byte * alpha.
// FUNCTION: PINBALL 0x00457820
void __fastcall TBBlendAdd555ATo565(void* src, void* dst, int n, float alpha)
{
    void* s = src;
    void* d = dst;
    __asm {
        mov ecx, dword ptr n
        test ecx, ecx
        je l45790d
        fld dword ptr alpha
        fld dword ptr [g_tbAlphaScale565]
        fmulp st(1), st
        mov esi, dword ptr s
        mov edi, dword ptr d
        mov dword ptr [g_tbBlend565Count], ecx
        xor eax, eax
        fistp dword ptr [g_tbBlend565Factor]
        push ebp
    l45785a:
        mov al, byte ptr [esi + 2]
        mul dword ptr [g_tbBlend565Factor]
        mov ebx, eax
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shr eax, 2
        shr ecx, 3
        and eax, 0x1f
        and ecx, 0x1f
        mul ebx
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l457891
        mov eax, 0x1f
    l457891:
        mov ebp, eax
        dec dword ptr [g_tbBlend565Count]
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 6
        shr eax, 4
        shr ecx, 5
        and eax, 0x3e
        and ecx, 0x3f
        mul ebx
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x10
        cmp eax, 0x3f
        jle short l4578c8
        mov eax, 0x3f
    l4578c8:
        add ebp, eax
        mov al, byte ptr [esi]
        mov cl, byte ptr [edi]
        shl ebp, 5
        and eax, 0x1f
        and ecx, 0x1f
        mul ebx
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l4578f1
        mov eax, 0x1f
    l4578f1:
        add eax, ebp
        mov word ptr [edi], ax
        mov edx, dword ptr [g_tbBlend565Count]
        add esi, 3
        add edi, 2
        xor eax, eax
        test edx, edx
        jne l45785a
        pop ebp
    l45790d:
    }
}

// Additive mask: colour * mask * alpha added onto dst.
// FUNCTION: PINBALL 0x00457920
void __fastcall TBBlendAddMaskFill565(void* src, void* dst, TBRGB color, int n, float alpha)
{
    void* s = src;
    void* d = dst;
    TBRGB c = color;
    __asm {
        mov edx, n
        test edx, edx
        je l457a29
        fld alpha
        fld dword ptr [g_tbAlphaScale565]
        fmulp st(1), st
        fild c.r
        fmul st, st(1)
        fild c.g
        fmul st, st(2)
        fxch st(1)
        fistp dword ptr [g_tbBlend565MaskR]
        fild c.b
        fmulp st(2), st
        fistp dword ptr [g_tbBlend565MaskG]
        mov esi, s
        mov edi, d
        xor ebx, ebx
        fistp dword ptr [g_tbBlend565MaskB]
        push ebp
    l457983:
        mov bl, byte ptr [esi]
        mov eax, dword ptr [g_tbBlend565MaskR]
        mov cl, byte ptr [edi + 1]
        mov dword ptr [g_tbBlend565Count], edx
        mul ebx
        shr eax, 0x10
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l4579b3
        mov eax, 0x1f
    l4579b3:
        mov ebp, eax
        mov eax, dword ptr [g_tbBlend565MaskG]
        mov cx, word ptr [edi]
        mul ebx
        shr ecx, 3
        shr eax, 0x10
        and ecx, 0xfc
        shl ebp, 6
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x12
        cmp eax, 0x3f
        jle short l4579e3
        mov eax, 0x3f
    l4579e3:
        add ebp, eax
        mov eax, dword ptr [g_tbBlend565MaskB]
        mov cl, byte ptr [edi]
        mul ebx
        shl ecx, 3
        shl ebp, 5
        shr eax, 0x10
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [g_tbAddScale565]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l457a12
        mov eax, 0x1f
    l457a12:
        add eax, ebp
        mov edx, dword ptr [g_tbBlend565Count]
        mov word ptr [edi], ax
        inc esi
        add edi, 2
        dec edx
        jne l457983
        pop ebp
    l457a29:
    }
}

// Tinted: dst = (src + tint) / 2 at alpha 1, else blended toward it.
// FUNCTION: PINBALL 0x00457a40
void __fastcall TBBlendTint555To565(void* src, void* dst, int n, float alpha)
{
    void* s = src;
    void* d = dst;
    if (alpha == g_tbOne) {
        __asm {
        mov ebx, dword ptr n
        test ebx, ebx
        je short l457ac5
        mov esi, dword ptr s
        mov edi, dword ptr d
    l457a6c:
        mov dl, byte ptr [esi + 1]
        mov ecx, dword ptr [g_tbTintR]
        shl edx, 1
        and edx, 0xf8
        add edx, ecx
        shr edx, 4
        mov ax, word ptr [esi]
        mov ecx, dword ptr [g_tbTintG]
        shl edx, 6
        shr eax, 2
        and eax, 0xf8
        add eax, ecx
        shr eax, 3
        add edx, eax
        mov al, byte ptr [esi]
        mov ecx, dword ptr [g_tbTintB]
        shl eax, 3
        shl edx, 5
        and eax, 0xf8
        add eax, ecx
        shr eax, 4
        add eax, edx
        mov word ptr [edi], ax
        add esi, 2
        xor eax, eax
        add edi, 2
        dec ebx
        jne short l457a6c
    l457ac5:
        }
        return;
    }
    __asm {
        mov ebx, dword ptr n
        test ebx, ebx
        je l457b95
        fld dword ptr alpha
        fld dword ptr [g_tbFixed565]
        fmulp st(1), st
        mov esi, dword ptr s
        mov edi, dword ptr d
        fistp dword ptr [g_tbBlend565Factor]
        push ebp
    l457af1:
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shl eax, 1
        and eax, 0xf8
        and ecx, 0xf8
        add eax, dword ptr [g_tbTintR]
        shr eax, 1
        sub eax, ecx
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        mov ebp, eax
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 6
        shr eax, 2
        shr ecx, 3
        and eax, 0xf8
        and ecx, 0xfc
        add eax, dword ptr [g_tbTintG]
        shr eax, 1
        sub eax, ecx
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        shr eax, 2
        add ebp, eax
        mov al, byte ptr [esi]
        mov cl, byte ptr [edi]
        shl ebp, 5
        shl eax, 3
        shl ecx, 3
        and eax, 0xf8
        and ecx, 0xf8
        add eax, dword ptr [g_tbTintB]
        shr eax, 1
        sub eax, ecx
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        add eax, ebp
        mov word ptr [edi], ax
        add esi, 2
        add edi, 2
        dec ebx
        jne l457af1
        pop ebp
    l457b95:
    }
}

// Tinted fill: args dst, count, r, g, b; fills with (colour + tint) / 2 (two pixels
// per dword at alpha 1).
// FUNCTION: PINBALL 0x00457ba0
void __fastcall TBBlendTintFill565(void* dst, void* count, int r, int g, int b, float alpha)
{
    void* c = count;
    void* d = dst;
    if (alpha == g_tbOne) {
        __asm {
        mov eax, dword ptr [g_tbTintR]
        mov ebx, dword ptr [g_tbTintG]
        mov ecx, dword ptr [g_tbTintB]
        add eax, dword ptr r
        add ebx, dword ptr g
        add ecx, dword ptr b
        and eax, 0x1f0
        and ecx, 0x1f0
        shl ebx, 1
        shl eax, 6
        shr ecx, 4
        mov esi, ebx
        and ebx, 0x3e0
        and esi, 0x10
        add ebx, esi
        shl eax, 1
        shl ebx, 1
        add eax, ecx
        add eax, ebx
        mov ebx, eax
        shl eax, 0x10
        add eax, ebx
        mov edi, dword ptr d
        mov ecx, dword ptr c
        mov edx, dword ptr c
        shr ecx, 1
        je short l457c1d
    l457c15:
        mov dword ptr [edi], eax
        add edi, 4
        dec ecx
        jne short l457c15
    l457c1d:
        test edx, 1
        je short l457c28
        mov word ptr [edi], ax
    l457c28:
        }
        return;
    }
    __asm {
        mov ebx, dword ptr c
        test ebx, ebx
        je l457cf5
        fld dword ptr alpha
        fld dword ptr [g_tbFixed565]
        fmulp st(1), st
        mov eax, dword ptr [g_tbTintR]
        mov edx, dword ptr [g_tbTintG]
        mov ecx, dword ptr [g_tbTintB]
        add eax, dword ptr r
        add edx, dword ptr g
        add ecx, dword ptr b
        fistp dword ptr [g_tbBlend565Factor]
        shr eax, 1
        shr edx, 1
        shr ecx, 1
        mov dword ptr [g_tbBlend565R], eax
        mov dword ptr [g_tbBlend565G], edx
        mov dword ptr [g_tbBlend565B], ecx
        mov edi, dword ptr d
    l457c81:
        mov eax, dword ptr [g_tbBlend565R]
        mov cl, byte ptr [edi + 1]
        and ecx, 0xf8
        sub eax, ecx
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        mov esi, eax
        mov eax, dword ptr [g_tbBlend565G]
        mov cx, word ptr [edi]
        shr ecx, 3
        shl esi, 6
        and ecx, 0xfc
        sub eax, ecx
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        shr eax, 2
        add esi, eax
        mov eax, dword ptr [g_tbBlend565B]
        mov cl, byte ptr [edi]
        shl ecx, 3
        shl esi, 5
        and ecx, 0xf8
        sub eax, ecx
        mul dword ptr [g_tbBlend565Factor]
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        add eax, esi
        mov word ptr [edi], ax
        add edi, 2
        dec ebx
        jne short l457c81
    l457cf5:
    }
}

// Tinted: 3-byte src pixels (555 + alpha byte).
// FUNCTION: PINBALL 0x00457d00
void __fastcall TBBlendTint555ATo565(void* src, void* dst, int n, float alpha)
{
    void* s = src;
    void* d = dst;
    __asm {
        mov ebx, dword ptr n
        test ebx, ebx
        je l457de5
        fld dword ptr alpha
        fld dword ptr [g_tbAlphaScale565]
        fmulp st(1), st
        mov esi, dword ptr s
        mov edi, dword ptr d
        xor eax, eax
        fistp dword ptr [g_tbBlend565Factor]
        push ebp
    l457d34:
        mov dword ptr [g_tbBlend565Count], ebx
        mov al, byte ptr [esi + 2]
        mul dword ptr [g_tbBlend565Factor]
        mov ebx, eax
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shl eax, 1
        and eax, 0xf8
        and ecx, 0xf8
        add eax, dword ptr [g_tbTintR]
        shr eax, 1
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        mov ebp, eax
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 6
        shr eax, 2
        shr ecx, 3
        and eax, 0xf8
        and ecx, 0xfc
        add eax, dword ptr [g_tbTintG]
        shr eax, 1
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        shr eax, 2
        add ebp, eax
        mov al, byte ptr [esi]
        mov cl, byte ptr [edi]
        shl ebp, 5
        shl eax, 3
        shl ecx, 3
        and eax, 0xf8
        and ecx, 0xf8
        add eax, dword ptr [g_tbTintB]
        shr eax, 1
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        add eax, ebp
        mov word ptr [edi], ax
        add esi, 3
        mov ebx, dword ptr [g_tbBlend565Count]
        xor eax, eax
        add edi, 2
        dec ebx
        jne l457d34
        pop ebp
    l457de5:
    }
}

// Tinted mask: (colour + tint) / 2 blended in by mask * alpha.
// FUNCTION: PINBALL 0x00457df0
void __fastcall TBBlendTintMaskFill565(void* src, void* dst, TBRGB color, int n, float alpha)
{
    void* s = src;
    TBRGB c = color;
    void* d = dst;
    __asm {
        mov ebx, n
        test ebx, ebx
        je l457eed
        fld alpha
        fld dword ptr [g_tbAlphaScale565]
        fmulp st(1), st
        mov eax, dword ptr [g_tbTintR]
        mov edx, dword ptr [g_tbTintG]
        mov ecx, dword ptr [g_tbTintB]
        add eax, c.r
        add edx, c.g
        add ecx, c.b
        fistp dword ptr [g_tbBlend565Factor]
        shr eax, 1
        shr edx, 1
        shr ecx, 1
        mov dword ptr [g_tbBlend565R], eax
        mov dword ptr [g_tbBlend565G], edx
        mov dword ptr [g_tbBlend565B], ecx
        mov esi, s
        mov edi, d
        xor eax, eax
        push ebp
    l457e67:
        mov dword ptr [g_tbBlend565Count], ebx
        mov al, byte ptr [esi]
        mul dword ptr [g_tbBlend565Factor]
        mov ebx, eax
        mov cl, byte ptr [edi + 1]
        mov eax, dword ptr [g_tbBlend565R]
        and ecx, 0xf8
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        mov ebp, eax
        mov cx, word ptr [edi]
        mov eax, dword ptr [g_tbBlend565G]
        shl ebp, 6
        shr ecx, 3
        and ecx, 0xfc
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        shr eax, 2
        add ebp, eax
        mov cl, byte ptr [edi]
        mov eax, dword ptr [g_tbBlend565B]
        shl ebp, 5
        shl ecx, 3
        and ecx, 0xf8
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        add eax, ebp
        mov word ptr [edi], ax
        inc esi
        mov ebx, dword ptr [g_tbBlend565Count]
        xor eax, eax
        add edi, 2
        dec ebx
        jne l457e67
        pop ebp
    l457eed:
    }
}
