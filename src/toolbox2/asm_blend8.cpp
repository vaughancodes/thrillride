// Span blenders for a 555 screen (not 8-bit, despite the file name): the 555 twins of
// asm_blend16.cpp (plain alpha, 0x447920..0x447be0), and asm_blend16b.cpp's additive
// (0x447cd0..0x448100) and tinted (0x448220..0x4485d0) sets, picked by TBSelectBlend (0x4486e0)
// when the format is 555. Source art is 555 here too, so the plain copy at alpha 1 is a straight
// word copy. They keep their own constants (0x474418..) and scratch (0x48daa8..).
// DECOMP: C with inline __asm (__fastcall; MSVC homes ecx/edx into locals because the body uses
// __asm). Generated from the original instruction stream and checked with verify.py.
// Parameter names are placeholders (l1/l2 = homed ecx/edx pointers, a0.. = stack args).

struct TBRGB { int r, g, b; };
extern "C" int D_0048dac0;
extern "C" int D_0048dab0;
extern "C" int D_0048daa8;
extern "C" float D_00466400;   // 1.0f
extern "C" int D_00474418;     // 65536.0f (used as a float)
extern "C" int D_0047441c;     // 257.0039f (used as a float): alpha byte 0..255 -> 16.16
extern "C" int D_00474420;     // 58982 = 0.9 in 16.16, additive scale
extern "C" int D_00474428;     // tint colour r, g, b (0..255), shared with the 565 set
extern "C" int D_0047442c;
extern "C" int D_00474430;
extern "C" int D_0048daac;
extern "C" int D_0048dab4;
extern "C" int D_0048dab8;
extern "C" int D_0048dabc;     // pixels left
extern "C" int D_0048dac4;     // alpha as 16.16

// Plain: n 555 pixels over 555 dst by alpha (word copy at alpha 1).
// FUNCTION: PINBALL 0x00447920
void __fastcall TBBlend_447920(void* p1, void* p2, int a0, float a1)
{
    void* l1 = p1;
    void* l2 = p2;
    if (a1 == D_00466400) {
        __asm {
        mov ecx, dword ptr a0
        test ecx, ecx
        je short l44795d
        mov edi, dword ptr l2
        mov esi, dword ptr l1
        xor eax, eax
    l44794e:
        mov ax, word ptr [esi]
        add esi, 2
        mov word ptr [edi], ax
        add edi, 2
        dec ecx
        jne short l44794e
    l44795d:
        }
        return;
    }
    __asm {
        mov ebx, dword ptr a0
        test ebx, ebx
        je l4479f7
        fld dword ptr a1
        fld dword ptr [D_00474418]
        fmulp st(1), st
        mov esi, dword ptr l1
        mov edi, dword ptr l2
        fistp dword ptr [D_0048dac4]
        push ebp
    l447989:
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shr eax, 2
        shr ecx, 2
        and eax, 0x1f
        and ecx, 0x1f
        sub eax, ecx
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        mov ebp, eax
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 5
        shr eax, 5
        shr ecx, 5
        and eax, 0x1f
        and ecx, 0x1f
        sub eax, ecx
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        add ebp, eax
        mov al, byte ptr [esi]
        mov cl, byte ptr [edi]
        shl ebp, 5
        and eax, 0x1f
        and ecx, 0x1f
        sub eax, ecx
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        add eax, ebp
        mov word ptr [edi], ax
        add esi, 2
        add edi, 2
        dec ebx
        jne short l447989
        pop ebp
    l4479f7:
    }
}

