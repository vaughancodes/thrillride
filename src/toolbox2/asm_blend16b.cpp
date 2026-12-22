// Span blenders for a 565 screen, additive and tinted sets (TBSelectBlend, 0x4486e0: buffer
// flags 0x1000 picks 0x4574f0..0x457920, 0x2000 picks 0x457a40..0x457df0). Same four slot
// shapes as asm_blend16.cpp: 555 copy, 555 + alpha byte copy, solid fill (dst, n, r, g, b,
// alpha), 8-bit mask (mask, dst, colour, n, alpha). Colours are 0..255 per channel.
// Additive: dst = min(max, (dst + src * alpha) * 0.9) per channel.
// Tinted: the source (or fill colour) is first averaged with the tint colour at 0x474428, then
// blended over dst by alpha as in the plain set.
// DECOMP: C with inline __asm (__fastcall; MSVC homes ecx/edx into locals because the body uses
// __asm). Generated from the original instruction stream and checked with verify.py.
// Parameter names are placeholders (l1/l2 = homed ecx/edx pointers, a0.. = stack args).

struct TBRGB { int r, g, b; };
extern "C" float D_00466400;   // 1.0f
extern "C" int D_00474428;     // tint colour r, g, b (0..255; 255, 255, 255 in the image)
extern "C" int D_0047442c;
extern "C" int D_00474430;
extern "C" float D_00474c90;   // 65536.0f
extern "C" float D_00474c94;   // 257.0039f: alpha byte 0..255 -> 16.16
extern "C" float D_00474c98;   // really the int 58982 = 0.9 in 16.16 (used by integer mul)
extern "C" int D_004918a0;
extern "C" int D_004918a4;
extern "C" int D_004918a8;
extern "C" int D_004918ac;
extern "C" int D_004918b0;
extern "C" int D_004918b4;     // pixels left
extern "C" int D_004918b8;
extern "C" int D_004918bc;     // alpha as 16.16

