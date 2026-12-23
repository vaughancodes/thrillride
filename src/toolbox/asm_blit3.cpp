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

extern "C" char D_004441e4[];
extern "C" char D_004441eb[];
extern "C" char D_004441fe[];
extern "C" char D_00444295[];
extern "C" char D_0044429c[];
extern "C" char D_0044434a[];
extern "C" char D_00444351[];
extern "C" char D_0044436e[];
extern "C" char D_00444405[];
extern "C" char D_0044440c[];
extern "C" char D_00444425[];
extern "C" char D_004444bc[];
extern "C" char D_004444c3[];
extern "C" char D_004444e6[];
extern "C" char D_00444589[];
extern "C" char D_0044459c[];
extern "C" char D_004445af[];
extern "C" char D_00444652[];
extern "C" char D_00444665[];
extern "C" char D_0044467e[];
extern "C" char D_00444721[];
extern "C" char D_00444734[];
extern "C" char D_00444751[];
extern "C" char D_004447f4[];
extern "C" char D_00444807[];
extern "C" char D_0044482a[];
extern "C" char D_004448cd[];
extern "C" char D_004448e0[];
extern "C" char D_004448ff[];
extern "C" char D_004449a2[];
extern "C" char D_004449b5[];
extern "C" char D_004449de[];
extern "C" char D_00444a75[];
extern "C" char D_00444a7c[];
extern "C" char D_00444a8f[];
extern "C" char D_00444b26[];
extern "C" char D_00444b2d[];
extern "C" char D_00444b4a[];
extern "C" char D_00444bed[];
extern "C" char D_00444c00[];
extern "C" char D_00444c19[];
extern "C" char D_00444cbc[];
extern "C" char D_00444ccf[];
extern "C" char D_00444cf2[];
extern "C" char D_00444d95[];
extern "C" char D_00444da8[];
extern "C" char D_00444dc1[];
extern "C" char D_00444e64[];
extern "C" char D_00444e77[];
extern "C" char D_00444e96[];
extern "C" char D_00444f39[];
extern "C" char D_00444f4c[];
extern "C" char D_00444f6f[];
extern "C" char D_00445012[];
extern "C" char D_00445025[];
extern "C" char D_0044504e[];
extern "C" char g_tbRowStepCarry8[]; // 0x00473fe0 y row step + one source row (8-bit sources)
extern "C" char g_tbRowStep8[];      // 0x00473fe4 y row step (8-bit sources)
extern "C" char g_tbRemapTable[];    // 0x00474200 256-byte index remap (draw flag 0x100)

// scaled 8->16 (remap): colour 0 transparent. g_tbScale8to16[1]
// FUNCTION: PINBALL 0x00444179
extern "C" TB_NAKED void TBScale8To16Keyed()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_4441e4:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_4441eb:
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_4441fe
        mov word ptr [edi], ax
L_4441fe:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, 2
        dec ecx
        jne short L_4441eb
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_4441e4
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): index via 0x474200 table. g_tbScale8to16[2]
// FUNCTION: PINBALL 0x0044422a
extern "C" TB_NAKED void TBScale8To16Remap()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444295:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_44429c:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, 2
        dec ecx
        jne short L_44429c
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444295
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): index via 0x474200 table; colour 0 transparent. g_tbScale8to16[3]
// FUNCTION: PINBALL 0x004442df
extern "C" TB_NAKED void TBScale8To16RemapKeyed()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_44434a:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_444351:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_44436e
        mov word ptr [edi], ax
L_44436e:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, 2
        dec ecx
        jne short L_444351
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_44434a
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): colour 0 transparent; only into dst pixels == 0. g_tbScale8to16[4,5,20,21]
// FUNCTION: PINBALL 0x0044439a
extern "C" TB_NAKED void TBScale8To16KeyedBehind()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444405:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_44440c:
        cmp word ptr [edi], 0
        jne short L_444425
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_444425
        mov word ptr [edi], ax
L_444425:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, 2
        dec ecx
        jne short L_44440c
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444405
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): index via 0x474200 table; colour 0 transparent; only into dst pixels == 0. g_tbScale8to16[6,7,22,23]
// FUNCTION: PINBALL 0x00444451
extern "C" TB_NAKED void TBScale8To16RemapKeyedBehind()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_4444bc:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_4444c3:
        cmp word ptr [edi], 0
        jne short L_4444e6
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_4444e6
        mov word ptr [edi], ax
L_4444e6:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, 2
        dec ecx
        jne short L_4444c3
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_4444bc
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): checkerboard (every other pixel). g_tbScale8to16[8]
// FUNCTION: PINBALL 0x00444512
extern "C" TB_NAKED void TBScale8To16Checker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444589:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_44459c:
        xor dword ptr [ebp + 0x44], 1
        jne short L_4445af
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
L_4445af:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_44459c
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444589
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): colour 0 transparent; checkerboard (every other pixel). g_tbScale8to16[9]
// FUNCTION: PINBALL 0x004445db
extern "C" TB_NAKED void TBScale8To16KeyedChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444652:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_444665:
        xor dword ptr [ebp + 0x44], 1
        jne short L_44467e
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_44467e
        mov word ptr [edi], ax
L_44467e:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_444665
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444652
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): index via 0x474200 table; checkerboard (every other pixel). g_tbScale8to16[10]
// FUNCTION: PINBALL 0x004446aa
extern "C" TB_NAKED void TBScale8To16RemapChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444721:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_444734:
        xor dword ptr [ebp + 0x44], 1
        jne short L_444751
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
L_444751:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_444734
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444721
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): index via 0x474200 table; colour 0 transparent; checkerboard (every other pixel). g_tbScale8to16[11]
// FUNCTION: PINBALL 0x0044477d
extern "C" TB_NAKED void TBScale8To16RemapKeyedChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_4447f4:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_444807:
        xor dword ptr [ebp + 0x44], 1
        jne short L_44482a
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_44482a
        mov word ptr [edi], ax
