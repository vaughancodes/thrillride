// Hand-written MASM blitters (no C prologue patterns, no 16-byte alignment): reproduced as
// naked functions with MSVC inline asm. Parameters are stack-based (cdecl, ebp frames).
//
// TBBuffer::DrawBitmap / DrawScaled (src/pinball/tbbuffer_draw.cpp) pick one of these from a
// 32-entry table indexed by the buffer's draw-mode bits:
//   1 = flags&1     colour 0 transparent       2 = flags&0x100  index through table 0x474200
//   4 = flags&0x80  only into empty dst (0)    8 = flags&4      checkerboard: every other pixel,
//  0x10 = flags&0x200 XOR onto dst                              phase from (x+y)&1 (the parity arg)
// Several slots share one routine where a bit makes no difference.
//
// Unscaled: fn(dst, src, w, h, srcSkip, dstSkip, extra, parity); w/h in pixels, skips in bytes
//   (row end -> next row start). extra = mirror flag (bit 0, src walks backwards) for 16->16, or the
//   remap table (256 x 16-bit colours) for 8->16.
// Scaled: fn(src, srcPitch, sw, sh, fullSrcW, fullSrcH, dst, dstSkip, w, h, fullW, fullH, clipX,
//   clipY, extra, parity). The x step is fullSrcW/fullW kept as integer + 32-bit fraction
//   (add frac / adc esi); the y step picks one of two row increments from a 2-entry table
//   (0x473ec0 for 16-bit, 0x473fe0 for 8-bit sources) with the carry of the y fraction.
//
// 16-bit routines halve esi/edi and address [reg*2] so they can step by pixel index. 8->16
// routines load ebx = remap>>1 and drop the source index into bl, so [ebx*2] is remap[index]:
// the remap table has to be 512-byte aligned.
#define TB_NAKED __declspec(naked)

extern "C" char D_00442668[];
extern "C" char D_00442688[];
extern "C" char D_00442690[];
extern "C" char D_004426a1[];
extern "C" char D_004426ac[];
extern "C" char D_004426cc[];
extern "C" char D_004426da[];
extern "C" char D_004426e2[];
extern "C" char D_004426f3[];
extern "C" char D_00442701[];
extern "C" char D_00442724[];
extern "C" char D_00442730[];
extern "C" char D_00442771[];
extern "C" char D_00442774[];
extern "C" char D_0044278a[];
extern "C" char D_004427d8[];
extern "C" char D_004427db[];
extern "C" char D_00442839[];
extern "C" char D_0044283c[];
extern "C" char D_00442852[];
extern "C" char D_004428a0[];
extern "C" char D_004428a3[];
extern "C" char D_004428c4[];
extern "C" char D_00442912[];
extern "C" char D_00442915[];
extern "C" char D_00442936[];
extern "C" char D_0044298d[];
extern "C" char D_0044299a[];
extern "C" char D_004429b0[];
extern "C" char D_00442a09[];
extern "C" char D_00442a16[];
extern "C" char D_00442a32[];
extern "C" char D_00442a8b[];
extern "C" char D_00442a98[];
extern "C" char D_00442aae[];
extern "C" char D_00442b07[];
extern "C" char D_00442b14[];
extern "C" char D_00442b30[];
extern "C" char D_00442b89[];
extern "C" char D_00442b96[];
extern "C" char D_00442bbd[];
extern "C" char D_00442c16[];
extern "C" char D_00442c23[];
extern "C" char D_00442c4a[];
extern "C" char D_00442c9a[];
extern "C" char D_00442c9d[];
extern "C" char D_00442cb3[];
extern "C" char D_00442d01[];
extern "C" char D_00442d04[];
extern "C" char D_00442d1a[];
extern "C" char D_00442d71[];
extern "C" char D_00442d7e[];
extern "C" char D_00442d9a[];
extern "C" char D_00442df3[];
extern "C" char D_00442e00[];
extern "C" char D_00442e1c[];
extern "C" char D_00442ebd[];
extern "C" char D_00442ec4[];
extern "C" char D_00442f8a[];
extern "C" char D_00442f91[];
extern "C" char D_00442fa7[];
extern "C" char D_0044305d[];
extern "C" char D_00443064[];
extern "C" char D_00443085[];
extern "C" char g_tbRowStepCarry16[]; // 0x00473ec0 y row step + one source row (16-bit sources, picked on y-fraction carry)
extern "C" char g_tbRowStep16[];     // 0x00473ec4 y row step (16-bit sources)