// Plain fill: p1 = dst, p2 = n, a0..a2 = r, g, b (two pixels per dword at alpha 1).
// FUNCTION: PINBALL 0x00447a00
void __fastcall TBBlend_447a00(void* p1, void* p2, int a0, int a1, int a2, float a3)
{
    // DECOMP: esi used only inside __asm and not saved by the original prologue: emitted as raw bytes
    void* l2 = p2;
    void* l1 = p1;
    if (a3 == D_00466400) {
        __asm {
        mov eax, dword ptr a0
        mov ecx, dword ptr a1
        mov edx, dword ptr a2
        and eax, 0xfff8
        shl eax, 5
        and ecx, 0xfff8
        or eax, ecx
        shl eax, 2
        sar edx, 3
        or eax, edx
        mov dword ptr a3, eax
        mov ebx, dword ptr l2
        test ebx, ebx
        je short l447a73
        mov ax, word ptr a3
        mov edi, dword ptr l1
        shl eax, 0x10
        mov ecx, dword ptr l2
        mov ax, word ptr a3
        mov ebx, ecx
        shr ecx, 1
        je short l447a68
    l447a60:
        mov dword ptr [edi], eax
        add edi, 4
        dec ecx
        jne short l447a60
    l447a68:
        test ebx, 1
        je short l447a73
        mov word ptr [edi], ax
    l447a73:
        }
        return;
    }
    __asm {
        _emit 0x56  // push esi
        mov ebx, dword ptr l2
        test ebx, ebx
        je short l447afe
        fld dword ptr a3
        fld dword ptr [D_00474418]
        fmulp st(1), st
        mov edi, dword ptr l1
        xor ecx, ecx
        fistp dword ptr [D_0048dac4]
    l447a99:
        mov eax, dword ptr a0
        mov cl, byte ptr [edi + 1]
        shr eax, 3
        shr ecx, 2
        and ecx, 0x1f
        sub eax, ecx
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        _emit 0x8b
        _emit 0xf0  // mov esi, eax
        mov eax, dword ptr a1
        mov cx, word ptr [edi]
        shr eax, 3
        shr ecx, 5
        and ecx, 0x1f
        _emit 0xc1
        _emit 0xe6
        _emit 0x05  // shl esi, 5
        sub eax, ecx
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        _emit 0x03
        _emit 0xf0  // add esi, eax
        mov eax, dword ptr a2
        mov cl, byte ptr [edi]
        shr eax, 3
        and ecx, 0x1f
        sub eax, ecx
        _emit 0xc1
        _emit 0xe6
        _emit 0x05  // shl esi, 5
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        _emit 0x03
        _emit 0xc6  // add eax, esi
        mov word ptr [edi], ax
        add edi, 2
        dec ebx
        jne short l447a99
    l447afe:
        _emit 0x5e  // pop esi
    }
}

// Plain: 3-byte src pixels (555 + alpha byte), weighted by that byte * alpha.
// FUNCTION: PINBALL 0x00447b10
void __fastcall TBBlend_447b10(void* p1, void* p2, int a0, float a1)
{
    void* l1 = p1;
    void* l2 = p2;
    __asm {
        mov ecx, dword ptr a0
        test ecx, ecx
        je l447bca
        fld dword ptr a1
        fld dword ptr [D_0047441c]
        fmulp st(1), st
        mov esi, dword ptr l1
        mov edi, dword ptr l2
        mov dword ptr [D_0048dabc], ecx
        xor eax, eax
        fistp dword ptr [D_0048dac4]
        push ebp
    l447b4a:
        mov al, byte ptr [esi + 2]
        mul dword ptr [D_0048dac4]
        mov ebx, eax
        xor eax, eax
        xor ecx, ecx
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shr eax, 2
        shr ecx, 2
        and eax, 0x1f
        and ecx, 0x1f
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        mov ebp, eax
        dec dword ptr [D_0048dabc]
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 5
        shr eax, 5
        shr ecx, 5
        and eax, 0x1f
        and ecx, 0x1f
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
        mov edx, dword ptr [D_0048dabc]
        add esi, 3
        xor eax, eax
        add edi, 2
        test edx, edx
        jne short l447b4a
        pop ebp
    l447bca:
    }
}

// Plain mask: colour blended in by the 8-bit mask * alpha.
// FUNCTION: PINBALL 0x00447be0
void __fastcall TBBlend_447be0(void* p1, void* p2, TBRGB color, int n, float alpha)
{
    void* s = p1;
    void* d = p2;
    TBRGB c = color;
    __asm {
        mov ecx, n
        test ecx, ecx
        je l447cc4
        fld alpha
        fld dword ptr [D_0047441c]
        fmulp st(1), st
        mov esi, s
        mov edi, d
        mov dword ptr [D_0048dabc], ecx
        xor eax, eax
        mov eax, c.r
        shr eax, 3
        mov dword ptr [D_0048dab8], eax
        mov eax, c.b
        shr eax, 3
        mov dword ptr [D_0048daac], eax
        fistp dword ptr [D_0048dac4]
        push ebp
        mov eax, c.g
        shr eax, 3
        mov dword ptr [D_0048dab4], eax
    l447c4d:
        mov al, byte ptr [esi]
        mul dword ptr [D_0048dac4]
        mov ebx, eax
        xor eax, eax
        xor ecx, ecx
        mov eax, dword ptr [D_0048dab8]
        mov cl, byte ptr [edi + 1]
        shr ecx, 2
        and ecx, 0x1f
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        mov ebp, eax
        dec dword ptr [D_0048dabc]
        mov eax, dword ptr [D_0048dab4]
        mov cx, word ptr [edi]
        shl ebp, 5
        shr ecx, 5
        and ecx, 0x1f
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        add ebp, eax
        mov eax, dword ptr [D_0048daac]
        mov cl, byte ptr [edi]
        shl ebp, 5
        and ecx, 0x1f
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        add eax, ebp
        mov word ptr [edi], ax
        mov edx, dword ptr [D_0048dabc]
        add esi, 1
        xor eax, eax
        add edi, 2
        test edx, edx
        jne short l447c4d
        pop ebp
    l447cc4:
    }
}

