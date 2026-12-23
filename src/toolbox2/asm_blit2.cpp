// Toolbox software blitters, part 2: the span-blend selector, the rotated 8->8 blitters
// (g_tbRotBlit8 0x474460, g_tbScaleRot8 0x4744e0), the rectangle fills (g_tbFill16 0x474560,
// g_tbFill8 0x4745e0) and the span rasterizers behind TBBuffer::DrawLine / DrawEllipse.
// Table mode bits and the variants (key, remap, onto-0, checkerboard, XOR) are as described in
// asm_blit1.cpp. All cdecl with an ebp frame, except the selector.
// DECOMP: hand-written MASM in the original (no C prologue patterns, no 16-byte alignment),
// reproduced as naked functions with MSVC inline asm; D_xxxxxxxx are absolute addresses.
#define TB_NAKED __declspec(naked)

extern "C" char D_00447920[];
extern "C" char D_00447a00[];
extern "C" char D_00447b10[];
extern "C" char D_00447be0[];
extern "C" char D_00447cd0[];
extern "C" char D_00447e80[];
extern "C" char D_00448000[];
extern "C" char D_00448100[];
extern "C" char D_00448220[];
extern "C" char D_00448380[];
extern "C" char D_004484e0[];
extern "C" char D_004485d0[];
extern "C" char D_0044871a[];
extern "C" char D_00448748[];
extern "C" char D_00448771[];
extern "C" char D_004487ab[];
extern "C" char D_004487d9[];
extern "C" char D_00448801[];
extern "C" char D_00448827[];
extern "C" char D_0044882a[];
extern "C" char D_00448859[];
extern "C" char D_0044885c[];
extern "C" char D_00448865[];
extern "C" char D_00448890[];
extern "C" char D_00448893[];
extern "C" char D_004488c8[];
extern "C" char D_004488cb[];
extern "C" char D_004488da[];
extern "C" char D_00448905[];
extern "C" char D_00448908[];
extern "C" char D_00448916[];
extern "C" char D_00448941[];
extern "C" char D_00448944[];
extern "C" char D_00448958[];
extern "C" char D_00448988[];
extern "C" char D_00448994[];
extern "C" char D_0044899d[];
extern "C" char D_004489cf[];
extern "C" char D_004489db[];
extern "C" char D_004489e9[];
extern "C" char D_00448a1b[];
extern "C" char D_00448a27[];
extern "C" char D_00448a36[];
extern "C" char D_00448a68[];
extern "C" char D_00448a74[];
extern "C" char D_00448a88[];
extern "C" char D_00448aba[];
extern "C" char D_00448ac6[];
extern "C" char D_00448ad9[];
extern "C" char D_00448b0b[];
extern "C" char D_00448b17[];
extern "C" char D_00448b30[];
extern "C" char D_00448b5d[];
extern "C" char D_00448b60[];
extern "C" char D_00448b69[];
extern "C" char D_00448b94[];
extern "C" char D_00448b97[];
extern "C" char D_00448ba6[];
extern "C" char D_00448bd6[];
extern "C" char D_00448be2[];
extern "C" char D_00448bf0[];
extern "C" char D_00448c22[];
extern "C" char D_00448c2e[];
extern "C" char D_00448c42[];
extern "C" char D_00448cd0[];
extern "C" char D_00448cd7[];
extern "C" char D_00448d7c[];
extern "C" char D_00448d83[];
extern "C" char D_00448d8c[];
extern "C" char D_00448e2d[];
extern "C" char D_00448e34[];
extern "C" char D_00448edf[];
extern "C" char D_00448ee6[];
extern "C" char D_00448ef5[];
extern "C" char D_00448f96[];
extern "C" char D_00448f9d[];
extern "C" char D_00448fab[];
extern "C" char D_0044904c[];
extern "C" char D_00449053[];
extern "C" char D_00449067[];
extern "C" char D_00449110[];
extern "C" char D_00449120[];
extern "C" char D_00449129[];
extern "C" char D_004491d2[];
extern "C" char D_004491e2[];
extern "C" char D_004491f0[];
extern "C" char D_00449299[];
extern "C" char D_004492a9[];
extern "C" char D_004492b8[];
extern "C" char D_00449361[];
extern "C" char D_00449371[];
extern "C" char D_00449385[];
extern "C" char D_0044942e[];
extern "C" char D_0044943e[];
extern "C" char D_00449451[];
extern "C" char D_004494fa[];
extern "C" char D_0044950a[];
extern "C" char D_00449523[];
extern "C" char D_004495c4[];
extern "C" char D_004495cb[];
extern "C" char D_004495d4[];
extern "C" char D_00449675[];
extern "C" char D_0044967c[];
extern "C" char D_0044968b[];
extern "C" char D_00449734[];
extern "C" char D_00449744[];
extern "C" char D_00449752[];
extern "C" char D_004497fb[];
extern "C" char D_0044980b[];
extern "C" char D_0044981f[];
extern "C" char D_0044986d[];
extern "C" char D_00449875[];
extern "C" char D_00449880[];
extern "C" char D_0044988b[];
extern "C" char D_0044989a[];
extern "C" char D_004498c3[];
extern "C" char D_004498cc[];
extern "C" char D_00449903[];
extern "C" char D_0044990b[];
extern "C" char D_00449913[];
extern "C" char D_00449947[];
extern "C" char D_0044994f[];
extern "C" char D_0044995d[];
extern "C" char D_00449989[];
extern "C" char D_004499bb[];
extern "C" char D_004499c4[];
extern "C" char D_004499fb[];
extern "C" char D_00449a03[];
extern "C" char D_00449a0b[];
extern "C" char D_00449a3f[];
extern "C" char D_00449a47[];
extern "C" char D_00449a55[];
extern "C" char D_00449a8e[];
extern "C" char D_00449a96[];
extern "C" char D_00449a9e[];
extern "C" char D_00449aa9[];
extern "C" char D_00449ab8[];
extern "C" char D_00449ae6[];
extern "C" char D_00449b14[];
extern "C" char D_00449b1b[];
extern "C" char D_00449b4d[];
extern "C" char D_00449b54[];
extern "C" char D_00449b88[];
extern "C" char D_00449b90[];
extern "C" char D_00449b97[];
extern "C" char D_00449bce[];
extern "C" char D_00449bd6[];
extern "C" char D_00449bdd[];
extern "C" char D_00449c0e[];
extern "C" char D_00449c16[];
extern "C" char D_00449c22[];
extern "C" char D_00449c59[];
extern "C" char D_00449c61[];
extern "C" char D_00449c6d[];
extern "C" char D_00449c96[];
extern "C" char D_00449cca[];
extern "C" char D_00449cf8[];
extern "C" char D_00449cff[];
extern "C" char D_00449d31[];
extern "C" char D_00449d38[];
extern "C" char D_00449d6c[];
extern "C" char D_00449d74[];
extern "C" char D_00449d7b[];
extern "C" char D_00449db2[];
extern "C" char D_00449dba[];
extern "C" char D_00449dc1[];
extern "C" char D_00449df2[];
extern "C" char D_00449dfa[];
extern "C" char D_00449e06[];
extern "C" char D_00449e3d[];
extern "C" char D_00449e45[];
extern "C" char D_00449e51[];
extern "C" char D_00449e93[];
extern "C" char D_00449e9d[];
extern "C" char D_00449eb5[];
extern "C" char D_00449ebb[];
extern "C" char D_00449ec1[];
extern "C" char D_00449ecb[];
extern "C" char D_00449efd[];
extern "C" char D_00449f07[];
extern "C" char D_00449f19[];
extern "C" char D_00449f25[];
extern "C" char D_00449f75[];
extern "C" char D_00449f92[];
extern "C" char D_00449fb4[];
extern "C" char D_00449fd5[];
extern "C" char D_00449fec[];
extern "C" char D_00449ff8[];
extern "C" char D_0044a021[];
extern "C" char D_0044a02b[];
extern "C" char D_0044a040[];
extern "C" char D_0044a04c[];
extern "C" char D_0044a06e[];
extern "C" char D_0044a09a[];
extern "C" char D_0044a0c4[];
extern "C" char D_0044a1af[];
extern "C" char D_0044a1ee[];
extern "C" char D_0044a207[];
extern "C" char D_0044a246[];
extern "C" char D_0044a28c[];
extern "C" char D_0044a3b9[];
extern "C" char D_0044a43a[];
extern "C" char D_0044a453[];
extern "C" char D_0044a498[];
extern "C" char D_0044a4f0[];
extern "C" char D_0044a52f[];
extern "C" char D_00457130[];
extern "C" char D_00457220[];
extern "C" char D_00457330[];
extern "C" char D_00457400[];
extern "C" char D_004574f0[];
extern "C" char D_004576a0[];
extern "C" char D_00457820[];
extern "C" char D_00457920[];
extern "C" char D_00457a40[];
extern "C" char D_00457ba0[];
extern "C" char D_00457d00[];
extern "C" char D_00457df0[];
extern "C" char g_tbRemapTable[];    // 0x00474200 256-byte index remap (draw flag 0x100)
extern "C" char g_tbScaleRotRowStepCarry[]; // 0x00474448 ScaleRot8 row step + one row
extern "C" char g_tbScaleRotRowStep[]; // 0x0047444c ScaleRot8 row step
extern "C" char g_tbLineStepCarry[]; // 0x0047466c TBLineSpans x step + one (error-term carry)
extern "C" char g_tbLineStep[];      // 0x00474670 TBLineSpans x step per row
extern "C" char g_tbLineRunCarry[];  // 0x00474674 TBLineSpans run length + one
extern "C" char g_tbLineRun[];       // 0x00474678 TBLineSpans run length - 1
extern "C" char D_0048dac8[];
extern "C" char D_0048dacc[];
extern "C" char D_0048dad0[];
extern "C" char D_0048dad4[];