// 16->16: plain copy. g_tbBlit16[0]
// Fast path: rep movsd when src and dst share dword alignment; mirrored rows pack pixel pairs.
// FUNCTION: PINBALL 0x00442610
extern "C" TB_NAKED void TBBlit16()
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
        mov ecx, dword ptr [ebp + 0x10]
        mov edx, dword ptr [ebp + 0x14]
        test dword ptr [ebp + 0x20], 1
        jne L_4426da
        mov eax, esi
        mov ebx, edi
        and eax, 3
        and ebx, 3
        cmp eax, ebx
        jne short L_442688
        pushf 
        cld 
        shl ecx, 1
        xor eax, eax
        mov ebx, ecx
        cmp ebx, 8
        jl short L_442668
        mov eax, edi
        and eax, 3
        mov ebx, 4
        sub ebx, eax
        and ebx, 3
        sub ecx, ebx
        mov eax, ecx
        and ecx, 3
        mov bh, cl
        shr eax, 2
L_442668:
        xor ecx, ecx
        mov cl, bl
        rep movsb 
        mov ecx, eax
        rep movsd 
        xor ecx, ecx
        mov cl, bh
        rep movsb 
        add esi, dword ptr [ebp + 0x18]
        add edi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_442668
        popf 
        jmp L_442730
L_442688:
        test edi, 1
        je short L_4426a1
L_442690:
        mov ax, word ptr [esi]
        add esi, 2
        mov word ptr [edi], ax
        add edi, 2
        dec ecx
        jne short L_442688
        jmp short L_4426cc
L_4426a1:
        test ecx, 0xfffffffe
        je short L_442690
        sub ecx, 2
L_4426ac:
        xor eax, eax
        mov bx, word ptr [esi + 2]
        mov ax, word ptr [esi]
        shl ebx, 0x10
        or eax, ebx
        add esi, 4
        mov dword ptr [edi], eax
        add edi, 4
        sub ecx, 2
        jns short L_4426ac
        add ecx, 2
        jne short L_442690
L_4426cc:
        add esi, dword ptr [ebp + 0x18]
        add edi, dword ptr [ebp + 0x1c]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_442688
        jmp short L_442730
L_4426da:
        test edi, 1
        je short L_4426f3
L_4426e2:
        mov ax, word ptr [esi]
        sub esi, 2
        mov word ptr [edi], ax
        add edi, 2
        dec ecx
        jne short L_4426da
        jmp short L_442724
L_4426f3:
        test ecx, 0xfffffffe
        je short L_4426e2
        sub ecx, 2
        sub esi, 2
L_442701:
        xor eax, eax
        mov bx, word ptr [esi]
        mov ax, word ptr [esi + 2]
        shl ebx, 0x10
        or eax, ebx
        sub esi, 4
        mov dword ptr [edi], eax
        add edi, 4
        sub ecx, 2
        jns short L_442701
        add esi, 2
        add ecx, 2
        jne short L_4426e2
L_442724:
        add esi, dword ptr [ebp + 0x18]
        add edi, dword ptr [ebp + 0x1c]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_4426da
L_442730:
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent. g_tbBlit16[1]
// FUNCTION: PINBALL 0x00442737
extern "C" TB_NAKED void TBBlit16Keyed()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_442771
        mov eax, 0xffffffff
L_442771:
        mov ecx, dword ptr [ebp + 0x10]
L_442774:
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_44278a
        mov word ptr [edi*2], bx
