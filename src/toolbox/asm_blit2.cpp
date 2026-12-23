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

extern "C" char D_00443ae7[];
extern "C" char D_00443afa[];
extern "C" char D_00443b2d[];
extern "C" char D_00443b4a[];
extern "C" char D_00443b82[];
extern "C" char D_00443b9a[];
extern "C" char D_00443bd9[];
extern "C" char D_00443bfb[];
extern "C" char D_00443c35[];
extern "C" char D_00443c7f[];
extern "C" char D_00443c9c[];
extern "C" char D_00443ccf[];
extern "C" char D_00443ce8[];
extern "C" char D_00443d1b[];
extern "C" char D_00443d3e[];
extern "C" char D_00443d76[];
extern "C" char D_00443d88[];
extern "C" char D_00443dc7[];
extern "C" char D_00443ddf[];
extern "C" char D_00443e1e[];
extern "C" char D_00443e3a[];
extern "C" char D_00443e79[];
extern "C" char D_00443e9b[];
extern "C" char D_00443eda[];
extern "C" char D_00443ef8[];
extern "C" char D_00443f37[];
extern "C" char D_00443f5f[];
extern "C" char D_00443f99[];
extern "C" char D_00443fac[];
extern "C" char D_00443fdf[];
extern "C" char D_00443ffc[];
extern "C" char D_00444034[];
extern "C" char D_0044404c[];
extern "C" char D_0044408b[];
extern "C" char D_004440ad[];
extern "C" char D_00444139[];
extern "C" char D_00444140[];
extern "C" char g_tbRowStepCarry8[]; // 0x00473fe0 y row step + one source row (8-bit sources)
extern "C" char g_tbRowStep8[];      // 0x00473fe4 y row step (8-bit sources)
extern "C" char g_tbRemapTable[];    // 0x00474200 256-byte index remap (draw flag 0x100)

// 8->16 (remap): colour 0 transparent; XOR onto dst. g_tbBlit8to16[16,17]
// FUNCTION: PINBALL 0x00443ace
extern "C" TB_NAKED void TBBlit8To16KeyedXor()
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
L_443ae7:
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443afa
        xor word ptr [edi], ax
L_443afa:
        inc esi
        add edi, 2
        dec ecx
        jne short L_443ae7
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_443ae7
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent; XOR onto dst. g_tbBlit8to16[18,19]
// FUNCTION: PINBALL 0x00443b14
extern "C" TB_NAKED void TBBlit8To16RemapKeyedXor()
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
L_443b2d:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443b4a
        xor word ptr [edi], ax
L_443b4a:
        inc esi
        add edi, 2
        dec ecx
        jne short L_443b2d
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_443b2d
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): colour 0 transparent; checkerboard (every other pixel); XOR onto dst. g_tbBlit8to16[24,25]
// FUNCTION: PINBALL 0x00443b64
extern "C" TB_NAKED void TBBlit8To16KeyedCheckerXor()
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
L_443b82:
        xor dl, 1
        jne short L_443b9a
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443b9a
        xor word ptr [edi], ax
L_443b9a:
        inc esi
        add edi, 2
        dec ecx
        jne short L_443b82
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443b82
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent; checkerboard (every other pixel); XOR onto dst. g_tbBlit8to16[26,27]
// FUNCTION: PINBALL 0x00443bbb
extern "C" TB_NAKED void TBBlit8To16RemapKeyedCheckerXor()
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
L_443bd9:
        xor dl, 1
        jne short L_443bfb
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443bfb
        xor word ptr [edi], ax
L_443bfb:
        inc esi
        add edi, 2
        dec ecx
        jne short L_443bd9
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443bd9
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; mirrored. g_tbBlit8to16M[2]
// FUNCTION: PINBALL 0x00443c1c
extern "C" TB_NAKED void TBBlit8To16MirrorRemap()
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
L_443c35:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
        dec esi
        add edi, 2
        dec ecx
        jne short L_443c35
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_443c35
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent; mirrored. g_tbBlit8to16M[3]
// FUNCTION: PINBALL 0x00443c66
extern "C" TB_NAKED void TBBlit8To16MirrorRemapKeyed()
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
L_443c7f:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443c9c
        mov word ptr [edi], ax
L_443c9c:
        dec esi
        add edi, 2
        dec ecx
        jne short L_443c7f
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_443c7f
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): colour 0 transparent; only into dst pixels == 0; mirrored. g_tbBlit8to16M[4,5,20,21]
// FUNCTION: PINBALL 0x00443cb6
extern "C" TB_NAKED void TBBlit8To16MirrorKeyedBehind()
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
L_443ccf:
        cmp word ptr [edi], 0
        jne short L_443ce8
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443ce8
        mov word ptr [edi], ax
L_443ce8:
        dec esi
        add edi, 2
        dec ecx
        jne short L_443ccf
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_443ccf
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent; only into dst pixels == 0; mirrored. g_tbBlit8to16M[6,7,22,23]
// FUNCTION: PINBALL 0x00443d02
extern "C" TB_NAKED void TBBlit8To16MirrorRemapKeyedBehind()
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
L_443d1b:
        cmp word ptr [edi], 0
        jne short L_443d3e
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443d3e
        mov word ptr [edi], ax