// TBSelectBlend (register args: ecx = buffer flags, edx = pixel format, 565 or 555 as decimal
// numbers = 0x235 / 0x22b). Points the four span-blend slots (0x48dac8 16-bit copy, 0x48dacc
// 16-bit + alpha byte copy, 0x48dad4 8-bit mask, 0x48dad0 solid fill) at the 565 blenders
// (asm_blend16*.cpp) or the 555 ones (asm_blend8.cpp): flags 0x1000 = additive set,
// 0x2000 = tinted set, else plain alpha. Any other format leaves the slots alone.
// FUNCTION: PINBALL 0x004486e0
extern "C" TB_NAKED void TBSelectBlend()
{
    __asm {
        cmp edx, 0x235
        jne L_448771
        test ch, 0x10
        je short L_44871a
        mov dword ptr [D_0048dac8], offset D_004574f0
        mov dword ptr [D_0048dacc], offset D_00457820
        mov dword ptr [D_0048dad4], offset D_00457920
        mov dword ptr [D_0048dad0], offset D_004576a0
        ret 
L_44871a:
        test ch, 0x20
        je short L_448748
        mov dword ptr [D_0048dac8], offset D_00457a40
        mov dword ptr [D_0048dacc], offset D_00457d00
        mov dword ptr [D_0048dad4], offset D_00457df0
        mov dword ptr [D_0048dad0], offset D_00457ba0
        ret 
L_448748:
        mov dword ptr [D_0048dac8], offset D_00457130
        mov dword ptr [D_0048dacc], offset D_00457330
        mov dword ptr [D_0048dad4], offset D_00457400
        mov dword ptr [D_0048dad0], offset D_00457220
        ret 
L_448771:
        cmp edx, 0x22b
        jne L_448801
        test ch, 0x10
        je short L_4487ab
        mov dword ptr [D_0048dac8], offset D_00447cd0
        mov dword ptr [D_0048dacc], offset D_00448000
        mov dword ptr [D_0048dad4], offset D_00448100
        mov dword ptr [D_0048dad0], offset D_00447e80
        ret 
L_4487ab:
        test ch, 0x20
        je short L_4487d9
        mov dword ptr [D_0048dac8], offset D_00448220
        mov dword ptr [D_0048dacc], offset D_004484e0
        mov dword ptr [D_0048dad4], offset D_004485d0
        mov dword ptr [D_0048dad0], offset D_00448380
        ret 
L_4487d9:
        mov dword ptr [D_0048dac8], offset D_00447920
        mov dword ptr [D_0048dacc], offset D_00447b10
        mov dword ptr [D_0048dad4], offset D_00447be0
        mov dword ptr [D_0048dad0], offset D_00447a00
L_448801:
        ret 
    }
}

// ---- Rotated 8->8 (g_tbRotBlit8) ----
// Args (ebp+): 8 dst, 0xc src, 0x10 w, 0x14 h, 0x18 src step per dst pixel, 0x1c src step per
// dst row, 0x20 dst skip, 0x24 parity. DrawRotated passes +-image pitch as the pixel step, so
// each dst row walks a source column.
// Rotated 8->8, opaque. g_tbRotBlit8[0]
// FUNCTION: PINBALL 0x00448810
extern "C" TB_NAKED void TBRotBlit8()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, dword ptr [ebp + 0x18]
L_448827:
        mov ecx, dword ptr [ebp + 0x10]
L_44882a:
        mov bl, byte ptr [esi]
        mov byte ptr [edi], bl
        add esi, eax
        inc edi
        dec ecx
        jne short L_44882a
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448827
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, 0 = transparent. g_tbRotBlit8[1]
// FUNCTION: PINBALL 0x00448842
extern "C" TB_NAKED void TBRotBlit8Keyed()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, dword ptr [ebp + 0x18]
L_448859:
        mov ecx, dword ptr [ebp + 0x10]
L_44885c:
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_448865
        mov byte ptr [edi], bl
L_448865:
        add esi, eax
        inc edi
        dec ecx
        jne short L_44885c
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448859
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, remapped through 0x474200. g_tbRotBlit8[2]
// FUNCTION: PINBALL 0x00448879
extern "C" TB_NAKED void TBRotBlit8Remap()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, dword ptr [ebp + 0x18]
L_448890:
        mov ecx, dword ptr [ebp + 0x10]
L_448893:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        mov byte ptr [edi], bl
        add esi, eax
        inc edi
        dec ecx
        jne short L_448893
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448890
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, remapped through 0x474200, 0 = transparent. g_tbRotBlit8[3]
// FUNCTION: PINBALL 0x004488b1
extern "C" TB_NAKED void TBRotBlit8RemapKeyed()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, dword ptr [ebp + 0x18]
L_4488c8:
        mov ecx, dword ptr [ebp + 0x10]
L_4488cb:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_4488da
        mov byte ptr [edi], bl
L_4488da:
        add esi, eax
        inc edi
        dec ecx
        jne short L_4488cb
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_4488c8
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, 0 = transparent, only onto dst pixels that are 0. g_tbRotBlit8[4,5,20,21]
// FUNCTION: PINBALL 0x004488ee
extern "C" TB_NAKED void TBRotBlit8KeyedBehind()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, dword ptr [ebp + 0x18]
L_448905:
        mov ecx, dword ptr [ebp + 0x10]
L_448908:
        cmp byte ptr [edi], 0
        jne short L_448916
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_448916
        mov byte ptr [edi], bl
L_448916:
        add esi, eax
        inc edi
        dec ecx
        jne short L_448908
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448905
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, remapped through 0x474200, 0 = transparent, only onto dst pixels that are 0. g_tbRotBlit8[6,7,22,23]
// FUNCTION: PINBALL 0x0044892a
extern "C" TB_NAKED void TBRotBlit8RemapKeyedBehind()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, dword ptr [ebp + 0x18]
L_448941:
        mov ecx, dword ptr [ebp + 0x10]
L_448944:
        cmp byte ptr [edi], 0
        jne short L_448958
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_448958
        mov byte ptr [edi], bl