L_44278a:
        add esi, eax
        inc edi
        dec ecx
        jne short L_442774
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442771
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 16->16: plain copy. g_tbBlit16[2] (same as [3] minus the key test;
// 16-bit sources ignore the 0x100 table bit)
// FUNCTION: PINBALL 0x0044279e
extern "C" TB_NAKED void TBBlit16Remap()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_4427d8
        mov eax, 0xffffffff
L_4427d8:
        mov ecx, dword ptr [ebp + 0x10]
L_4427db:
        mov bx, word ptr [esi*2]
        mov word ptr [edi*2], bx
        add esi, eax
        inc edi
        dec ecx
        jne short L_4427db
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_4427d8
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent. g_tbBlit16[3]
// FUNCTION: PINBALL 0x004427ff
extern "C" TB_NAKED void TBBlit16RemapKeyed()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_442839
        mov eax, 0xffffffff
L_442839:
        mov ecx, dword ptr [ebp + 0x10]
L_44283c:
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_442852
        mov word ptr [edi*2], bx
L_442852:
        add esi, eax
        inc edi
        dec ecx
        jne short L_44283c
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442839
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent; only into dst pixels == 0. g_tbBlit16[4,5,20,21]
// FUNCTION: PINBALL 0x00442866
extern "C" TB_NAKED void TBBlit16KeyedBehind()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_4428a0
        mov eax, 0xffffffff
L_4428a0:
        mov ecx, dword ptr [ebp + 0x10]
L_4428a3:
        cmp word ptr [edi*2], 0
        jne short L_4428c4
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_4428c4
        mov word ptr [edi*2], bx
L_4428c4:
        add esi, eax
        inc edi
        dec ecx
        jne short L_4428a3
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_4428a0
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent; only into dst pixels == 0. g_tbBlit16[6,7,22,23]
// FUNCTION: PINBALL 0x004428d8
extern "C" TB_NAKED void TBBlit16RemapKeyedBehind()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_442912
        mov eax, 0xffffffff
L_442912:
        mov ecx, dword ptr [ebp + 0x10]
L_442915:
        cmp word ptr [edi*2], 0
        jne short L_442936
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_442936
        mov word ptr [edi*2], bx
L_442936:
        add esi, eax
        inc edi
        dec ecx
        jne short L_442915
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442912
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 16->16: checkerboard (every other pixel). g_tbBlit16[8]
// FUNCTION: PINBALL 0x0044294a
extern "C" TB_NAKED void TBBlit16Checker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        and dword ptr [ebp + 0x24], 1
        mov edx, dword ptr [ebp + 0x14]
        xor dword ptr [ebp + 0x24], 1
        mov eax, 1
        test dword ptr [ebp + 0x20], 1
        je short L_44298d
        mov eax, 0xffffffff
L_44298d:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov dword ptr [ebp - 4], ebx
        mov ecx, dword ptr [ebp + 0x10]
L_44299a:
        xor dword ptr [ebp - 4], 1
        jne short L_4429b0
        mov bx, word ptr [esi*2]
        mov word ptr [edi*2], bx
L_4429b0:
        add esi, eax
        inc edi
        dec ecx
        jne short L_44299a
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_44298d
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent; checkerboard (every other pixel). g_tbBlit16[9]
// FUNCTION: PINBALL 0x004429c6
extern "C" TB_NAKED void TBBlit16KeyedChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        and dword ptr [ebp + 0x24], 1
        mov edx, dword ptr [ebp + 0x14]
        xor dword ptr [ebp + 0x24], 1
        mov eax, 1
        test dword ptr [ebp + 0x20], 1
        je short L_442a09
        mov eax, 0xffffffff
L_442a09:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov dword ptr [ebp - 4], ebx
        mov ecx, dword ptr [ebp + 0x10]
L_442a16:
        xor dword ptr [ebp - 4], 1
        jne short L_442a32
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_442a32
        mov word ptr [edi*2], bx
L_442a32:
        add esi, eax
        inc edi
        dec ecx
        jne short L_442a16
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442a09
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 16->16: checkerboard (every other pixel). g_tbBlit16[10]
// FUNCTION: PINBALL 0x00442a48
extern "C" TB_NAKED void TBBlit16RemapChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        and dword ptr [ebp + 0x24], 1
        mov edx, dword ptr [ebp + 0x14]
        xor dword ptr [ebp + 0x24], 1
        mov eax, 1
        test dword ptr [ebp + 0x20], 1
        je short L_442a8b
        mov eax, 0xffffffff
L_442a8b:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov dword ptr [ebp - 4], ebx
        mov ecx, dword ptr [ebp + 0x10]
L_442a98:
        xor dword ptr [ebp - 4], 1
        jne short L_442aae
        mov bx, word ptr [esi*2]
        mov word ptr [edi*2], bx
L_442aae:
        add esi, eax
        inc edi
        dec ecx
        jne short L_442a98
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442a8b
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent; checkerboard (every other pixel). g_tbBlit16[11]
// FUNCTION: PINBALL 0x00442ac4
extern "C" TB_NAKED void TBBlit16RemapKeyedChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        and dword ptr [ebp + 0x24], 1
        mov edx, dword ptr [ebp + 0x14]
        xor dword ptr [ebp + 0x24], 1
        mov eax, 1
        test dword ptr [ebp + 0x20], 1
        je short L_442b07
        mov eax, 0xffffffff
L_442b07:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov dword ptr [ebp - 4], ebx
        mov ecx, dword ptr [ebp + 0x10]
L_442b14:
        xor dword ptr [ebp - 4], 1
        jne short L_442b30
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_442b30
        mov word ptr [edi*2], bx
L_442b30:
        add esi, eax
        inc edi
        dec ecx
        jne short L_442b14
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442b07
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent; only into dst pixels == 0; checkerboard (every other pixel). g_tbBlit16[12,13,28,29]
// FUNCTION: PINBALL 0x00442b46
extern "C" TB_NAKED void TBBlit16KeyedBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        and dword ptr [ebp + 0x24], 1
        mov edx, dword ptr [ebp + 0x14]
        xor dword ptr [ebp + 0x24], 1
        mov eax, 1
        test dword ptr [ebp + 0x20], 1
        je short L_442b89
        mov eax, 0xffffffff
L_442b89:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov dword ptr [ebp - 4], ebx
        mov ecx, dword ptr [ebp + 0x10]
L_442b96:
        xor dword ptr [ebp - 4], 1
        jne short L_442bbd
        cmp word ptr [edi*2], 0
        jne short L_442bbd
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_442bbd
        mov word ptr [edi*2], bx
L_442bbd:
        add esi, eax
        inc edi
        dec ecx
        jne short L_442b96
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442b89
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent; only into dst pixels == 0; checkerboard (every other pixel). g_tbBlit16[14,15,30,31]
// FUNCTION: PINBALL 0x00442bd3
extern "C" TB_NAKED void TBBlit16RemapKeyedBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        and dword ptr [ebp + 0x24], 1
        mov edx, dword ptr [ebp + 0x14]
        xor dword ptr [ebp + 0x24], 1
        mov eax, 1
        test dword ptr [ebp + 0x20], 1
        je short L_442c16
        mov eax, 0xffffffff
L_442c16:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov dword ptr [ebp - 4], ebx
        mov ecx, dword ptr [ebp + 0x10]
L_442c23:
        xor dword ptr [ebp - 4], 1
        jne short L_442c4a
        cmp word ptr [edi*2], 0
        jne short L_442c4a
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_442c4a
        mov word ptr [edi*2], bx
L_442c4a:
        add esi, eax
        inc edi
        dec ecx
        jne short L_442c23
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442c16
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent; XOR onto dst. g_tbBlit16[16,17]
// FUNCTION: PINBALL 0x00442c60
extern "C" TB_NAKED void TBBlit16KeyedXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_442c9a
        mov eax, 0xffffffff
L_442c9a:
        mov ecx, dword ptr [ebp + 0x10]
L_442c9d:
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_442cb3
        xor word ptr [edi*2], bx
L_442cb3:
        add esi, eax
        inc edi
        dec ecx
        jne short L_442c9d
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442c9a
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent; XOR onto dst. g_tbBlit16[18,19]
// FUNCTION: PINBALL 0x00442cc7
extern "C" TB_NAKED void TBBlit16RemapKeyedXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_442d01
        mov eax, 0xffffffff
L_442d01:
        mov ecx, dword ptr [ebp + 0x10]
L_442d04:
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_442d1a
        xor word ptr [edi*2], bx
L_442d1a:
        add esi, eax
        inc edi
        dec ecx
        jne short L_442d04
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442d01
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent; checkerboard (every other pixel); XOR onto dst. g_tbBlit16[24,25]
// FUNCTION: PINBALL 0x00442d2e
extern "C" TB_NAKED void TBBlit16KeyedCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        and dword ptr [ebp + 0x24], 1
        mov edx, dword ptr [ebp + 0x14]
        xor dword ptr [ebp + 0x24], 1
        mov eax, 1
        test dword ptr [ebp + 0x20], 1
        je short L_442d71
        mov eax, 0xffffffff
L_442d71:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov dword ptr [ebp - 4], ebx
        mov ecx, dword ptr [ebp + 0x10]
L_442d7e:
        xor dword ptr [ebp - 4], 1
        jne short L_442d9a
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_442d9a
        xor word ptr [edi*2], bx
L_442d9a:
        add esi, eax
        inc edi
        dec ecx
        jne short L_442d7e
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442d71
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 16->16: colour 0 transparent; checkerboard (every other pixel); XOR onto dst. g_tbBlit16[26,27]
// FUNCTION: PINBALL 0x00442db0
extern "C" TB_NAKED void TBBlit16RemapKeyedCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -4
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x18]
        mov esi, dword ptr [ebp + 0xc]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0x18], eax
        mov ebx, dword ptr [ebp + 0x1c]
        mov edi, dword ptr [ebp + 8]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x1c], ebx
        and dword ptr [ebp + 0x24], 1
        mov edx, dword ptr [ebp + 0x14]
        xor dword ptr [ebp + 0x24], 1
        mov eax, 1
        test dword ptr [ebp + 0x20], 1
        je short L_442df3
        mov eax, 0xffffffff