// Additive: dst = min(31, (dst + src * alpha) * 0.9) per channel.
// FUNCTION: PINBALL 0x00447cd0
void __fastcall TBBlend_447cd0(void* p1, void* p2, int a0, float a1)
{
    void* l1 = p1;
    void* l2 = p2;
    if (a1 == D_00466400) {
        __asm {
        mov ebx, dword ptr a0
        test ebx, ebx
        je l447d97
        mov esi, dword ptr l1
        mov edi, dword ptr l2
        xor eax, eax
        push ebp
    l447d07:
        xor eax, eax
        xor ecx, ecx
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shr eax, 2
        shr ecx, 2
        and eax, 0x1f
        and ecx, 0x1f
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l447d32
        mov eax, 0x1f
    l447d32:
        mov ebp, eax
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 5
        shr eax, 5
        shr ecx, 5
        and eax, 0x1f
        and ecx, 0x1f
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l447d5e
        mov eax, 0x1f
    l447d5e:
        add ebp, eax
        mov al, byte ptr [esi]
        mov cl, byte ptr [edi]
        shl ebp, 5
        and eax, 0x1f
        and ecx, 0x1f
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l447d82
        mov eax, 0x1f
    l447d82:
        add eax, ebp
        mov word ptr [edi], ax
        add esi, 2
        xor eax, eax
        add edi, 2
        dec ebx
        jne l447d07
        pop ebp
    l447d97:
        }
        return;
    }
    __asm {
        mov ebx, dword ptr a0
        test ebx, ebx
        je l447e68
        fld dword ptr a1
        fld dword ptr [D_00474418]
        fmulp st(1), st
        mov esi, dword ptr l1
        mov edi, dword ptr l2
        fistp dword ptr [D_0048dac4]
        push ebp
    l447dc3:
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shr eax, 2
        shr ecx, 2
        and eax, 0x1f
        and ecx, 0x1f
        mul dword ptr [D_0048dac4]
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l447df3
        mov eax, 0x1f
    l447df3:
        mov ebp, eax
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 5
        shr eax, 5
        shr ecx, 5
        and eax, 0x1f
        and ecx, 0x1f
        mul dword ptr [D_0048dac4]
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l447e28
        mov eax, 0x1f
    l447e28:
        add ebp, eax
        mov al, byte ptr [esi]
        mov cl, byte ptr [edi]
        shl ebp, 5
        and eax, 0x1f
        and ecx, 0x1f
        mul dword ptr [D_0048dac4]
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l447e55
        mov eax, 0x1f
    l447e55:
        add eax, ebp
        mov word ptr [edi], ax
        add esi, 2
        add edi, 2
        dec ebx
        jne l447dc3
        pop ebp
    l447e68:
    }
}

