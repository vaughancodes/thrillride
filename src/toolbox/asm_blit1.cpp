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

extern "C" char D_004430d0[];
extern "C" char D_0044314c[];
extern "C" char D_0044315d[];
extern "C" char D_00443173[];
extern "C" char D_004431b9[];
extern "C" char D_00443235[];
extern "C" char D_00443246[];
extern "C" char D_00443262[];
extern "C" char D_004432a8[];
extern "C" char D_00443324[];
extern "C" char D_00443335[];
extern "C" char D_0044335c[];
extern "C" char D_0044340d[];
extern "C" char D_00443414[];
extern "C" char D_0044342a[];
extern "C" char D_00443475[];
extern "C" char D_004434f1[];
extern "C" char D_00443502[];
extern "C" char D_0044351e[];
extern "C" char D_00443569[];
extern "C" char D_00443571[];
extern "C" char D_00443587[];
extern "C" char D_00443592[];
extern "C" char D_004435be[];
extern "C" char D_004435ea[];
extern "C" char D_004435f2[];
extern "C" char D_00443608[];
extern "C" char D_00443613[];
extern "C" char D_0044363f[];
extern "C" char D_00443668[];
extern "C" char D_00443670[];
extern "C" char D_00443680[];
extern "C" char D_00443683[];
extern "C" char D_0044368b[];
extern "C" char D_00443693[];
extern "C" char D_004436c9[];
extern "C" char D_004436f4[];
extern "C" char D_004436fc[];
extern "C" char D_0044370c[];
extern "C" char D_0044370f[];
extern "C" char D_00443717[];
extern "C" char D_0044371f[];
extern "C" char D_00443755[];
extern "C" char D_00443783[];
extern "C" char D_004437cd[];
extern "C" char D_004437ea[];
extern "C" char D_0044381d[];
extern "C" char D_00443836[];
extern "C" char D_00443869[];
extern "C" char D_0044388c[];
extern "C" char D_004438c4[];
extern "C" char D_004438d6[];
extern "C" char D_00443915[];
extern "C" char D_0044392d[];
extern "C" char D_0044396c[];
extern "C" char D_00443988[];
extern "C" char D_004439c7[];
extern "C" char D_004439e9[];
extern "C" char D_00443a28[];
extern "C" char D_00443a46[];
extern "C" char D_00443a85[];
extern "C" char D_00443aad[];
extern "C" char g_tbRowStepCarry16[]; // 0x00473ec0 y row step + one source row (16-bit sources, picked on y-fraction carry)
extern "C" char g_tbRowStep16[];     // 0x00473ec4 y row step (16-bit sources)
extern "C" char g_tbRemapTable[];    // 0x00474200 256-byte index remap (draw flag 0x100)

// scaled 16->16: checkerboard (every other pixel). g_tbScale16[8]
// FUNCTION: PINBALL 0x004430b0
extern "C" TB_NAKED void TBScale16Checker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_4430d0
        mov dword ptr [ebp - 0x10], 0xffffffff
L_4430d0:
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp + 0x44], eax
        mov dword ptr [ebp - 0x14], eax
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
        mov eax, ebx
L_44314c:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov dword ptr [ebp - 0x14], ebx
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_44315d:
        xor dword ptr [ebp - 0x14], 1
        jne short L_443173
        mov bx, word ptr [esi*2]
        mov word ptr [edi*2], bx
L_443173:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_44315d
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep16]
        dec dword ptr [ebp + 0x2c]
        jne short L_44314c
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 16->16: colour 0 transparent; checkerboard (every other pixel). g_tbScale16[9]
// FUNCTION: PINBALL 0x00443199
extern "C" TB_NAKED void TBScale16KeyedChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_4431b9
        mov dword ptr [ebp - 0x10], 0xffffffff
L_4431b9:
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp + 0x44], eax
        mov dword ptr [ebp - 0x14], eax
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
        mov eax, ebx
L_443235:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov dword ptr [ebp - 0x14], ebx
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_443246:
        xor dword ptr [ebp - 0x14], 1
        jne short L_443262
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_443262
        mov word ptr [edi*2], bx
L_443262:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_443246
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep16]
        dec dword ptr [ebp + 0x2c]
        jne short L_443235
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 16->16: colour 0 transparent; only into dst pixels == 0; checkerboard (every other pixel). g_tbScale16[12,13,28,29]
// FUNCTION: PINBALL 0x00443288
extern "C" TB_NAKED void TBScale16KeyedBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_4432a8
        mov dword ptr [ebp - 0x10], 0xffffffff