L_442df3:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov dword ptr [ebp - 4], ebx
        mov ecx, dword ptr [ebp + 0x10]
L_442e00:
        xor dword ptr [ebp - 4], 1
        jne short L_442e1c
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_442e1c
        xor word ptr [edi*2], bx
L_442e1c:
        add esi, eax
        inc edi
        dec ecx
        jne short L_442e00
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_442df3
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// scaled 16->16: plain copy. g_tbScale16[0]
// FUNCTION: PINBALL 0x00442e32
extern "C" TB_NAKED void TBScale16()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0xc]
        mov esi, dword ptr [ebp + 8]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0xc], eax
        mov ebx, dword ptr [ebp + 0x24]
        mov edi, dword ptr [ebp + 0x20]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x24], ebx
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry16], eax
        add dword ptr [g_tbRowStepCarry16], ebx
        mov dword ptr [g_tbRowStep16], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov ebx, eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov dword ptr [ebp - 0x10], ebx
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x40], eax
        je short L_442ebd
        mov eax, 0xffffffff
L_442ebd:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_442ec4:
        mov bx, word ptr [esi*2]
        mov word ptr [edi*2], bx
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, eax
        dec ecx
        jne short L_442ec4
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep16]
        dec dword ptr [ebp + 0x2c]
        jne short L_442ebd
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 16->16: colour 0 transparent. g_tbScale16[1]
// FUNCTION: PINBALL 0x00442eff
extern "C" TB_NAKED void TBScale16Keyed()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0xc]
        mov esi, dword ptr [ebp + 8]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0xc], eax
        mov ebx, dword ptr [ebp + 0x24]
        mov edi, dword ptr [ebp + 0x20]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x24], ebx
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry16], eax
        add dword ptr [g_tbRowStepCarry16], ebx
        mov dword ptr [g_tbRowStep16], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov ebx, eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov dword ptr [ebp - 0x10], ebx
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x40], eax
        je short L_442f8a
        mov eax, 0xffffffff