// Additive fill: p1 = dst, p2 = n, a0..a2 = r, g, b.
// FUNCTION: PINBALL 0x00447e80
void __fastcall TBBlend_447e80(void* p1, void* p2, int a0, int a1, int a2, float a3)
{
    void* l2 = p2;
    void* l1 = p1;
    if (a3 == D_00466400) {
        __asm {
        mov ebx, dword ptr l2
        test ebx, ebx
        je l447f30
        mov edi, dword ptr l1
    l447eb1:
        mov cl, byte ptr [edi + 1]
        mov eax, dword ptr a0
        shl ecx, 1
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l447ed4
        mov eax, 0x1f
    l447ed4:
        mov esi, eax
        mov eax, dword ptr a1
        mov cx, word ptr [edi]
        shr ecx, 2
        shl esi, 5
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l447efd
        mov eax, 0x1f
    l447efd:
        add esi, eax
        mov cl, byte ptr [edi]
        mov eax, dword ptr a2
        shl ecx, 3
        shl esi, 5
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l447f25
        mov eax, 0x1f
    l447f25:
        add eax, esi
        mov word ptr [edi], ax
        add edi, 2
        dec ebx
        jne short l447eb1
    l447f30:
        }
        return;
    }
    __asm {
        mov ebx, dword ptr l2
        test ebx, ebx
        je l447ff7
        fld dword ptr a3
        fild dword ptr a0
        fild dword ptr a1
        fild dword ptr a2
        fmul st, st(3)
        fxch st(1)
        fmul st, st(3)
        fxch st(1)
        fistp dword ptr [D_0048daac]
        fxch st(1)
        fmulp st(2), st
        fistp dword ptr [D_0048dab4]
        fistp dword ptr [D_0048dab8]
        mov edi, dword ptr l1
    l447f71:
        mov cl, byte ptr [edi + 1]
        mov eax, dword ptr [D_0048dab8]
        shl ecx, 1
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l447f96
        mov eax, 0x1f
    l447f96:
        mov esi, eax
        mov cx, word ptr [edi]
        mov eax, dword ptr [D_0048dab4]
        shr ecx, 2
        shl esi, 5
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l447fc1
        mov eax, 0x1f
    l447fc1:
        add esi, eax
        mov cl, byte ptr [edi]
        mov eax, dword ptr [D_0048daac]
        and ecx, 0x1f
        shl esi, 5
        shl ecx, 3
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l447fe8
        mov eax, 0x1f
    l447fe8:
        add eax, esi
        mov word ptr [edi], ax
        add edi, 2
        dec ebx
        jne l447f71
    l447ff7:
    }
}

// Additive: 3-byte src pixels (555 + alpha byte).
// FUNCTION: PINBALL 0x00448000
void __fastcall TBBlend_448000(void* p1, void* p2, int a0, float a1)
{
    void* l1 = p1;
    void* l2 = p2;
    __asm {
        mov ecx, dword ptr a0
        test ecx, ecx
        je l4480ed
        fld dword ptr a1
        fld dword ptr [D_0047441c]
        fmulp st(1), st
        mov esi, dword ptr l1
        mov edi, dword ptr l2
        mov dword ptr [D_0048dabc], ecx
        xor eax, eax
        fistp dword ptr [D_0048dac4]
        push ebp
    l44803a:
        mov al, byte ptr [esi + 2]
        mul dword ptr [D_0048dac4]
        mov ebx, eax
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shr eax, 2
        shr ecx, 2
        and eax, 0x1f
        and ecx, 0x1f
        mul ebx
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l448071
        mov eax, 0x1f
    l448071:
        mov ebp, eax
        dec dword ptr [D_0048dabc]
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 5
        shr eax, 5
        shr ecx, 5
        and eax, 0x1f
        and ecx, 0x1f
        mul ebx
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l4480a8
        mov eax, 0x1f
    l4480a8:
        add ebp, eax
        mov al, byte ptr [esi]
        mov cl, byte ptr [edi]
        shl ebp, 5
        and eax, 0x1f
        and ecx, 0x1f
        mul ebx
        shr eax, 0x10
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x10
        cmp eax, 0x1f
        jle short l4480d1
        mov eax, 0x1f
    l4480d1:
        add eax, ebp
        mov word ptr [edi], ax
        mov edx, dword ptr [D_0048dabc]
        add esi, 3
        add edi, 2
        xor eax, eax
        test edx, edx
        jne l44803a
        pop ebp
    l4480ed:
    }
}