L_448958:
        add esi, eax
        inc edi
        dec ecx
        jne short L_448944
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448941
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, checkerboard (every other pixel). g_tbRotBlit8[8]
// FUNCTION: PINBALL 0x0044896c
extern "C" TB_NAKED void TBRotBlit8Checker()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        and dword ptr [ebp + 0x24], 1
        xor dword ptr [ebp + 0x24], 1
        mov eax, dword ptr [ebp + 0x18]
L_448988:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_448994:
        xor bh, 1
        jne short L_44899d
        mov bl, byte ptr [esi]
        mov byte ptr [edi], bl
L_44899d:
        add esi, eax
        inc edi
        dec ecx
        jne short L_448994
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448988
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, 0 = transparent, checkerboard (every other pixel). g_tbRotBlit8[9]
// FUNCTION: PINBALL 0x004489b3
extern "C" TB_NAKED void TBRotBlit8KeyedChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        and dword ptr [ebp + 0x24], 1
        xor dword ptr [ebp + 0x24], 1
        mov eax, dword ptr [ebp + 0x18]
L_4489cf:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_4489db:
        xor bh, 1
        jne short L_4489e9
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_4489e9
        mov byte ptr [edi], bl
L_4489e9:
        add esi, eax
        inc edi
        dec ecx
        jne short L_4489db
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_4489cf
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, remapped through 0x474200, checkerboard (every other pixel). g_tbRotBlit8[10]
// FUNCTION: PINBALL 0x004489ff
extern "C" TB_NAKED void TBRotBlit8RemapChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        and dword ptr [ebp + 0x24], 1
        xor dword ptr [ebp + 0x24], 1
        mov eax, dword ptr [ebp + 0x18]
L_448a1b:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_448a27:
        xor bh, 1
        jne short L_448a36
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        mov byte ptr [edi], bl
L_448a36:
        add esi, eax
        inc edi
        dec ecx
        jne short L_448a27
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448a1b
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, remapped through 0x474200, 0 = transparent, checkerboard (every other pixel). g_tbRotBlit8[11]
// FUNCTION: PINBALL 0x00448a4c
extern "C" TB_NAKED void TBRotBlit8RemapKeyedChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        and dword ptr [ebp + 0x24], 1
        xor dword ptr [ebp + 0x24], 1
        mov eax, dword ptr [ebp + 0x18]
L_448a68:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_448a74:
        xor bh, 1
        jne short L_448a88
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_448a88
        mov byte ptr [edi], bl
L_448a88:
        add esi, eax
        inc edi
        dec ecx
        jne short L_448a74
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448a68
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, 0 = transparent, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbRotBlit8[12,13,28,29]
// FUNCTION: PINBALL 0x00448a9e
extern "C" TB_NAKED void TBRotBlit8KeyedBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        and dword ptr [ebp + 0x24], 1
        xor dword ptr [ebp + 0x24], 1
        mov eax, dword ptr [ebp + 0x18]
L_448aba:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_448ac6:
        xor bh, 1
        jne short L_448ad9
        cmp byte ptr [edi], 0
        jne short L_448ad9
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_448ad9
        mov byte ptr [edi], bl
L_448ad9:
        add esi, eax
        inc edi
        dec ecx
        jne short L_448ac6
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448aba
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, remapped through 0x474200, 0 = transparent, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbRotBlit8[14,15,30,31]
// FUNCTION: PINBALL 0x00448aef
extern "C" TB_NAKED void TBRotBlit8RemapKeyedBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        and dword ptr [ebp + 0x24], 1
        xor dword ptr [ebp + 0x24], 1
        mov eax, dword ptr [ebp + 0x18]
L_448b0b:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_448b17:
        xor bh, 1
        jne short L_448b30
        cmp byte ptr [edi], 0
        jne short L_448b30
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_448b30
        mov byte ptr [edi], bl
L_448b30:
        add esi, eax
        inc edi
        dec ecx
        jne short L_448b17
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448b0b
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, 0 = transparent, XORed onto dst. g_tbRotBlit8[16,17]
// FUNCTION: PINBALL 0x00448b46
extern "C" TB_NAKED void TBRotBlit8KeyedXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, dword ptr [ebp + 0x18]
L_448b5d:
        mov ecx, dword ptr [ebp + 0x10]
L_448b60:
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_448b69
        xor byte ptr [edi], bl
L_448b69:
        add esi, eax
        inc edi
        dec ecx
        jne short L_448b60
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448b5d
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, remapped through 0x474200, 0 = transparent, XORed onto dst. g_tbRotBlit8[18,19]
// FUNCTION: PINBALL 0x00448b7d
extern "C" TB_NAKED void TBRotBlit8RemapKeyedXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, dword ptr [ebp + 0x18]
L_448b94:
        mov ecx, dword ptr [ebp + 0x10]
L_448b97:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_448ba6
        xor byte ptr [edi], bl
L_448ba6:
        add esi, eax
        inc edi
        dec ecx
        jne short L_448b97
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448b94
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, 0 = transparent, checkerboard (every other pixel), XORed onto dst. g_tbRotBlit8[24,25]
// FUNCTION: PINBALL 0x00448bba
extern "C" TB_NAKED void TBRotBlit8KeyedCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        and dword ptr [ebp + 0x24], 1
        xor dword ptr [ebp + 0x24], 1
        mov eax, dword ptr [ebp + 0x18]
L_448bd6:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_448be2:
        xor bh, 1
        jne short L_448bf0
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_448bf0
        xor byte ptr [edi], bl
L_448bf0:
        add esi, eax
        inc edi
        dec ecx
        jne short L_448be2
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448bd6
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// Rotated 8->8, remapped through 0x474200, 0 = transparent, checkerboard (every other pixel), XORed onto dst. g_tbRotBlit8[26,27]
// FUNCTION: PINBALL 0x00448c06
extern "C" TB_NAKED void TBRotBlit8RemapKeyedCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        and dword ptr [ebp + 0x24], 1
        xor dword ptr [ebp + 0x24], 1
        mov eax, dword ptr [ebp + 0x18]
L_448c22:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_448c2e:
        xor bh, 1
        jne short L_448c42
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_448c42
        xor byte ptr [edi], bl
L_448c42:
        add esi, eax
        inc edi
        dec ecx
        jne short L_448c2e
        add edi, dword ptr [ebp + 0x20]
        add esi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_448c22
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// ---- Scaled rotated 8->8 (g_tbScaleRot8) ----
// Scaled-blit args (see asm_blit1.cpp), 0x40 bit 0 = dst steps -1 per pixel. Along a dst row
// src moves by whole source rows (32.32 step; row steps in 0x47444c, one row more in 0x474448
// on fraction carry); each dst row moves src along by columns.
// Scaled rotated 8->8, opaque. g_tbScaleRot8[0]
// FUNCTION: PINBALL 0x00448c58
extern "C" TB_NAKED void TBScaleRot8()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_448cd0
        mov dword ptr [ebp - 0x14], 0xffffffff
L_448cd0:
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_448cd7:
        mov bl, byte ptr [esi]
        mov byte ptr [edi], bl
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_448cd7
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_448cd0
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, 0 = transparent. g_tbScaleRot8[1]
// FUNCTION: PINBALL 0x00448d04
extern "C" TB_NAKED void TBScaleRot8Keyed()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_448d7c
        mov dword ptr [ebp - 0x14], 0xffffffff
L_448d7c:
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_448d83:
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_448d8c
        mov byte ptr [edi], bl
L_448d8c:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_448d83
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_448d7c
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, remapped through 0x474200. g_tbScaleRot8[2]
// FUNCTION: PINBALL 0x00448db5
extern "C" TB_NAKED void TBScaleRot8Remap()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_448e2d
        mov dword ptr [ebp - 0x14], 0xffffffff
L_448e2d:
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_448e34:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        mov byte ptr [edi], bl
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_448e34
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_448e2d
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, remapped through 0x474200, 0 = transparent. g_tbScaleRot8[3]
// FUNCTION: PINBALL 0x00448e67
extern "C" TB_NAKED void TBScaleRot8RemapKeyed()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_448edf
        mov dword ptr [ebp - 0x14], 0xffffffff
L_448edf:
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_448ee6:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_448ef5
        mov byte ptr [edi], bl