L_4432a8:
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp + 0x44], eax
        mov dword ptr [ebp - 0x14], eax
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
        mov eax, ebx
L_443324:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov dword ptr [ebp - 0x14], ebx
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_443335:
        xor dword ptr [ebp - 0x14], 1
        jne short L_44335c
        cmp word ptr [edi*2], 0
        jne short L_44335c
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_44335c
        mov word ptr [edi*2], bx
L_44335c:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_443335
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep16]
        dec dword ptr [ebp + 0x2c]
        jne short L_443324
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 16->16: colour 0 transparent; XOR onto dst. g_tbScale16[16,17]
// FUNCTION: PINBALL 0x00443382
extern "C" TB_NAKED void TBScale16KeyedXor()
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
        je short L_44340d
        mov eax, 0xffffffff
L_44340d:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_443414:
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_44342a
        xor word ptr [edi*2], bx
L_44342a:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, eax
        dec ecx
        jne short L_443414
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep16]
        dec dword ptr [ebp + 0x2c]
        jne short L_44340d
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 16->16: colour 0 transparent; checkerboard (every other pixel); XOR onto dst. g_tbScale16[24,25]
// FUNCTION: PINBALL 0x00443455
extern "C" TB_NAKED void TBScale16KeyedCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_443475
        mov dword ptr [ebp - 0x10], 0xffffffff
L_443475:
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp + 0x44], eax
        mov dword ptr [ebp - 0x14], eax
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
        mov eax, ebx
L_4434f1:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov dword ptr [ebp - 0x14], ebx
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_443502:
        xor dword ptr [ebp - 0x14], 1
        jne short L_44351e
        mov bx, word ptr [esi*2]
        cmp bx, 0
        je short L_44351e
        xor word ptr [edi*2], bx
L_44351e:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_443502
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep16]
        dec dword ptr [ebp + 0x2c]
        jne short L_4434f1
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): plain copy. g_tbBlit8to16[0]
// FUNCTION: PINBALL 0x00443550
extern "C" TB_NAKED void TBBlit8To16()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x20]
        mov esi, dword ptr [ebp + 0xc]
        shr ebx, 1
        mov edi, dword ptr [ebp + 8]
        mov ecx, dword ptr [ebp + 0x10]
        mov edx, dword ptr [ebp + 0x14]
L_443569:
        test edi, 3
        je short L_443587
L_443571:
        mov bl, byte ptr [esi]
        inc esi
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
        add edi, 2
        dec ecx
        jne short L_443569
        jmp short L_4435be
L_443587:
        test ecx, 0xfffffffe
        je short L_443571
        sub ecx, 2
L_443592:
        mov bl, byte ptr [esi + 1]
        add esi, 2
        add edi, 4
        mov ax, word ptr [ebx*2]
        mov bl, byte ptr [esi - 2]
        shl eax, 0x10
        or ax, word ptr [ebx*2]
        mov dword ptr [edi - 4], eax
        sub ecx, 2
        jns short L_443592
        add ecx, 2
        jne short L_443571
L_4435be:
        add esi, dword ptr [ebp + 0x18]
        add edi, dword ptr [ebp + 0x1c]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_443569
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): mirrored. g_tbBlit8to16M[0]
// FUNCTION: PINBALL 0x004435d1
extern "C" TB_NAKED void TBBlit8To16Mirror()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov ebx, dword ptr [ebp + 0x20]
        shr ebx, 1
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 8]
        mov ecx, dword ptr [ebp + 0x10]
        mov edx, dword ptr [ebp + 0x14]
L_4435ea:
        test edi, 3
        je short L_443608
L_4435f2:
        mov bl, byte ptr [esi]
        dec esi
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
        add edi, 2
        dec ecx
        jne short L_4435ea
        jmp short L_44363f
L_443608:
        test ecx, 0xfffffffe
        je short L_4435f2
        sub ecx, 2
L_443613:
        mov bl, byte ptr [esi - 1]
        sub esi, 2
        add edi, 4
        mov ax, word ptr [ebx*2]
        mov bl, byte ptr [esi + 2]
        shl eax, 0x10
        or ax, word ptr [ebx*2]
        mov dword ptr [edi - 4], eax
        sub ecx, 2
        jns short L_443613
        add ecx, 2
        jne short L_4435f2
L_44363f:
        add esi, dword ptr [ebp + 0x18]
        add edi, dword ptr [ebp + 0x1c]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_4435ea
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): src index 0 transparent. g_tbBlit8to16[1]
// FUNCTION: PINBALL 0x00443652
extern "C" TB_NAKED void TBBlit8To16Keyed()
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
        mov ebx, dword ptr [ebp + 0x20]
        shr ebx, 1
        mov ecx, dword ptr [ebp + 0x10]