// Additive: n 555 pixels added onto 565 dst.
// FUNCTION: PINBALL 0x004574f0
void __fastcall TBBlend16_4574f0(void* p1, void* p2, int a0, float a1)
{
    void* l1 = p1;
    void* l2 = p2;
    if (a1 == D_00466400) {
        __asm {
        mov ebx, dword ptr a0
        test ebx, ebx
        je l4575b7
        mov esi, dword ptr l1
        mov edi, dword ptr l2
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
        mul dword ptr [D_00474c98]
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
        mul dword ptr [D_00474c98]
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
        mul dword ptr [D_00474c98]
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
        mov ebx, dword ptr a0
        test ebx, ebx
        je l457688
        fld dword ptr a1
        fld dword ptr [D_00474c90]
        fmulp st(1), st
        mov esi, dword ptr l1
        mov edi, dword ptr l2
        fistp dword ptr [D_004918bc]
        push ebp
    l4575e3:
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shr eax, 2
        shr ecx, 3
        and eax, 0x1f
        and ecx, 0x1f
        mul dword ptr [D_004918bc]
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [D_00474c98]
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
        mul dword ptr [D_004918bc]
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [D_00474c98]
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
        mul dword ptr [D_004918bc]
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [D_00474c98]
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

// Additive fill: p1 = dst, p2 = n, a0..a2 = r, g, b (scaled by alpha up front).
// FUNCTION: PINBALL 0x004576a0
void __fastcall TBBlend16_4576a0(void* p1, void* p2, int a0, int a1, int a2, float a3)
{
    void* l2 = p2;
    void* l1 = p1;
    if (a3 == D_00466400) {
        __asm {
        mov ebx, dword ptr l2
        test ebx, ebx
        je short l457747
        mov edi, dword ptr l1
    l4576cd:
        mov cl, byte ptr [edi + 1]
        mov eax, dword ptr a0
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [D_00474c98]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l4576ee
        mov eax, 0x1f
    l4576ee:
        mov esi, eax
        mov cx, word ptr [edi]
        mov eax, dword ptr a1
        shr ecx, 3
        shl esi, 6
        and ecx, 0xfc
        add eax, ecx
        mul dword ptr [D_00474c98]
        shr eax, 0x12
        cmp eax, 0x3f
        jle short l457717
        mov eax, 0x3f
    l457717:
        add esi, eax
        mov cl, byte ptr [edi]
        mov eax, dword ptr a2
        shl ecx, 3
        shl esi, 5
        and ecx, 0x1f
        add eax, ecx
        mul dword ptr [D_00474c98]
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
        mov ebx, dword ptr l2
        test ebx, ebx
        je l457808
        fld dword ptr a3
        fild dword ptr a0
        fild dword ptr a1
        fild dword ptr a2
        fmul st, st(3)
        fxch st(1)
        fmul st, st(3)
        fxch st(1)
        fistp dword ptr [D_004918a4]
        fxch st(1)
        fmulp st(2), st
        fistp dword ptr [D_004918ac]
        fistp dword ptr [D_004918b0]
        mov edi, dword ptr l1
    l457788:
        mov cl, byte ptr [edi + 1]
        mov eax, dword ptr [D_004918b0]
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [D_00474c98]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l4577ab
        mov eax, 0x1f
    l4577ab:
        mov esi, eax
        mov cx, word ptr [edi]
        mov eax, dword ptr [D_004918ac]
        shr ecx, 3
        shl esi, 6
        and ecx, 0xfc
        add eax, ecx
        mul dword ptr [D_00474c98]
        shr eax, 0x12
        cmp eax, 0x3f
        jle short l4577d6
        mov eax, 0x3f
    l4577d6:
        add esi, eax
        mov cl, byte ptr [edi]
        mov eax, dword ptr [D_004918a4]
        and ecx, 0x1f
        shl esi, 5
        shl ecx, 3
        add eax, ecx
        mul dword ptr [D_00474c98]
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
void __fastcall TBBlend16_457820(void* p1, void* p2, int a0, float a1)
{
    void* l1 = p1;
    void* l2 = p2;
    __asm {
        mov ecx, dword ptr a0
        test ecx, ecx
        je l45790d
        fld dword ptr a1
        fld dword ptr [D_00474c94]
        fmulp st(1), st
        mov esi, dword ptr l1
        mov edi, dword ptr l2
        mov dword ptr [D_004918b4], ecx
        xor eax, eax
        fistp dword ptr [D_004918bc]
        push ebp
    l45785a:
        mov al, byte ptr [esi + 2]
        mul dword ptr [D_004918bc]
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
        mul dword ptr [D_00474c98]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l457891
        mov eax, 0x1f
    l457891:
        mov ebp, eax
        dec dword ptr [D_004918b4]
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
        mul dword ptr [D_00474c98]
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
        mul dword ptr [D_00474c98]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l4578f1
        mov eax, 0x1f
    l4578f1:
        add eax, ebp
        mov word ptr [edi], ax
        mov edx, dword ptr [D_004918b4]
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
void __fastcall TBBlend16_457920(void* p1, void* p2, TBRGB color, int n, float alpha)
{
    void* s = p1;
    void* d = p2;
    TBRGB c = color;
    __asm {
        mov edx, n
        test edx, edx
        je l457a29
        fld alpha
        fld dword ptr [D_00474c94]
        fmulp st(1), st
        fild c.r
        fmul st, st(1)
        fild c.g
        fmul st, st(2)
        fxch st(1)
        fistp dword ptr [D_004918a8]
        fild c.b
        fmulp st(2), st
        fistp dword ptr [D_004918a0]
        mov esi, s
        mov edi, d
        xor ebx, ebx
        fistp dword ptr [D_004918b8]
        push ebp
    l457983:
        mov bl, byte ptr [esi]
        mov eax, dword ptr [D_004918a8]
        mov cl, byte ptr [edi + 1]
        mov dword ptr [D_004918b4], edx
        mul ebx
        shr eax, 0x10
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [D_00474c98]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l4579b3
        mov eax, 0x1f
    l4579b3:
        mov ebp, eax
        mov eax, dword ptr [D_004918a0]
        mov cx, word ptr [edi]
        mul ebx
        shr ecx, 3
        shr eax, 0x10
        and ecx, 0xfc
        shl ebp, 6
        add eax, ecx
        mul dword ptr [D_00474c98]
        shr eax, 0x12
        cmp eax, 0x3f
        jle short l4579e3
        mov eax, 0x3f
    l4579e3:
        add ebp, eax
        mov eax, dword ptr [D_004918b8]
        mov cl, byte ptr [edi]
        mul ebx
        shl ecx, 3
        shl ebp, 5
        shr eax, 0x10
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [D_00474c98]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l457a12
        mov eax, 0x1f
    l457a12:
        add eax, ebp
        mov edx, dword ptr [D_004918b4]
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
void __fastcall TBBlend16_457a40(void* p1, void* p2, int a0, float a1)
{
    void* l1 = p1;
    void* l2 = p2;
    if (a1 == D_00466400) {
        __asm {
        mov ebx, dword ptr a0
        test ebx, ebx
        je short l457ac5
        mov esi, dword ptr l1
        mov edi, dword ptr l2
    l457a6c:
        mov dl, byte ptr [esi + 1]
        mov ecx, dword ptr [D_00474428]
        shl edx, 1
        and edx, 0xf8
        add edx, ecx
        shr edx, 4
        mov ax, word ptr [esi]
        mov ecx, dword ptr [D_0047442c]
        shl edx, 6
        shr eax, 2
        and eax, 0xf8
        add eax, ecx
        shr eax, 3
        add edx, eax
        mov al, byte ptr [esi]
        mov ecx, dword ptr [D_00474430]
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
        mov ebx, dword ptr a0
        test ebx, ebx
        je l457b95
        fld dword ptr a1
        fld dword ptr [D_00474c90]
        fmulp st(1), st
        mov esi, dword ptr l1
        mov edi, dword ptr l2
        fistp dword ptr [D_004918bc]
        push ebp
    l457af1:
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shl eax, 1
        and eax, 0xf8
        and ecx, 0xf8
        add eax, dword ptr [D_00474428]
        shr eax, 1
        sub eax, ecx
        mul dword ptr [D_004918bc]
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
        add eax, dword ptr [D_0047442c]
        shr eax, 1
        sub eax, ecx
        mul dword ptr [D_004918bc]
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
        add eax, dword ptr [D_00474430]
        shr eax, 1
        sub eax, ecx
        mul dword ptr [D_004918bc]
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

// Tinted fill: p1 = dst, p2 = n, a0..a2 = r, g, b; fills with (colour + tint) / 2 (two pixels
// per dword at alpha 1).
// FUNCTION: PINBALL 0x00457ba0
void __fastcall TBBlend16_457ba0(void* p1, void* p2, int a0, int a1, int a2, float a3)
{
    void* l2 = p2;
    void* l1 = p1;
    if (a3 == D_00466400) {
        __asm {
        mov eax, dword ptr [D_00474428]
        mov ebx, dword ptr [D_0047442c]
        mov ecx, dword ptr [D_00474430]
        add eax, dword ptr a0
        add ebx, dword ptr a1
        add ecx, dword ptr a2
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
        mov edi, dword ptr l1
        mov ecx, dword ptr l2
        mov edx, dword ptr l2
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
        mov ebx, dword ptr l2
        test ebx, ebx
        je l457cf5
        fld dword ptr a3
        fld dword ptr [D_00474c90]
        fmulp st(1), st
        mov eax, dword ptr [D_00474428]
        mov edx, dword ptr [D_0047442c]
        mov ecx, dword ptr [D_00474430]
        add eax, dword ptr a0
        add edx, dword ptr a1
        add ecx, dword ptr a2
        fistp dword ptr [D_004918bc]
        shr eax, 1
        shr edx, 1
        shr ecx, 1
        mov dword ptr [D_004918b0], eax
        mov dword ptr [D_004918ac], edx
        mov dword ptr [D_004918a4], ecx
        mov edi, dword ptr l1
    l457c81:
        mov eax, dword ptr [D_004918b0]
        mov cl, byte ptr [edi + 1]
        and ecx, 0xf8
        sub eax, ecx
        mul dword ptr [D_004918bc]
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        mov esi, eax
        mov eax, dword ptr [D_004918ac]
        mov cx, word ptr [edi]
        shr ecx, 3
        shl esi, 6
        and ecx, 0xfc
        sub eax, ecx
        mul dword ptr [D_004918bc]
        sar eax, 0x10
        add eax, ecx
        shr eax, 2
        add esi, eax
        mov eax, dword ptr [D_004918a4]
        mov cl, byte ptr [edi]
        shl ecx, 3
        shl esi, 5
        and ecx, 0xf8
        sub eax, ecx
        mul dword ptr [D_004918bc]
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
void __fastcall TBBlend16_457d00(void* p1, void* p2, int a0, float a1)
{
    void* l1 = p1;
    void* l2 = p2;
    __asm {
        mov ebx, dword ptr a0
        test ebx, ebx
        je l457de5
        fld dword ptr a1
        fld dword ptr [D_00474c94]
        fmulp st(1), st
        mov esi, dword ptr l1
        mov edi, dword ptr l2
        xor eax, eax
        fistp dword ptr [D_004918bc]
        push ebp
    l457d34:
        mov dword ptr [D_004918b4], ebx
        mov al, byte ptr [esi + 2]
        mul dword ptr [D_004918bc]
        mov ebx, eax
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shl eax, 1
        and eax, 0xf8
        and ecx, 0xf8
        add eax, dword ptr [D_00474428]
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
        add eax, dword ptr [D_0047442c]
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
        add eax, dword ptr [D_00474430]
        shr eax, 1
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        add eax, ebp
        mov word ptr [edi], ax
        add esi, 3
        mov ebx, dword ptr [D_004918b4]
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
void __fastcall TBBlend16_457df0(void* p1, void* p2, TBRGB color, int n, float alpha)
{
    void* s = p1;
    TBRGB c = color;
    void* d = p2;
    __asm {
        mov ebx, n
        test ebx, ebx
        je l457eed
        fld alpha
        fld dword ptr [D_00474c94]
        fmulp st(1), st
        mov eax, dword ptr [D_00474428]
        mov edx, dword ptr [D_0047442c]
        mov ecx, dword ptr [D_00474430]
        add eax, c.r
        add edx, c.g
        add ecx, c.b
        fistp dword ptr [D_004918bc]
        shr eax, 1
        shr edx, 1
        shr ecx, 1
        mov dword ptr [D_004918b0], eax
        mov dword ptr [D_004918ac], edx
        mov dword ptr [D_004918a4], ecx
        mov esi, s
        mov edi, d
        xor eax, eax
        push ebp
    l457e67:
        mov dword ptr [D_004918b4], ebx
        mov al, byte ptr [esi]
        mul dword ptr [D_004918bc]
        mov ebx, eax
        mov cl, byte ptr [edi + 1]
        mov eax, dword ptr [D_004918b0]
        and ecx, 0xf8
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        mov ebp, eax
        mov cx, word ptr [edi]
        mov eax, dword ptr [D_004918ac]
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
        mov eax, dword ptr [D_004918a4]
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
        mov ebx, dword ptr [D_004918b4]
        xor eax, eax
        add edi, 2
        dec ebx
        jne l457e67
        pop ebp
    l457eed:
    }
}