L_448ef5:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_448ee6
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_448edf
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, 0 = transparent, only onto dst pixels that are 0. g_tbScaleRot8[4,5,20,21]
// FUNCTION: PINBALL 0x00448f1e
extern "C" TB_NAKED void TBScaleRot8KeyedBehind()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_448f96
        mov dword ptr [ebp - 0x14], 0xffffffff
L_448f96:
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_448f9d:
        cmp byte ptr [edi], 0
        jne short L_448fab
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_448fab
        mov byte ptr [edi], bl
L_448fab:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_448f9d
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_448f96
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, remapped through 0x474200, 0 = transparent, only onto dst pixels that are 0. g_tbScaleRot8[6,7,22,23]
// FUNCTION: PINBALL 0x00448fd4
extern "C" TB_NAKED void TBScaleRot8RemapKeyedBehind()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_44904c
        mov dword ptr [ebp - 0x14], 0xffffffff
L_44904c:
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_449053:
        cmp byte ptr [edi], 0
        jne short L_449067
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_449067
        mov byte ptr [edi], bl
L_449067:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_449053
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_44904c
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, checkerboard (every other pixel). g_tbScaleRot8[8]
// FUNCTION: PINBALL 0x00449090
extern "C" TB_NAKED void TBScaleRot8Checker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_449110
        mov dword ptr [ebp - 0x14], 0xffffffff
L_449110:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_449120:
        xor bh, 1
        jne short L_449129
        mov bl, byte ptr [esi]
        mov byte ptr [edi], bl
L_449129:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_449120
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_449110
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, 0 = transparent, checkerboard (every other pixel). g_tbScaleRot8[9]
// FUNCTION: PINBALL 0x00449152
extern "C" TB_NAKED void TBScaleRot8KeyedChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_4491d2
        mov dword ptr [ebp - 0x14], 0xffffffff
L_4491d2:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_4491e2:
        xor bh, 1
        jne short L_4491f0
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_4491f0
        mov byte ptr [edi], bl
L_4491f0:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_4491e2
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_4491d2
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, remapped through 0x474200, checkerboard (every other pixel). g_tbScaleRot8[10]
// FUNCTION: PINBALL 0x00449219
extern "C" TB_NAKED void TBScaleRot8RemapChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_449299
        mov dword ptr [ebp - 0x14], 0xffffffff
L_449299:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_4492a9:
        xor bh, 1
        jne short L_4492b8
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        mov byte ptr [edi], bl
L_4492b8:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_4492a9
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_449299
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, remapped through 0x474200, 0 = transparent, checkerboard (every other pixel). g_tbScaleRot8[11]
// FUNCTION: PINBALL 0x004492e1
extern "C" TB_NAKED void TBScaleRot8RemapKeyedChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_449361
        mov dword ptr [ebp - 0x14], 0xffffffff
L_449361:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_449371:
        xor bh, 1
        jne short L_449385
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_449385
        mov byte ptr [edi], bl
L_449385:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_449371
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_449361
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, 0 = transparent, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbScaleRot8[12,13,28,29]
// FUNCTION: PINBALL 0x004493ae
extern "C" TB_NAKED void TBScaleRot8KeyedBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_44942e
        mov dword ptr [ebp - 0x14], 0xffffffff
L_44942e:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_44943e:
        xor bh, 1
        jne short L_449451
        cmp byte ptr [edi], 0
        jne short L_449451
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_449451
        mov byte ptr [edi], bl
L_449451:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_44943e
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_44942e
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, remapped through 0x474200, 0 = transparent, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbScaleRot8[14,15,30,31]
// FUNCTION: PINBALL 0x0044947a
extern "C" TB_NAKED void TBScaleRot8RemapKeyedBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_4494fa
        mov dword ptr [ebp - 0x14], 0xffffffff
L_4494fa:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_44950a:
        xor bh, 1
        jne short L_449523
        cmp byte ptr [edi], 0
        jne short L_449523
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_449523
        mov byte ptr [edi], bl
L_449523:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_44950a
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_4494fa
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, 0 = transparent, XORed onto dst. g_tbScaleRot8[16,17]
// FUNCTION: PINBALL 0x0044954c
extern "C" TB_NAKED void TBScaleRot8KeyedXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_4495c4
        mov dword ptr [ebp - 0x14], 0xffffffff
L_4495c4:
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_4495cb:
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_4495d4
        xor byte ptr [edi], bl
L_4495d4:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_4495cb
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_4495c4
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, remapped through 0x474200, 0 = transparent, XORed onto dst. g_tbScaleRot8[18,19]
// FUNCTION: PINBALL 0x004495fd
extern "C" TB_NAKED void TBScaleRot8RemapKeyedXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_449675
        mov dword ptr [ebp - 0x14], 0xffffffff
L_449675:
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_44967c:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_44968b
        xor byte ptr [edi], bl
L_44968b:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_44967c
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_449675
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, 0 = transparent, checkerboard (every other pixel), XORed onto dst. g_tbScaleRot8[24,25]
// FUNCTION: PINBALL 0x004496b4
extern "C" TB_NAKED void TBScaleRot8KeyedCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_449734
        mov dword ptr [ebp - 0x14], 0xffffffff
L_449734:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_449744:
        xor bh, 1
        jne short L_449752
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_449752
        xor byte ptr [edi], bl
L_449752:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_449744
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_449734
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled rotated 8->8, remapped through 0x474200, 0 = transparent, checkerboard (every other pixel), XORed onto dst. g_tbScaleRot8[26,27]
// FUNCTION: PINBALL 0x0044977b
extern "C" TB_NAKED void TBScaleRot8RemapKeyedCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScaleRotRowStepCarry], eax
        add dword ptr [g_tbScaleRotRowStepCarry], ebx
        mov dword ptr [g_tbScaleRotRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp + 0x3c], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x10], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov dword ptr [ebp - 0x14], 1
        test dword ptr [ebp + 0x40], 1
        je short L_4497fb
        mov dword ptr [ebp - 0x14], 0xffffffff
L_4497fb:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x2c]
        mov edx, dword ptr [ebp + 0x3c]
        push esi
L_44980b:
        xor bh, 1
        jne short L_44981f
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_44981f
        xor byte ptr [edi], bl
L_44981f:
        add edx, dword ptr [ebp - 8]
        sbb eax, eax
        add esi, dword ptr [eax*4 + g_tbScaleRotRowStep]
        add edi, dword ptr [ebp - 0x14]
        dec ecx
        jne short L_44980b
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov edx, dword ptr [ebp - 4]
        add dword ptr [ebp - 0x10], edx
        adc esi, dword ptr [ebp - 0xc]
        dec dword ptr [ebp + 0x28]
        jne short L_4497fb
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// ---- Rectangle fills (g_tbFill16 / g_tbFill8) ----
// Args (ebp+): 8 dst, 0xc dst row skip, 0x10 w, 0x14 h, 0x18 colour, 0x1c parity. There is no
// source, so mode bit 1 (key) does nothing, nor does bit 2 (remap) for 16-bit: those repeat.
// 16-bit fill, opaque. g_tbFill16[0,1,2,3]
// FUNCTION: PINBALL 0x00449850
extern "C" TB_NAKED void TBFill16()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ax, word ptr [ebp + 0x18]
        mov edi, dword ptr [ebp + 8]
        shl eax, 0x10
        mov edx, dword ptr [ebp + 0x14]
        mov ecx, dword ptr [ebp + 0x10]
        mov ax, word ptr [ebp + 0x18]
L_44986d:
        test edi, 3
        je short L_449880
L_449875:
        mov word ptr [edi], ax
        add edi, 2
        dec ecx
        jne short L_44986d
        jmp short L_44989a
L_449880:
        test ecx, 0xfffffffe
        je short L_449875
        sub ecx, 2
L_44988b:
        mov dword ptr [edi], eax
        add edi, 4
        sub ecx, 2
        jns short L_44988b
        add ecx, 2
        jne short L_449875
L_44989a:
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_44986d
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