L_443668:
        test edi, 3
        je short L_44368b
L_443670:
        mov bl, byte ptr [esi]
        inc esi
        cmp bl, 0
        je short L_443683
        mov ax, word ptr [ebx*2]
L_443680:
        mov word ptr [edi], ax
L_443683:
        add edi, 2
        dec ecx
        jne short L_443668
        jmp short L_4436c9
L_44368b:
        test ecx, 0xfffffffe
        je short L_443670
L_443693:
        mov bl, byte ptr [esi]
        inc esi
        cmp bl, 0
        je short L_443683
        mov ax, word ptr [ebx*2]
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_443680
        shl eax, 0x10
        or ax, word ptr [ebx*2]
        add edi, 4
        rol eax, 0x10
        inc esi
        mov dword ptr [edi - 4], eax
        sub ecx, 2
        cmp ecx, 1
        jg short L_443693
        je short L_443670
L_4436c9:
        add esi, dword ptr [ebp + 0x18]
        add edi, dword ptr [ebp + 0x1c]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443668
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): src index 0 transparent; mirrored. g_tbBlit8to16M[1]
// FUNCTION: PINBALL 0x004436de
extern "C" TB_NAKED void TBBlit8To16MirrorKeyed()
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
        mov ebx, dword ptr [ebp + 0x20]
        shr ebx, 1
        mov ecx, dword ptr [ebp + 0x10]
L_4436f4:
        test edi, 3
        je short L_443717
L_4436fc:
        mov bl, byte ptr [esi]
        dec esi
        cmp bl, 0
        je short L_44370f
        mov ax, word ptr [ebx*2]
L_44370c:
        mov word ptr [edi], ax
L_44370f:
        add edi, 2
        dec ecx
        jne short L_4436f4
        jmp short L_443755
L_443717:
        test ecx, 0xfffffffe
        je short L_4436fc
L_44371f:
        mov bl, byte ptr [esi]
        dec esi
        cmp bl, 0
        je short L_44370f
        mov ax, word ptr [ebx*2]
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_44370c
        shl eax, 0x10
        or ax, word ptr [ebx*2]
        add edi, 4
        rol eax, 0x10
        dec esi
        mov dword ptr [edi - 4], eax
        sub ecx, 2
        cmp ecx, 1
        jg short L_44371f
        je short L_4436fc
L_443755:
        add esi, dword ptr [ebp + 0x18]
        add edi, dword ptr [ebp + 0x1c]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_4436f4
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table. g_tbBlit8to16[2]
// FUNCTION: PINBALL 0x0044376a
extern "C" TB_NAKED void TBBlit8To16Remap()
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
        mov ebx, dword ptr [ebp + 0x20]
        mov edx, dword ptr [ebp + 0x14]
        mov ecx, dword ptr [ebp + 0x10]
        shr ebx, 1
L_443783:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
        inc esi
        add edi, 2
        dec ecx
        jne short L_443783
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_443783
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent. g_tbBlit8to16[3]
// FUNCTION: PINBALL 0x004437b4
extern "C" TB_NAKED void TBBlit8To16RemapKeyed()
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
        mov ebx, dword ptr [ebp + 0x20]
        mov edx, dword ptr [ebp + 0x14]
        mov ecx, dword ptr [ebp + 0x10]
        shr ebx, 1
L_4437cd:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_4437ea
        mov word ptr [edi], ax
L_4437ea:
        inc esi
        add edi, 2
        dec ecx
        jne short L_4437cd
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_4437cd
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): colour 0 transparent; only into dst pixels == 0. g_tbBlit8to16[4,5,20,21]
// FUNCTION: PINBALL 0x00443804
extern "C" TB_NAKED void TBBlit8To16KeyedBehind()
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
        mov ebx, dword ptr [ebp + 0x20]
        mov edx, dword ptr [ebp + 0x14]
        mov ecx, dword ptr [ebp + 0x10]
        shr ebx, 1
L_44381d:
        cmp word ptr [edi], 0
        jne short L_443836
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443836
        mov word ptr [edi], ax
L_443836:
        inc esi
        add edi, 2
        dec ecx
        jne short L_44381d
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_44381d
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent; only into dst pixels == 0. g_tbBlit8to16[6,7,22,23]
// FUNCTION: PINBALL 0x00443850
extern "C" TB_NAKED void TBBlit8To16RemapKeyedBehind()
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
        mov ebx, dword ptr [ebp + 0x20]
        mov edx, dword ptr [ebp + 0x14]
        mov ecx, dword ptr [ebp + 0x10]
        shr ebx, 1
