// Hand-written MASM blitter 0x44a541 (end of the blitter module, after toolbox2asm's asm_blit2.cpp):
// reproduced as a naked function with MSVC inline asm (generator: toolbox2asm's gen.py).
#define TB_NAKED __declspec(naked)

extern "C" char D_0044a614[];
extern "C" char D_0044a635[];
extern "C" char D_0044a646[];
extern "C" char D_0044a658[];
extern "C" char D_0044a667[];
extern "C" char D_0044a67e[];
extern "C" char D_0044a68f[];
extern "C" char D_0044a6a1[];
extern "C" char D_0044a6b0[];
extern "C" char D_0044a6c4[];
extern "C" char D_0044a6e1[];
extern "C" char D_0044a720[];
extern "C" char D_0044a737[];
extern "C" char D_0044a748[];
extern "C" char D_0044a75a[];
extern "C" char D_0044a769[];
extern "C" char D_0044a780[];
extern "C" char D_0044a791[];
extern "C" char D_0044a7a3[];
extern "C" char D_0044a7b2[];
extern "C" char D_0044a7d1[];

// Not a pixel blitter: a midpoint ellipse rasterizer. Args (cdecl): [ebp+8] = array of 0x40-byte
// row records, [ebp+0xc] = bounding RECT. Region 1 (shallow slope) then region 2 run with fixed
// point (<<16) decision terms in the frame; each step handles the mirrored rows from the top (edi,
// walking +0x40) and bottom (esi, walking -0x40). For each row the record's span (+0xc start,
// +0x38 length) is cut to the ellipse's x range: +4/+8 get the new ends and bits are ORed into +0
// (4 = nothing left, 8 / 0x10 = cut on the left / right). Leading `add esp,-0x48` is MASM style.
// FUNCTION: PINBALL 0x0044a541
extern "C" TB_NAKED void TBEllipseClipSpans()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x48
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov dword ptr [ebp - 0x1c], 0x40
        mov esi, dword ptr [ebp + 0xc]
        mov ebx, dword ptr [esi + 8]
        sub ebx, dword ptr [esi]
        inc ebx
        mov eax, ebx
        shr eax, 1
        adc eax, dword ptr [esi]
        mov dword ptr [ebp - 0xc], eax
        mov eax, dword ptr [esi + 0xc]
        sub eax, dword ptr [esi + 4]
        inc eax
        mov dword ptr [ebp - 0x10], eax
        shl eax, 0x10
        cdq 
        div ebx
        mul eax
        shrd eax, edx, 0x10
        mov ecx, eax
        mov dword ptr [ebp - 8], 0
        mov dword ptr [ebp - 0x14], 0
        mov eax, dword ptr [ebp - 0x10]
        shr eax, 1
        rcl dword ptr [ebp - 0x14], 1
        mov dword ptr [ebp - 4], eax
        mul eax
        mov dword ptr [ebp - 0x2c], eax
        shl eax, 0x10
        div ecx
        mov dword ptr [ebp - 0x3c], eax
        shl eax, 1
        mov dword ptr [ebp - 0x40], eax
        shl eax, 1
        mov dword ptr [ebp - 0x44], eax
        add eax, dword ptr [ebp - 0x40]
        mov dword ptr [ebp - 0x48], eax
        mov eax, dword ptr [ebp - 0x2c]
        shl eax, 1
        mov dword ptr [ebp - 0x30], eax
        shl eax, 1
        mov dword ptr [ebp - 0x34], eax
        add eax, dword ptr [ebp - 0x30]
        mov dword ptr [ebp - 0x38], eax
        mov eax, 1
        sub eax, dword ptr [ebp - 0x3c]
        mul dword ptr [ebp - 0x30]
        add eax, dword ptr [ebp - 0x3c]
        mov ecx, eax
        mov eax, dword ptr [ebp - 4]
        dec eax
        mul dword ptr [ebp - 4]
        mul dword ptr [ebp - 0x40]
        add eax, ecx
        mov dword ptr [ebp - 0x28], eax
        mov eax, dword ptr [ebp - 0x10]
        dec eax
        mul dword ptr [ebp - 0x1c]
        mov esi, eax
        mov edi, dword ptr [ebp + 8]
        add esi, edi
        mov dword ptr [ebp - 0x18], esi
        mov eax, dword ptr [ebp - 4]
        mul dword ptr [ebp - 0x3c]
        mov edx, eax
        mov ebx, 0
        mov ecx, 0xffffffff
        add ecx, dword ptr [ebp - 0x14]
        cmp edx, ebx
        jle L_44a6e1