// 16-bit fill, only onto dst pixels that are 0. g_tbFill16[4,5,6,7]
// FUNCTION: PINBALL 0x004498ab
extern "C" TB_NAKED void TBFill16Behind()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi, dword ptr [ebp + 8]
        sub eax, eax
        mov edx, dword ptr [ebp + 0x14]
        mov ax, word ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
L_4498c3:
        cmp word ptr [edi], 0
        jne short L_4498cc
        mov word ptr [edi], ax
L_4498cc:
        add edi, 2
        dec ecx
        jne short L_4498c3
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_4498c3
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

// 16-bit fill, checkerboard (every other pixel). g_tbFill16[8,9,10,11]
// FUNCTION: PINBALL 0x004498e3
extern "C" TB_NAKED void TBFill16Checker()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov ax, word ptr [ebp + 0x18]
        mov bh, bl
L_449903:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_44990b:
        xor bl, 1
        jne short L_449913
        mov word ptr [edi], ax
L_449913:
        add edi, 2
        dec ecx
        jne short L_44990b
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_449903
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

// 16-bit fill, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbFill16[12,13,14,15]
// FUNCTION: PINBALL 0x00449927
extern "C" TB_NAKED void TBFill16BehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov ax, word ptr [ebp + 0x18]
        mov bh, bl
L_449947:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_44994f:
        xor bl, 1
        jne short L_44995d
        cmp word ptr [edi], 0
        jne short L_44995d
        mov word ptr [edi], ax
L_44995d:
        add edi, 2
        dec ecx
        jne short L_44994f
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_449947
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

// 16-bit fill, XORed onto dst. g_tbFill16[16,17,18,19]
// FUNCTION: PINBALL 0x00449971
extern "C" TB_NAKED void TBFill16Xor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi, dword ptr [ebp + 8]
        sub eax, eax
        mov edx, dword ptr [ebp + 0x14]
        mov ax, word ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
L_449989:
        xor word ptr [edi], ax
        add edi, 2
        dec ecx
        jne short L_449989
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_449989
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

// 16-bit fill, only onto dst pixels that are 0, XORed onto dst. g_tbFill16[20,21,22,23]
// FUNCTION: PINBALL 0x004499a3
extern "C" TB_NAKED void TBFill16BehindXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi, dword ptr [ebp + 8]
        sub eax, eax
        mov edx, dword ptr [ebp + 0x14]
        mov ax, word ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
L_4499bb:
        cmp word ptr [edi], 0
        jne short L_4499c4
        xor word ptr [edi], ax
L_4499c4:
        add edi, 2
        dec ecx
        jne short L_4499bb
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_4499bb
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

// 16-bit fill, checkerboard (every other pixel), XORed onto dst. g_tbFill16[24,25,26,27]
// FUNCTION: PINBALL 0x004499db
extern "C" TB_NAKED void TBFill16CheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov ax, word ptr [ebp + 0x18]
        mov bh, bl
L_4499fb:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_449a03:
        xor bl, 1
        jne short L_449a0b
        xor word ptr [edi], ax
L_449a0b:
        add edi, 2
        dec ecx
        jne short L_449a03
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_4499fb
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

// 16-bit fill, only onto dst pixels that are 0, checkerboard (every other pixel), XORed onto dst. g_tbFill16[28,29,30,31]
// FUNCTION: PINBALL 0x00449a1f
extern "C" TB_NAKED void TBFill16BehindCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov ax, word ptr [ebp + 0x18]
        mov bh, bl
L_449a3f:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_449a47:
        xor bl, 1
        jne short L_449a55
        cmp word ptr [edi], 0
        jne short L_449a55
        xor word ptr [edi], ax
L_449a55:
        add edi, 2
        dec ecx
        jne short L_449a47
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_449a3f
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

// 8-bit fill, opaque. g_tbFill8[0,1]
// FUNCTION: PINBALL 0x00449a70
extern "C" TB_NAKED void TBFill8()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov ah, al
        bswap eax
        mov al, byte ptr [ebp + 0x18]
        mov ah, al
        mov ecx, dword ptr [ebp + 0x10]
L_449a8e:
        test edi, 3
        je short L_449a9e
L_449a96:
        mov byte ptr [edi], al
        inc edi
        dec ecx
        jne short L_449a8e
        jmp short L_449ab8
L_449a9e:
        test ecx, 0xfffffffc
        je short L_449a96
        sub ecx, 4
L_449aa9:
        mov dword ptr [edi], eax
        add edi, 4
        sub ecx, 4
        jns short L_449aa9
        add ecx, 4
        jne short L_449a96
L_449ab8:
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_449a8e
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

// 8-bit fill, colour remapped through 0x474200. g_tbFill8[2,3]
// FUNCTION: PINBALL 0x00449ac9
extern "C" TB_NAKED void TBFill8Remap()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi, dword ptr [ebp + 8]
        sub eax, eax
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        mov al, byte ptr [eax + g_tbRemapTable]
L_449ae6:
        mov byte ptr [edi], al
        inc edi
        dec ecx
        jne short L_449ae6
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_449ae6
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

// 8-bit fill, only onto dst pixels that are 0. g_tbFill8[4,5]
// FUNCTION: PINBALL 0x00449afd
extern "C" TB_NAKED void TBFill8Behind()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi, dword ptr [ebp + 8]
        sub eax, eax
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
L_449b14:
        cmp byte ptr [edi], 0
        jne short L_449b1b
        mov byte ptr [edi], al
L_449b1b:
        inc edi
        dec ecx
        jne short L_449b14
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_449b14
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

// 8-bit fill, colour remapped through 0x474200, only onto dst pixels that are 0. g_tbFill8[6,7]
// FUNCTION: PINBALL 0x00449b30
extern "C" TB_NAKED void TBFill8RemapBehind()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi, dword ptr [ebp + 8]
        sub eax, eax
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        mov al, byte ptr [eax + g_tbRemapTable]
L_449b4d:
        cmp byte ptr [edi], 0
        jne short L_449b54
        mov byte ptr [edi], al
L_449b54:
        inc edi
        dec ecx
        jne short L_449b4d
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_449b4d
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

// 8-bit fill, checkerboard (every other pixel). g_tbFill8[8,9]
// FUNCTION: PINBALL 0x00449b69
extern "C" TB_NAKED void TBFill8Checker()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov bh, bl
L_449b88:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_449b90:
        xor bl, 1
        jne short L_449b97
        mov byte ptr [edi], al
L_449b97:
        inc edi
        dec ecx
        jne short L_449b90
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_449b88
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

// 8-bit fill, colour remapped through 0x474200, checkerboard (every other pixel). g_tbFill8[10,11]
// FUNCTION: PINBALL 0x00449ba9
extern "C" TB_NAKED void TBFill8RemapChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov al, byte ptr [eax + g_tbRemapTable]
        mov bh, bl
L_449bce:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_449bd6:
        xor bl, 1
        jne short L_449bdd
        mov byte ptr [edi], al
L_449bdd:
        inc edi
        dec ecx
        jne short L_449bd6
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_449bce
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

// 8-bit fill, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbFill8[12,13]
// FUNCTION: PINBALL 0x00449bef
extern "C" TB_NAKED void TBFill8BehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov bh, bl
L_449c0e:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_449c16:
        xor bl, 1
        jne short L_449c22
        cmp byte ptr [edi], 0
        jne short L_449c22
        mov byte ptr [edi], al
L_449c22:
        inc edi
        dec ecx
        jne short L_449c16
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_449c0e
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

// 8-bit fill, colour remapped through 0x474200, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbFill8[14,15]
// FUNCTION: PINBALL 0x00449c34
extern "C" TB_NAKED void TBFill8RemapBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov al, byte ptr [eax + g_tbRemapTable]
        mov bh, bl
L_449c59:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_449c61:
        xor bl, 1
        jne short L_449c6d
        cmp byte ptr [edi], 0
        jne short L_449c6d
        mov byte ptr [edi], al
L_449c6d:
        inc edi
        dec ecx
        jne short L_449c61
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_449c59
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