L_44482a:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_444807
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_4447f4
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): colour 0 transparent; only into dst pixels == 0; checkerboard (every other pixel). g_tbScale8to16[12,13,28,29]
// FUNCTION: PINBALL 0x00444856
extern "C" TB_NAKED void TBScale8To16KeyedBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_4448cd:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_4448e0:
        xor dword ptr [ebp + 0x44], 1
        jne short L_4448ff
        cmp word ptr [edi], 0
        jne short L_4448ff
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_4448ff
        mov word ptr [edi], ax
L_4448ff:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_4448e0
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_4448cd
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): index via 0x474200 table; colour 0 transparent; only into dst pixels == 0; checkerboard (every other pixel). g_tbScale8to16[14,15,30,31]
// FUNCTION: PINBALL 0x0044492b
extern "C" TB_NAKED void TBScale8To16RemapKeyedBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_4449a2:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_4449b5:
        xor dword ptr [ebp + 0x44], 1
        jne short L_4449de
        cmp word ptr [edi], 0
        jne short L_4449de
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_4449de
        mov word ptr [edi], ax
L_4449de:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_4449b5
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_4449a2
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): colour 0 transparent; XOR onto dst. g_tbScale8to16[16,17]
// FUNCTION: PINBALL 0x00444a0a
extern "C" TB_NAKED void TBScale8To16KeyedXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444a75:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_444a7c:
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_444a8f
        xor word ptr [edi], ax
L_444a8f:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, 2
        dec ecx
        jne short L_444a7c
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444a75
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): index via 0x474200 table; colour 0 transparent; XOR onto dst. g_tbScale8to16[18,19]
// FUNCTION: PINBALL 0x00444abb
extern "C" TB_NAKED void TBScale8To16RemapKeyedXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444b26:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_444b2d:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_444b4a
        xor word ptr [edi], ax
L_444b4a:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, 2
        dec ecx
        jne short L_444b2d
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444b26
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): colour 0 transparent; checkerboard (every other pixel); XOR onto dst. g_tbScale8to16[24,25]
// FUNCTION: PINBALL 0x00444b76
extern "C" TB_NAKED void TBScale8To16KeyedCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444bed:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_444c00:
        xor dword ptr [ebp + 0x44], 1
        jne short L_444c19
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_444c19
        xor word ptr [edi], ax
L_444c19:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_444c00
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444bed
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): index via 0x474200 table; colour 0 transparent; checkerboard (every other pixel); XOR onto dst. g_tbScale8to16[26,27]
// FUNCTION: PINBALL 0x00444c45
extern "C" TB_NAKED void TBScale8To16RemapKeyedCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444cbc:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_444ccf:
        xor dword ptr [ebp + 0x44], 1
        jne short L_444cf2
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_444cf2
        xor word ptr [edi], ax
L_444cf2:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_444ccf
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444cbc
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): only into dst pixels == 0; checkerboard (every other pixel); XOR onto dst. not in any dispatch table
// FUNCTION: PINBALL 0x00444d1e
extern "C" TB_NAKED void TBScale8To16BehindCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444d95:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_444da8:
        xor dword ptr [ebp + 0x44], 1
        jne short L_444dc1
        cmp word ptr [edi], 0
        jne short L_444dc1
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        xor word ptr [edi], ax
L_444dc1:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_444da8
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444d95
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): colour 0 transparent; only into dst pixels == 0; checkerboard (every other pixel); XOR onto dst. not in any dispatch table
// FUNCTION: PINBALL 0x00444ded
extern "C" TB_NAKED void TBScale8To16KeyedBehindCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444e64:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_444e77:
        xor dword ptr [ebp + 0x44], 1
        jne short L_444e96
        cmp word ptr [edi], 0
        jne short L_444e96
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_444e96
        xor word ptr [edi], ax
L_444e96:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_444e77
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444e64
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): index via 0x474200 table; only into dst pixels == 0; checkerboard (every other pixel); XOR onto dst. not in any dispatch table
// FUNCTION: PINBALL 0x00444ec2
extern "C" TB_NAKED void TBScale8To16RemapBehindCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_444f39:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_444f4c:
        xor dword ptr [ebp + 0x44], 1
        jne short L_444f6f
        cmp word ptr [edi], 0
        jne short L_444f6f
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        xor word ptr [edi], ax
L_444f6f:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_444f4c
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444f39
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): index via 0x474200 table; colour 0 transparent; only into dst pixels == 0; checkerboard (every other pixel); XOR onto dst. not in any dispatch table
// FUNCTION: PINBALL 0x00444f9b
extern "C" TB_NAKED void TBScale8To16RemapKeyedBehindCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x14
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x44]
        and eax, 1
        xor eax, 1
        mov dword ptr [ebp - 0x14], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbRowStepCarry8], eax
        add dword ptr [g_tbRowStepCarry8], ebx
        mov dword ptr [g_tbRowStep8], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 0xc], eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov ebx, dword ptr [ebp + 0x40]
        mov eax, 0
        shr ebx, 1
L_445012:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_445025:
        xor dword ptr [ebp + 0x44], 1
        jne short L_44504e
        cmp word ptr [edi], 0
        jne short L_44504e
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_44504e
        xor word ptr [edi], ax
L_44504e:
        add edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_445025
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_445012
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}