L_44a614:
        cmp dword ptr [ebp - 0x28], 0
        jl L_44a6c4
        mov eax, dword ptr [ebp - 0xc]
        add eax, ecx
        sub eax, dword ptr [edi + 0xc]
        sub eax, dword ptr [edi + 0x38]
        jns short L_44a646
        add dword ptr [edi + 0x38], eax
        jns short L_44a635
        or dword ptr [edi], 4
        jmp short L_44a646
L_44a635:
        mov eax, dword ptr [ebp - 0xc]
        add eax, ecx
        mov dword ptr [edi + 8], eax
        mov eax, dword ptr [edi + 0xc]
        mov dword ptr [edi + 4], eax
        or dword ptr [edi], 0x10
L_44a646:
        mov eax, dword ptr [edi + 0xc]
        sub eax, dword ptr [ebp - 0xc]
        jns short L_44a667
        add dword ptr [edi + 0x38], eax
        jns short L_44a658
        or dword ptr [edi], 4
        jmp short L_44a667
L_44a658:
        mov eax, dword ptr [ebp - 0xc]
        mov dword ptr [edi + 4], eax
        add eax, dword ptr [edi + 0x38]
        mov dword ptr [edi + 8], eax
        or dword ptr [edi], 8
L_44a667:
        mov eax, dword ptr [ebp - 0xc]
        add eax, ecx
        sub eax, dword ptr [esi + 0xc]
        sub eax, dword ptr [esi + 0x38]
        jns short L_44a68f
        add dword ptr [esi + 0x38], eax
        jns short L_44a67e
        or dword ptr [esi], 4
        jmp short L_44a68f
L_44a67e:
        mov eax, dword ptr [ebp - 0xc]
        add eax, ecx
        mov dword ptr [esi + 8], eax
        mov eax, dword ptr [esi + 0xc]
        mov dword ptr [esi + 4], eax
        or dword ptr [esi], 0x10
L_44a68f:
        mov eax, dword ptr [esi + 0xc]
        sub eax, dword ptr [ebp - 0xc]
        jns short L_44a6b0
        add dword ptr [esi + 0x38], eax
        jns short L_44a6a1
        or dword ptr [esi], 4
        jmp short L_44a6b0
L_44a6a1:
        mov eax, dword ptr [ebp - 0xc]
        mov dword ptr [esi + 4], eax
        add eax, dword ptr [esi + 0x38]
        mov dword ptr [esi + 8], eax
        or dword ptr [esi], 8
L_44a6b0:
        add edi, 0x40
        sub esi, 0x40
        dec dword ptr [ebp - 4]
        sub edx, dword ptr [ebp - 0x3c]
        mov eax, edx
        shl eax, 2
        sub dword ptr [ebp - 0x28], eax
L_44a6c4:
        dec dword ptr [ebp - 0xc]
        add ecx, 2
        inc dword ptr [ebp - 8]
        mov eax, dword ptr [ebp - 0x38]
        lea eax, [eax + ebx*4]
        add dword ptr [ebp - 0x28], eax
        add ebx, dword ptr [ebp - 0x2c]
        cmp edx, ebx
        jg L_44a614