// 8-bit fill, XORed onto dst. g_tbFill8[16,17]
// FUNCTION: PINBALL 0x00449c7f
extern "C" TB_NAKED void TBFill8Xor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi, dword ptr [ebp + 8]
        sub eax, eax
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
L_449c96:
        xor byte ptr [edi], al
        inc edi
        dec ecx
        jne short L_449c96
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_449c96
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

// 8-bit fill, colour remapped through 0x474200, XORed onto dst. g_tbFill8[18,19]
// FUNCTION: PINBALL 0x00449cad
extern "C" TB_NAKED void TBFill8RemapXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi, dword ptr [ebp + 8]
        sub eax, eax
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        mov al, byte ptr [eax + g_tbRemapTable]
L_449cca:
        xor byte ptr [edi], al
        inc edi
        dec ecx
        jne short L_449cca
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_449cca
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

// 8-bit fill, only onto dst pixels that are 0, XORed onto dst. g_tbFill8[20,21]
// FUNCTION: PINBALL 0x00449ce1
extern "C" TB_NAKED void TBFill8BehindXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi, dword ptr [ebp + 8]
        sub eax, eax
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
L_449cf8:
        cmp byte ptr [edi], 0
        jne short L_449cff
        xor byte ptr [edi], al
L_449cff:
        inc edi
        dec ecx
        jne short L_449cf8
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_449cf8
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

// 8-bit fill, colour remapped through 0x474200, only onto dst pixels that are 0, XORed onto dst. g_tbFill8[22,23]
// FUNCTION: PINBALL 0x00449d14
extern "C" TB_NAKED void TBFill8RemapBehindXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov edi, dword ptr [ebp + 8]
        sub eax, eax
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        mov al, byte ptr [eax + g_tbRemapTable]
L_449d31:
        cmp byte ptr [edi], 0
        jne short L_449d38
        xor byte ptr [edi], al
L_449d38:
        inc edi
        dec ecx
        jne short L_449d31
        add edi, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_449d31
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

// 8-bit fill, checkerboard (every other pixel), XORed onto dst. g_tbFill8[24,25]
// FUNCTION: PINBALL 0x00449d4d
extern "C" TB_NAKED void TBFill8CheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov bh, bl
L_449d6c:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_449d74:
        xor bl, 1
        jne short L_449d7b
        xor byte ptr [edi], al
L_449d7b:
        inc edi
        dec ecx
        jne short L_449d74
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_449d6c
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

// 8-bit fill, colour remapped through 0x474200, checkerboard (every other pixel), XORed onto dst. g_tbFill8[26,27]
// FUNCTION: PINBALL 0x00449d8d
extern "C" TB_NAKED void TBFill8RemapCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov al, byte ptr [eax + g_tbRemapTable]
        mov bh, bl
L_449db2:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_449dba:
        xor bl, 1
        jne short L_449dc1
        xor byte ptr [edi], al
L_449dc1:
        inc edi
        dec ecx
        jne short L_449dba
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_449db2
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

// 8-bit fill, only onto dst pixels that are 0, checkerboard (every other pixel), XORed onto dst. g_tbFill8[28,29]
// FUNCTION: PINBALL 0x00449dd3
extern "C" TB_NAKED void TBFill8BehindCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov bh, bl
L_449df2:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_449dfa:
        xor bl, 1
        jne short L_449e06
        cmp byte ptr [edi], 0
        jne short L_449e06
        xor byte ptr [edi], al
L_449e06:
        inc edi
        dec ecx
        jne short L_449dfa
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_449df2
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

// 8-bit fill, colour remapped through 0x474200, only onto dst pixels that are 0, checkerboard (every other pixel), XORed onto dst. g_tbFill8[30,31]
// FUNCTION: PINBALL 0x00449e18
extern "C" TB_NAKED void TBFill8RemapBehindCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        and ebx, 1
        sub eax, eax
        xor ebx, 1
        mov edx, dword ptr [ebp + 0x14]
        mov al, byte ptr [ebp + 0x18]
        mov al, byte ptr [eax + g_tbRemapTable]
        mov bh, bl
L_449e3d:
        xor bh, 1
        mov bl, bh
        mov ecx, dword ptr [ebp + 0x10]
L_449e45:
        xor bl, 1
        jne short L_449e51
        cmp byte ptr [edi], 0
        jne short L_449e51
        xor byte ptr [edi], al
L_449e51:
        inc edi
        dec ecx
        jne short L_449e45
        add edi, dword ptr [ebp + 0xc]
        dec edx
        jne short L_449e3d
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

// ---- Span rasterizers (TBBuffer::DrawLine / DrawEllipse) ----
// Span list: 0x40-byte entries, +0 flags (0x20: move down a row first, 4: hidden), +0xc x,
// +0x38 length - 1, +0x3c next.
// TBFillSpans8(pixels, pitch, spans, y, colour): draw the spans into an 8-bit buffer.
// Bug: ecx is masked with ~3 after the byte loop has counted it down to 0, so the dword loop
// never runs and only (length & 3) pixels of each span get drawn.
// FUNCTION: PINBALL 0x00449e70
extern "C" TB_NAKED void TBFillSpans8()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [ebp + 0x14]
        mov eax, dword ptr [ebp + 0xc]
        mov ebx, eax
        mul ecx
        mov edx, dword ptr [ebp + 8]
        add edx, eax
        mov eax, dword ptr [ebp + 0x18]
        mov ah, al
        mov ecx, eax
        bswap eax
        or eax, ecx
L_449e93:
        test dword ptr [esi], 0x20
        je short L_449e9d
        add edx, ebx
L_449e9d:
        test dword ptr [esi], 4
        jne short L_449ecb
        mov ecx, dword ptr [esi + 0xc]
        lea edi, [ecx + edx]
        mov ecx, dword ptr [esi + 0x38]
        inc ecx
        push ecx
        and ecx, 3
        je short L_449ebb
L_449eb5:
        mov byte ptr [edi], al
        inc edi
        dec ecx
        jne short L_449eb5
L_449ebb:
        pop ecx
        and ecx, 0xfffffffc
        je short L_449ecb
L_449ec1:
        mov dword ptr [edi], eax
        add edi, 4
        sub ecx, 4
        jne short L_449ec1
L_449ecb:
        mov esi, dword ptr [esi + 0x3c]
        test esi, esi
        jne short L_449e93
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// TBFillSpans16(pixels, pitch, spans, y, colour): the same for a 16-bit buffer (pixels and pitch
// are halved so [edi*2] addresses whole pixels).
// FUNCTION: PINBALL 0x00449ed7
extern "C" TB_NAKED void TBFillSpans16()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [ebp + 0x14]
        mov eax, dword ptr [ebp + 0xc]
        shr eax, 1
        mov ebx, eax
        mul ecx
        mov edx, dword ptr [ebp + 8]
        shr edx, 1
        add edx, eax
        mov eax, dword ptr [ebp + 0x18]
        shl eax, 0x10
        mov ax, word ptr [ebp + 0x18]
L_449efd:
        test dword ptr [esi], 0x20
        je short L_449f07
        add edx, ebx
L_449f07:
        test dword ptr [esi], 4
        jne short L_449f25
        mov ecx, dword ptr [esi + 0xc]
        lea edi, [ecx + edx]
        mov ecx, dword ptr [esi + 0x38]
        inc ecx
L_449f19:
        mov word ptr [edi*2], ax
        inc edi
        dec ecx
        jne short L_449f19