L_442f8a:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_442f91:
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_442fa7
        mov word ptr [edi*2], bx
L_442fa7:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, eax
        dec ecx
        jne short L_442f91
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep16]
        dec dword ptr [ebp + 0x2c]
        jne short L_442f8a
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 16->16: colour 0 transparent; only into dst pixels == 0. g_tbScale16[4,5,20,21]
// FUNCTION: PINBALL 0x00442fd2
extern "C" TB_NAKED void TBScale16KeyedBehind()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0xc]
        mov esi, dword ptr [ebp + 8]
        shr eax, 1
        shr esi, 1
        mov dword ptr [ebp + 0xc], eax
        mov ebx, dword ptr [ebp + 0x24]
        mov edi, dword ptr [ebp + 0x20]
        shr ebx, 1
        shr edi, 1
        mov dword ptr [ebp + 0x24], ebx
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry16], eax
        add dword ptr [g_tbRowStepCarry16], ebx
        mov dword ptr [g_tbRowStep16], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov ebx, eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov dword ptr [ebp - 0x10], ebx
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x40], eax
        je short L_44305d
        mov eax, 0xffffffff
L_44305d:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_443064:
        cmp word ptr [edi*2], 0
        jne short L_443085
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_443085
        mov word ptr [edi*2], bx
L_443085:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, eax
        dec ecx
        jne short L_443064
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep16]
        dec dword ptr [ebp + 0x2c]
        jne short L_44305d
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}