// Additive mask: colour * mask * alpha added onto dst.
// FUNCTION: PINBALL 0x00448100
void __fastcall TBBlend_448100(void* p1, void* p2, TBRGB color, int n, float alpha)
{
    void* s = p1;
    void* d = p2;
    TBRGB c = color;
    __asm {
        mov edx, n
        test edx, edx
        je l44820b
        fld alpha
        fld dword ptr [D_0047441c]
        fmulp st(1), st
        fild c.r
        fmul st, st(1)
        fild c.g
        fmul st, st(2)
        fxch st(1)
        fistp dword ptr [D_0048dab0]
        fild c.b
        fmulp st(2), st
        fistp dword ptr [D_0048daa8]
        mov esi, s
        mov edi, d
        xor ebx, ebx
        fistp dword ptr [D_0048dac0]
        push ebp
    l448163:
        mov bl, byte ptr [esi]
        mov eax, dword ptr [D_0048dab0]
        mov cl, byte ptr [edi + 1]
        mov dword ptr [D_0048dabc], edx
        mul ebx
        shl ecx, 1
        shr eax, 0x10
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l448195
        mov eax, 0x1f
    l448195:
        mov ebp, eax
        mov eax, dword ptr [D_0048daa8]
        mov cx, word ptr [edi]
        mul ebx
        shr ecx, 2
        shr eax, 0x10
        and ecx, 0xf8
        shl ebp, 5
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l4481c5
        mov eax, 0x1f
    l4481c5:
        add ebp, eax
        mov eax, dword ptr [D_0048dac0]
        mov cl, byte ptr [edi]
        mul ebx
        shl ecx, 3
        shl ebp, 5
        shr eax, 0x10
        and ecx, 0xf8
        add eax, ecx
        mul dword ptr [D_00474420]
        shr eax, 0x13
        cmp eax, 0x1f
        jle short l4481f4
        mov eax, 0x1f
    l4481f4:
        add eax, ebp
        mov edx, dword ptr [D_0048dabc]
        mov word ptr [edi], ax
        inc esi
        add edi, 2
        dec edx
        jne l448163
        pop ebp
    l44820b:
    }
}

// Tinted: src averaged with the tint colour, then blended over dst by alpha.
// FUNCTION: PINBALL 0x00448220
void __fastcall TBBlend_448220(void* p1, void* p2, int a0, float a1)
{
    void* l1 = p1;
    void* l2 = p2;
    if (a1 == D_00466400) {
        __asm {
        mov ebx, dword ptr a0
        test ebx, ebx
        je short l4482a5
        mov esi, dword ptr l1
        mov edi, dword ptr l2
    l44824c:
        mov dl, byte ptr [esi + 1]
        mov ecx, dword ptr [D_00474428]
        shl edx, 1
        and edx, 0xf8
        add edx, ecx
        shr edx, 4
        mov ax, word ptr [esi]
        mov ecx, dword ptr [D_0047442c]
        shl edx, 5
        shr eax, 2
        and eax, 0xf8
        add eax, ecx
        shr eax, 4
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
        jne short l44824c
    l4482a5:
        }
        return;
    }
    __asm {
        mov ebx, dword ptr a0
        test ebx, ebx
        je l448377
        fld dword ptr a1
        fld dword ptr [D_00474418]
        fmulp st(1), st
        mov esi, dword ptr l1
        mov edi, dword ptr l2
        fistp dword ptr [D_0048dac4]
        push ebp
    l4482d1:
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shl eax, 1
        shl ecx, 1
        and eax, 0xf8
        and ecx, 0xf8
        add eax, dword ptr [D_00474428]
        shr eax, 1
        sub eax, ecx
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        mov ebp, eax
        mov ax, word ptr [esi]
        mov cx, word ptr [edi]
        shl ebp, 5
        shr eax, 2
        shr ecx, 2
        and eax, 0xf8
        and ecx, 0xf8
        add eax, dword ptr [D_0047442c]
        shr eax, 1
        sub eax, ecx
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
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
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        add eax, ebp
        mov word ptr [edi], ax
        add esi, 2
        add edi, 2
        dec ebx
        jne l4482d1
        pop ebp
    l448377:
    }
}

// Tinted fill: p1 = dst, p2 = n, a0..a2 = r, g, b; fills with (colour + tint) / 2.
// FUNCTION: PINBALL 0x00448380
void __fastcall TBBlend_448380(void* p1, void* p2, int a0, int a1, int a2, float a3)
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
        add eax, ecx
        add eax, ebx
        mov ebx, eax
        shl eax, 0x10
        add eax, ebx
        mov edi, dword ptr l1
        mov ecx, dword ptr l2
        mov edx, dword ptr l2
        shr ecx, 1
        je short l4483f7
    l4483ef:
        mov dword ptr [edi], eax
        add edi, 4
        dec ecx
        jne short l4483ef
    l4483f7:
        test edx, 1
        je short l448402
        mov word ptr [edi], ax
    l448402:
        }
        return;
    }
    __asm {
        mov ebx, dword ptr l2
        test ebx, ebx
        je l4484d1
        fld dword ptr a3
        fld dword ptr [D_00474418]
        fmulp st(1), st
        mov eax, dword ptr [D_00474428]
        mov edx, dword ptr [D_0047442c]
        mov ecx, dword ptr [D_00474430]
        add eax, dword ptr a0
        add edx, dword ptr a1
        add ecx, dword ptr a2
        fistp dword ptr [D_0048dac4]
        shr eax, 1
        shr edx, 1
        shr ecx, 1
        mov dword ptr [D_0048dab8], eax
        mov dword ptr [D_0048dab4], edx
        mov dword ptr [D_0048daac], ecx
        mov edi, dword ptr l1
    l44845b:
        mov eax, dword ptr [D_0048dab8]
        mov cl, byte ptr [edi + 1]
        shl ecx, 1
        and ecx, 0xf8
        sub eax, ecx
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        mov esi, eax
        mov eax, dword ptr [D_0048dab4]
        mov cx, word ptr [edi]
        shr ecx, 2
        shl esi, 5
        and ecx, 0xf8
        sub eax, ecx
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        add esi, eax
        mov eax, dword ptr [D_0048daac]
        mov cl, byte ptr [edi]
        shl ecx, 3
        shl esi, 5
        and ecx, 0xf8
        sub eax, ecx
        mul dword ptr [D_0048dac4]
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        add eax, esi
        mov word ptr [edi], ax
        add edi, 2
        dec ebx
        jne short l44845b
    l4484d1:
    }
}