L_449f25:
        mov esi, dword ptr [esi + 0x3c]
        test esi, esi
        jne short L_449efd
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// TBLineSpans(spans, a, b): build one span per row for the line a-b (endpoints swapped so it
// runs top-down), run-sliced: whole run length per row = dx / rows, the remainder spread with
// an error term (run tables at 0x47466c..0x474678).
// FUNCTION: PINBALL 0x00449f34
extern "C" TB_NAKED void TBLineSpans()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x24
        push eax
        push ebx
        push ecx
        push esi
        push edi
        mov esi, dword ptr [ebp + 0xc]
        mov eax, dword ptr [esi]
        mov dword ptr [ebp - 4], eax
        mov eax, dword ptr [esi + 4]
        mov dword ptr [ebp - 8], eax
        mov esi, dword ptr [ebp + 0x10]
        mov eax, dword ptr [esi]
        mov dword ptr [ebp - 0xc], eax
        mov eax, dword ptr [esi + 4]
        mov dword ptr [ebp - 0x10], eax
        mov edi, dword ptr [ebp + 8]
        mov ecx, dword ptr [ebp - 0x10]
        mov ebx, dword ptr [ebp - 0xc]
        cmp dword ptr [ebp - 8], ecx
        jle short L_449f75
        xchg dword ptr [ebp - 4], ebx
        mov dword ptr [ebp - 0xc], ebx
        xchg dword ptr [ebp - 8], ecx
        mov dword ptr [ebp - 0x10], ecx
L_449f75:
        sub ecx, dword ptr [ebp - 8]
        mov eax, 0x40
        mul ecx
        mov dword ptr [ebp - 0x1c], eax
        inc ecx
        mov dword ptr [ebp - 0x24], 1
        sub ebx, dword ptr [ebp - 4]
        jns short L_449f92
        neg dword ptr [ebp - 0x24]
L_449f92:
        add ebx, dword ptr [ebp - 0x24]
        mov eax, ebx
        cdq 
        idiv ecx
        mov dword ptr [ebp - 0x20], eax
        cmp eax, 0
        je short L_449fd5
        mov dword ptr [g_tbLineStep], eax
        mov dword ptr [g_tbLineStepCarry], eax
        cmp dword ptr [ebp - 0x24], 0
        jge short L_449fb4
        neg eax
L_449fb4:
        dec eax
        mov dword ptr [g_tbLineRun], eax
        mov dword ptr [g_tbLineRunCarry], eax
        cmp edx, 0
        je short L_449fec
        mov eax, dword ptr [ebp - 0x24]
        add dword ptr [g_tbLineStepCarry], eax
        inc dword ptr [g_tbLineRunCarry]
        jmp short L_449fec
L_449fd5:
        mov dword ptr [g_tbLineRun], eax
        mov dword ptr [g_tbLineRunCarry], eax
        mov dword ptr [g_tbLineStep], eax
        mov eax, dword ptr [ebp - 0x24]
        mov dword ptr [g_tbLineStepCarry], eax
L_449fec:
        mov eax, 0
        cmp edx, 0
        jge short L_449ff8
        neg edx
L_449ff8:
        div ecx
        bt eax, 0x1f
        sbb ebx, ebx
        mov esi, dword ptr [ebx*4 + g_tbLineRun]
        inc eax
        mov dword ptr [ebp - 0x14], eax
        cmp dword ptr [ebp - 0x20], 0
        je short L_44a021
        mov edx, ecx
        shr edx, 1
        mov eax, 0
        div ecx
        add eax, dword ptr [ebp - 0x14]
        jmp short L_44a04c
L_44a021:
        mov edx, dword ptr [ebp - 0xc]
        sub edx, dword ptr [ebp - 4]
        jns short L_44a02b
        neg edx
L_44a02b:
        inc edx
        mov ebx, 0
        mov eax, edx
        shr eax, 1
        add eax, edx
        cmp ecx, eax
        jg short L_44a040
        mov ebx, 0xffffffff
L_44a040:
        shr edx, 1
        mov eax, 0
        div ecx
        add eax, dword ptr [ebp - 0x14]
L_44a04c:
        mov edx, dword ptr [ebp - 4]
        cmp dword ptr [ebp - 0x24], 0
        jg short L_44a09a
        add edx, dword ptr [ebx*4 + g_tbLineStep]
        inc edx
        cmp dword ptr [ebp - 0x20], 0
        jne short L_44a06e
        dec edx
        sub eax, dword ptr [ebp - 0x14]
        sub edx, dword ptr [ebx*4 + g_tbLineStep]
L_44a06e:
        mov dword ptr [edi + 0xc], edx
        mov dword ptr [edi + 0x38], esi
        mov dword ptr [edi], 0x20
        lea esi, [edi + 0x40]
        mov dword ptr [edi + 0x3c], esi
        mov edi, esi
        add eax, dword ptr [ebp - 0x14]
        sbb ebx, ebx
        add edx, dword ptr [ebx*4 + g_tbLineStep]
        mov esi, dword ptr [ebx*4 + g_tbLineRun]
        dec ecx
        jne short L_44a06e
        jmp short L_44a0c4
L_44a09a:
        mov dword ptr [edi + 0xc], edx
        mov dword ptr [edi + 0x38], esi
        mov dword ptr [edi], 0x20
        lea esi, [edi + 0x40]
        mov dword ptr [edi + 0x3c], esi
        mov edi, esi
        add edx, dword ptr [ebx*4 + g_tbLineStep]
        add eax, dword ptr [ebp - 0x14]
        sbb ebx, ebx
        mov esi, dword ptr [ebx*4 + g_tbLineRun]
        dec ecx
        jne short L_44a09a
L_44a0c4:
        sub edi, 0x40
        mov dword ptr [edi + 0x3c], 0
        mov esi, dword ptr [ebp + 8]
        mov dword ptr [esi], 0
        pop edi
        pop esi
        pop ecx
        pop ebx
        pop eax
        leave 
        ret 
    }
}

// TBFilledEllipseSpans(spans, box): spans for a filled ellipse in box (left, top, right, bottom,
// inclusive), one per row.
// FUNCTION: PINBALL 0x0044a0e0
extern "C" TB_NAKED void TBFilledEllipseSpans()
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
        jle short L_44a207
L_44a1af:
        cmp dword ptr [ebp - 0x28], 0
        jl short L_44a1ee
        mov eax, dword ptr [ebp - 0xc]
        mov dword ptr [edi + 0xc], eax
        mov dword ptr [esi + 0xc], eax
        mov dword ptr [edi + 0x38], ecx
        mov dword ptr [esi + 0x38], ecx
        mov dword ptr [edi], 0x20
        mov dword ptr [esi], 0x20
        mov eax, edi
        add edi, 0x40
        mov dword ptr [eax + 0x3c], edi
        mov eax, esi
        sub esi, 0x40
        mov dword ptr [esi + 0x3c], eax
        dec dword ptr [ebp - 4]
        sub edx, dword ptr [ebp - 0x3c]
        mov eax, edx
        shl eax, 2
        sub dword ptr [ebp - 0x28], eax
L_44a1ee:
        dec dword ptr [ebp - 0xc]
        add ecx, 2
        inc dword ptr [ebp - 8]
        mov eax, dword ptr [ebp - 0x38]
        lea eax, [eax + ebx*4]
        add dword ptr [ebp - 0x28], eax
        add ebx, dword ptr [ebp - 0x2c]
        cmp edx, ebx
        jg short L_44a1af
L_44a207:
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
L_44a246:
        mov eax, dword ptr [ebp - 0xc]
        mov dword ptr [edi + 0xc], eax
        mov dword ptr [esi + 0xc], eax
        mov dword ptr [edi + 0x38], ecx
        mov dword ptr [esi + 0x38], ecx
        mov dword ptr [edi], 0x20
        mov dword ptr [esi], 0x20
        lea eax, [edi + 0x40]
        mov dword ptr [edi + 0x3c], eax
        add edi, 0x40
        lea eax, [esi + 0x40]
        mov dword ptr [esi + 0x3c], eax
        sub esi, 0x40
        cmp edx, 0
        jg short L_44a28c
        inc dword ptr [ebp - 8]
        add ecx, 2
        dec dword ptr [ebp - 0xc]
        mov eax, dword ptr [ebp - 0x20]
        add eax, dword ptr [ebp - 0x34]
        mov dword ptr [ebp - 0x20], eax
        add edx, eax