L_443d3e:
        dec esi
        add edi, 2
        dec ecx
        jne short L_443d1b
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_443d1b
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): checkerboard (every other pixel); mirrored. g_tbBlit8to16M[8]
// FUNCTION: PINBALL 0x00443d58
extern "C" TB_NAKED void TBBlit8To16MirrorChecker()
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
L_443d76:
        xor dl, 1
        jne short L_443d88
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
L_443d88:
        dec esi
        add edi, 2
        dec ecx
        jne short L_443d76
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443d76
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): colour 0 transparent; checkerboard (every other pixel); mirrored. g_tbBlit8to16M[9]
// FUNCTION: PINBALL 0x00443da9
extern "C" TB_NAKED void TBBlit8To16MirrorKeyedChecker()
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
L_443dc7:
        xor dl, 1
        jne short L_443ddf
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443ddf
        mov word ptr [edi], ax
L_443ddf:
        dec esi
        add edi, 2
        dec ecx
        jne short L_443dc7
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443dc7
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; checkerboard (every other pixel); mirrored. g_tbBlit8to16M[10]
// FUNCTION: PINBALL 0x00443e00
extern "C" TB_NAKED void TBBlit8To16MirrorRemapChecker()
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
L_443e1e:
        xor dl, 1
        jne short L_443e3a
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
L_443e3a:
        dec esi
        add edi, 2
        dec ecx
        jne short L_443e1e
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443e1e
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent; checkerboard (every other pixel); mirrored. g_tbBlit8to16M[11]
// FUNCTION: PINBALL 0x00443e5b
extern "C" TB_NAKED void TBBlit8To16MirrorRemapKeyedChecker()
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
L_443e79:
        xor dl, 1
        jne short L_443e9b
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443e9b
        mov word ptr [edi], ax
L_443e9b:
        dec esi
        add edi, 2
        dec ecx
        jne short L_443e79
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443e79
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): colour 0 transparent; only into dst pixels == 0; checkerboard (every other pixel); mirrored. g_tbBlit8to16M[12,13,28,29]
// FUNCTION: PINBALL 0x00443ebc
extern "C" TB_NAKED void TBBlit8To16MirrorKeyedBehindChecker()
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
L_443eda:
        xor dl, 1
        jne short L_443ef8
        cmp word ptr [edi], 0
        jne short L_443ef8
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443ef8
        mov word ptr [edi], ax
L_443ef8:
        dec esi
        add edi, 2
        dec ecx
        jne short L_443eda
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443eda
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent; only into dst pixels == 0; checkerboard (every other pixel); mirrored. g_tbBlit8to16M[14,15,30,31]
// FUNCTION: PINBALL 0x00443f19
extern "C" TB_NAKED void TBBlit8To16MirrorRemapKeyedBehindChecker()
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
L_443f37:
        xor dl, 1
        jne short L_443f5f
        cmp word ptr [edi], 0
        jne short L_443f5f
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443f5f
        mov word ptr [edi], ax
L_443f5f:
        dec esi
        add edi, 2
        dec ecx
        jne short L_443f37
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_443f37
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): colour 0 transparent; XOR onto dst; mirrored. g_tbBlit8to16M[16,17]
// FUNCTION: PINBALL 0x00443f80
extern "C" TB_NAKED void TBBlit8To16MirrorKeyedXor()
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
L_443f99:
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443fac
        xor word ptr [edi], ax
L_443fac:
        dec esi
        add edi, 2
        dec ecx
        jne short L_443f99
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_443f99
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent; XOR onto dst; mirrored. g_tbBlit8to16M[18,19]
// FUNCTION: PINBALL 0x00443fc6
extern "C" TB_NAKED void TBBlit8To16MirrorRemapKeyedXor()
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
L_443fdf:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_443ffc
        xor word ptr [edi], ax
L_443ffc:
        dec esi
        add edi, 2
        dec ecx
        jne short L_443fdf
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_443fdf
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): colour 0 transparent; checkerboard (every other pixel); XOR onto dst; mirrored. g_tbBlit8to16M[24,25]
// FUNCTION: PINBALL 0x00444016
extern "C" TB_NAKED void TBBlit8To16MirrorKeyedCheckerXor()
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
L_444034:
        xor dl, 1
        jne short L_44404c
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_44404c
        xor word ptr [edi], ax
L_44404c:
        dec esi
        add edi, 2
        dec ecx
        jne short L_444034
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_444034
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->16 (remap): index via 0x474200 table; colour 0 transparent; checkerboard (every other pixel); XOR onto dst; mirrored. g_tbBlit8to16M[26,27]
// FUNCTION: PINBALL 0x0044406d
extern "C" TB_NAKED void TBBlit8To16MirrorRemapKeyedCheckerXor()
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
L_44408b:
        xor dl, 1
        jne short L_4440ad
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_4440ad
        xor word ptr [edi], ax
L_4440ad:
        dec esi
        add edi, 2
        dec ecx
        jne short L_44408b
        xor dh, 1
        add edi, dword ptr [ebp + 0x1c]
        mov dl, dh
        add esi, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_44408b
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// scaled 8->16 (remap): plain copy. g_tbScale8to16[0]
// FUNCTION: PINBALL 0x004440ce
extern "C" TB_NAKED void TBScale8To16()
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
L_444139:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_444140:
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, 2
        dec ecx
        jne short L_444140
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_444139
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}