// Tinted: 3-byte src pixels (555 + alpha byte).
// FUNCTION: PINBALL 0x004484e0
void __fastcall TBBlend_4484e0(void* p1, void* p2, int a0, float a1)
{
    void* l1 = p1;
    void* l2 = p2;
    __asm {
        mov ebx, dword ptr a0
        test ebx, ebx
        je l4485c7
        fld dword ptr a1
        fld dword ptr [D_0047441c]
        fmulp st(1), st
        mov esi, dword ptr l1
        mov edi, dword ptr l2
        xor eax, eax
        fistp dword ptr [D_0048dac4]
        push ebp
    l448514:
        mov dword ptr [D_0048dabc], ebx
        mov al, byte ptr [esi + 2]
        mul dword ptr [D_0048dac4]
        mov ebx, eax
        mov al, byte ptr [esi + 1]
        mov cl, byte ptr [edi + 1]
        shl eax, 1
        shl ecx, 1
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
        shl ebp, 5
        shr eax, 2
        shr ecx, 2
        and eax, 0xf8
        and ecx, 0xf8
        add eax, dword ptr [D_0047442c]
        shr eax, 1
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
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
        mov ebx, dword ptr [D_0048dabc]
        xor eax, eax
        add edi, 2
        dec ebx
        jne l448514
        pop ebp
    l4485c7:
    }
}

// Tinted mask: (colour + tint) / 2 blended in by mask * alpha.
// FUNCTION: PINBALL 0x004485d0
void __fastcall TBBlend_4485d0(void* p1, void* p2, TBRGB color, int n, float alpha)
{
    void* s = p1;
    TBRGB c = color;
    void* d = p2;
    __asm {
        mov ebx, n
        test ebx, ebx
        je l4486cf
        fld alpha
        fld dword ptr [D_0047441c]
        fmulp st(1), st
        mov eax, dword ptr [D_00474428]
        mov edx, dword ptr [D_0047442c]
        mov ecx, dword ptr [D_00474430]
        add eax, c.r
        add edx, c.g
        add ecx, c.b
        fistp dword ptr [D_0048dac4]
        shr eax, 1
        shr edx, 1
        shr ecx, 1
        mov dword ptr [D_0048dab8], eax
        mov dword ptr [D_0048dab4], edx
        mov dword ptr [D_0048daac], ecx
        mov esi, s
        mov edi, d
        xor eax, eax
        push ebp
    l448647:
        mov dword ptr [D_0048dabc], ebx
        mov al, byte ptr [esi]
        mul dword ptr [D_0048dac4]
        mov ebx, eax
        mov cl, byte ptr [edi + 1]
        mov eax, dword ptr [D_0048dab8]
        shl ecx, 1
        and ecx, 0xf8
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        mov ebp, eax
        mov cx, word ptr [edi]
        mov eax, dword ptr [D_0048dab4]
        shl ebp, 5
        shr ecx, 2
        and ecx, 0xf8
        sub eax, ecx
        mul ebx
        sar eax, 0x10
        add eax, ecx
        shr eax, 3
        add ebp, eax
        mov cl, byte ptr [edi]
        mov eax, dword ptr [D_0048daac]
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
        mov ebx, dword ptr [D_0048dabc]
        xor eax, eax
        add edi, 2
        dec ebx
        jne l448647
        pop ebp
    l4486cf:
    }
}