L_44a28c:
        add edx, dword ptr [ebp - 0x48]
        sub edx, ebx
        sub ebx, dword ptr [ebp - 0x44]
        dec dword ptr [ebp - 4]
        jns short L_44a246
        mov edi, dword ptr [ebp + 8]
        mov dword ptr [edi], 0
        mov edi, dword ptr [ebp - 0x18]
        mov dword ptr [edi + 0x3c], 0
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

// TBEllipseSpans(spans, box): the same for the ellipse outline.
// FUNCTION: PINBALL 0x0044a2b4
extern "C" TB_NAKED void TBEllipseSpans()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x4c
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
        mov dword ptr [ebp - 0x30], eax
        shl eax, 0x10
        div ecx
        mov dword ptr [ebp - 0x40], eax
        shl eax, 1
        mov dword ptr [ebp - 0x44], eax
        shl eax, 1
        mov dword ptr [ebp - 0x48], eax
        add eax, dword ptr [ebp - 0x44]
        mov dword ptr [ebp - 0x4c], eax
        mov eax, dword ptr [ebp - 0x30]
        shl eax, 1
        mov dword ptr [ebp - 0x34], eax
        shl eax, 1
        mov dword ptr [ebp - 0x38], eax
        add eax, dword ptr [ebp - 0x34]
        mov dword ptr [ebp - 0x3c], eax
        mov eax, 1
        sub eax, dword ptr [ebp - 0x40]
        mul dword ptr [ebp - 0x34]
        add eax, dword ptr [ebp - 0x40]
        mov ecx, eax
        mov eax, dword ptr [ebp - 4]
        dec eax
        mul dword ptr [ebp - 4]
        mul dword ptr [ebp - 0x44]
        add eax, ecx
        mov dword ptr [ebp - 0x2c], eax
        mov eax, dword ptr [ebp - 4]
        mul dword ptr [ebp - 0x40]
        mov dword ptr [ebp - 0x24], eax
        mov eax, dword ptr [ebp - 0x10]
        dec eax
        mul dword ptr [ebp - 0x1c]
        mov esi, eax
        add eax, dword ptr [ebp - 0x1c]
        mov dword ptr [ebp - 0x20], eax
        mov edx, eax
        mov edi, dword ptr [ebp + 8]
        add esi, edi
        mov dword ptr [ebp - 0x18], esi
        add dword ptr [ebp - 0x18], edx
        mov ebx, 0
        mov ecx, 0xffffffff
        add ecx, dword ptr [ebp - 0x14]
        mov eax, dword ptr [ebp - 0xc]
        mov dword ptr [edx + edi + 0xc], eax
        mov dword ptr [edx + esi + 0xc], eax
        mov dword ptr [esi], 0x20
        mov dword ptr [edi], 0
        mov dword ptr [edx + edi], 0
        mov dword ptr [edx + esi], 0
        cmp dword ptr [ebp - 0x24], ebx
        jle L_44a453
L_44a3b9:
        cmp dword ptr [ebp - 0x2c], 0
        jl short L_44a43a
        mov eax, dword ptr [ebp - 0xc]
        sub eax, dword ptr [ebp - 8]
        mov dword ptr [edi + 0xc], eax
        mov dword ptr [esi + 0xc], eax
        mov dword ptr [edi + 0x38], ecx
        mov dword ptr [esi + 0x38], ecx
        mov dword ptr [edx + edi + 0x38], ecx
        mov dword ptr [edx + esi + 0x38], ecx
        lea eax, [edx + edi]
        mov dword ptr [edi + 0x3c], eax
        lea eax, [edi + 0x40]
        mov dword ptr [edx + edi + 0x3c], eax
        mov edi, eax
        lea eax, [edx + esi]
        mov dword ptr [esi + 0x3c], eax
        lea eax, [esi + 0x40]
        mov dword ptr [edx + esi + 0x3c], eax
        sub esi, 0x40
        mov eax, dword ptr [ebp - 0xc]
        add eax, dword ptr [ebp - 8]
        add eax, dword ptr [ebp - 0x14]
        mov dword ptr [edx + edi + 0xc], eax
        mov dword ptr [edx + esi + 0xc], eax
        mov dword ptr [edx + edi], 0
        mov dword ptr [edx + esi], 0
        mov dword ptr [edi], 0x20
        mov dword ptr [esi], 0x20
        dec dword ptr [ebp - 4]
        mov eax, dword ptr [ebp - 0x24]
        sub eax, dword ptr [ebp - 0x40]
        mov dword ptr [ebp - 0x24], eax
        shl eax, 2
        sub dword ptr [ebp - 0x2c], eax
        mov ecx, 0xffffffff
L_44a43a:
        inc ecx
        inc dword ptr [ebp - 8]
        mov eax, dword ptr [ebp - 0x3c]
        lea eax, [eax + ebx*4]
        add dword ptr [ebp - 0x2c], eax
        add ebx, dword ptr [ebp - 0x30]
        cmp dword ptr [ebp - 0x24], ebx
        jg L_44a3b9
L_44a453:
        mov eax, dword ptr [ebp - 8]
        inc eax
        mul dword ptr [ebp - 8]
        mul dword ptr [ebp - 0x34]
        mov dword ptr [ebp - 0x2c], eax
        mov eax, dword ptr [ebp - 4]
        sub eax, 2
        mul dword ptr [ebp - 4]
        inc eax
        mul dword ptr [ebp - 0x44]
        add dword ptr [ebp - 0x2c], eax
        mov eax, 1
        sub eax, dword ptr [ebp - 0x44]
        mul dword ptr [ebp - 0x30]
        add dword ptr [ebp - 0x2c], eax
        mov eax, dword ptr [ebp - 4]
        mul dword ptr [ebp - 0x48]
        mov ebx, eax
        mov eax, dword ptr [ebp - 8]
        mul dword ptr [ebp - 0x38]
        mov dword ptr [ebp - 0x24], eax
        mov edx, dword ptr [ebp - 0x20]
        mov eax, dword ptr [ebp - 0x14]
        add dword ptr [ebp - 4], eax
L_44a498:
        mov eax, dword ptr [ebp - 0xc]
        sub eax, dword ptr [ebp - 8]
        mov dword ptr [edi + 0xc], eax
        mov dword ptr [esi + 0xc], eax
        mov dword ptr [edi + 0x38], ecx
        mov dword ptr [esi + 0x38], ecx
        mov dword ptr [edx + edi + 0x38], ecx
        mov dword ptr [edx + esi + 0x38], ecx
        mov ecx, 0
        lea eax, [edx + edi]
        mov dword ptr [edi + 0x3c], eax
        lea eax, [edi + 0x40]
        mov dword ptr [edx + edi + 0x3c], eax
        mov edi, eax
        lea eax, [edx + esi]
        mov dword ptr [esi + 0x3c], eax
        lea eax, [esi + 0x40]
        mov dword ptr [edx + esi + 0x3c], eax
        sub esi, 0x40
        dec dword ptr [ebp - 4]
        jle short L_44a52f
        cmp dword ptr [ebp - 0x2c], 0
        jg short L_44a4f0
        inc dword ptr [ebp - 8]
        mov eax, dword ptr [ebp - 0x24]
        add eax, dword ptr [ebp - 0x38]
        mov dword ptr [ebp - 0x24], eax
        add dword ptr [ebp - 0x2c], eax
L_44a4f0:
        mov eax, dword ptr [ebp - 0xc]
        add eax, dword ptr [ebp - 8]
        dec eax
        add eax, dword ptr [ebp - 0x14]
        mov dword ptr [edx + edi + 0xc], eax
        mov dword ptr [edx + esi + 0xc], eax
        mov dword ptr [edx + edi], 0
        mov dword ptr [edx + esi], 0
        mov dword ptr [edi], 0x20
        mov dword ptr [esi], 0x20
        mov eax, dword ptr [ebp - 0x2c]
        add eax, dword ptr [ebp - 0x4c]
        sub eax, ebx
        mov dword ptr [ebp - 0x2c], eax
        sub ebx, dword ptr [ebp - 0x48]
        jmp L_44a498
L_44a52f:
        mov esi, dword ptr [ebp - 0x18]
        mov dword ptr [esi + 0x3c], 0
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