L_44a6e1:
        mov eax, dword ptr [ebp - 8]
        inc eax
        mul dword ptr [ebp - 8]
        mul dword ptr [ebp - 0x30]
        mov dword ptr [ebp - 0x28], eax
        mov eax, dword ptr [ebp - 4]
        sub eax, 2
        mul dword ptr [ebp - 4]
        inc eax
        mul dword ptr [ebp - 0x40]
        add dword ptr [ebp - 0x28], eax
        mov eax, 1
        sub eax, dword ptr [ebp - 0x40]
        mul dword ptr [ebp - 0x2c]
        add dword ptr [ebp - 0x28], eax
        mov eax, dword ptr [ebp - 4]
        mul dword ptr [ebp - 0x44]
        mov ebx, eax
        mov eax, dword ptr [ebp - 8]
        mul dword ptr [ebp - 0x34]
        mov dword ptr [ebp - 0x20], eax
        mov edx, dword ptr [ebp - 0x28]
L_44a720:
        mov eax, dword ptr [ebp - 0xc]
        add eax, ecx
        sub eax, dword ptr [edi + 0xc]
        sub eax, dword ptr [edi + 0x38]
        jns short L_44a748
        add dword ptr [edi + 0x38], eax
        jns short L_44a737
        or dword ptr [edi], 4
        jmp short L_44a748
L_44a737:
        mov eax, dword ptr [ebp - 0xc]
        add eax, ecx
        mov dword ptr [edi + 8], eax
        mov eax, dword ptr [edi + 0xc]
        mov dword ptr [edi + 4], eax
        or dword ptr [edi], 0x10
L_44a748:
        mov eax, dword ptr [edi + 0xc]
        sub eax, dword ptr [ebp - 0xc]
        jns short L_44a769
        add dword ptr [edi + 0x38], eax
        jns short L_44a75a
        or dword ptr [edi], 4
        jmp short L_44a769
L_44a75a:
        mov eax, dword ptr [ebp - 0xc]
        mov dword ptr [edi + 4], eax
        add eax, dword ptr [edi + 0x38]
        mov dword ptr [edi + 8], eax
        or dword ptr [edi], 8
L_44a769:
        mov eax, dword ptr [ebp - 0xc]
        add eax, ecx
        sub eax, dword ptr [esi + 0xc]
        sub eax, dword ptr [esi + 0x38]
        jns short L_44a791
        add dword ptr [esi + 0x38], eax
        jns short L_44a780
        or dword ptr [esi], 4
        jmp short L_44a791
L_44a780:
        mov eax, dword ptr [ebp - 0xc]
        add eax, ecx
        mov dword ptr [esi + 8], eax
        mov eax, dword ptr [esi + 0xc]
        mov dword ptr [esi + 4], eax
        or dword ptr [esi], 0x10
L_44a791:
        mov eax, dword ptr [esi + 0xc]
        sub eax, dword ptr [ebp - 0xc]
        jns short L_44a7b2
        add dword ptr [esi + 0x38], eax
        jns short L_44a7a3
        or dword ptr [esi], 4
        jmp short L_44a7b2
L_44a7a3:
        mov eax, dword ptr [ebp - 0xc]
        mov dword ptr [esi + 4], eax
        add eax, dword ptr [esi + 0x38]
        mov dword ptr [esi + 8], eax
        or dword ptr [esi], 8
L_44a7b2:
        add edi, 0x40
        sub esi, 0x40
        cmp edx, 0
        jg short L_44a7d1
        inc dword ptr [ebp - 8]
        add ecx, 2
        dec dword ptr [ebp - 0xc]
        mov eax, dword ptr [ebp - 0x20]
        add eax, dword ptr [ebp - 0x34]
        mov dword ptr [ebp - 0x20], eax
        add edx, eax
L_44a7d1:
        add edx, dword ptr [ebp - 0x48]
        sub edx, ebx
        sub ebx, dword ptr [ebp - 0x44]
        dec dword ptr [ebp - 4]
        jns L_44a720
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        pop eax
        leave 
        ret 
    }
}