L_443869:
        cmp word ptr [edi], 0
        jne short L_44388c
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_44388c
        mov word ptr [edi], ax
L_44388c:
        inc esi
        add edi, 2
        dec ecx
        jne short L_443869
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_443869
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): checkerboard (every other pixel). g_tbBlit8to16[8]
// FUNCTION: PINBALL 0x004438a6
extern "C" TB_NAKED void TBBlit8To16Checker()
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
        mov ebx, dword ptr [ebp + 0x20]
        mov edx, dword ptr [ebp + 0x24]
        shr ebx, 1
        xor edx, 1
        mov ecx, dword ptr [ebp + 0x10]
        mov dh, dl
L_4438c4:
        xor dl, 1
        jne short L_4438d6
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
L_4438d6:
        inc esi
        add edi, 2
        dec ecx
        jne short L_4438c4
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_4438c4
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): colour 0 transparent; checkerboard (every other pixel). g_tbBlit8to16[9]
// FUNCTION: PINBALL 0x004438f7
extern "C" TB_NAKED void TBBlit8To16KeyedChecker()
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
        mov ebx, dword ptr [ebp + 0x20]
        mov edx, dword ptr [ebp + 0x24]
        shr ebx, 1
        xor edx, 1
        mov ecx, dword ptr [ebp + 0x10]
        mov dh, dl
L_443915:
        xor dl, 1
        jne short L_44392d
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_44392d
        mov word ptr [edi], ax
L_44392d:
        inc esi
        add edi, 2
        dec ecx
        jne short L_443915
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443915
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; checkerboard (every other pixel). g_tbBlit8to16[10]
// FUNCTION: PINBALL 0x0044394e
extern "C" TB_NAKED void TBBlit8To16RemapChecker()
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
        mov ebx, dword ptr [ebp + 0x20]
        mov edx, dword ptr [ebp + 0x24]
        shr ebx, 1
        xor edx, 1
        mov ecx, dword ptr [ebp + 0x10]
        mov dh, dl
L_44396c:
        xor dl, 1
        jne short L_443988
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
L_443988:
        inc esi
        add edi, 2
        dec ecx
        jne short L_44396c
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_44396c
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent; checkerboard (every other pixel). g_tbBlit8to16[11]
// FUNCTION: PINBALL 0x004439a9
extern "C" TB_NAKED void TBBlit8To16RemapKeyedChecker()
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
        mov ebx, dword ptr [ebp + 0x20]
        mov edx, dword ptr [ebp + 0x24]
        shr ebx, 1
        xor edx, 1
        mov ecx, dword ptr [ebp + 0x10]
        mov dh, dl
L_4439c7:
        xor dl, 1
        jne short L_4439e9
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_4439e9
        mov word ptr [edi], ax
L_4439e9:
        inc esi
        add edi, 2
        dec ecx
        jne short L_4439c7
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_4439c7
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): colour 0 transparent; only into dst pixels == 0; checkerboard (every other pixel). g_tbBlit8to16[12,13,28,29]
// FUNCTION: PINBALL 0x00443a0a
extern "C" TB_NAKED void TBBlit8To16KeyedBehindChecker()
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
        mov ebx, dword ptr [ebp + 0x20]
        mov edx, dword ptr [ebp + 0x24]
        shr ebx, 1
        xor edx, 1
        mov ecx, dword ptr [ebp + 0x10]
        mov dh, dl
L_443a28:
        xor dl, 1
        jne short L_443a46
        cmp word ptr [edi], 0
        jne short L_443a46
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443a46
        mov word ptr [edi], ax
L_443a46:
        inc esi
        add edi, 2
        dec ecx
        jne short L_443a28
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443a28
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent; only into dst pixels == 0; checkerboard (every other pixel). g_tbBlit8to16[14,15,30,31]
// FUNCTION: PINBALL 0x00443a67
extern "C" TB_NAKED void TBBlit8To16RemapKeyedBehindChecker()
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
        mov ebx, dword ptr [ebp + 0x20]
        mov edx, dword ptr [ebp + 0x24]
        shr ebx, 1
        xor edx, 1
        mov ecx, dword ptr [ebp + 0x10]
        mov dh, dl
L_443a85:
        xor dl, 1
        jne short L_443aad
        cmp word ptr [edi], 0
        jne short L_443aad
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443aad
        mov word ptr [edi], ax
L_443aad:
        inc esi
        add edi, 2
        dec ecx
        jne short L_443a85
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443a85
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}
