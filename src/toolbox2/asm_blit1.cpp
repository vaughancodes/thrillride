// Toolbox software blitters, part 1: the mirrored scaled 8->16 blitters (g_tbScale8to16M,
// 0x474178) and the plain and scaled 8->8 blitters (g_tbBlit8 0x474318, g_tbScale8 0x474398).
// TBBuffer::DrawBitmap / DrawScaled pick one from a 32-entry table indexed by mode bits:
//   1    = buffer flags & 1      colour 0 is transparent
//   2    = buffer flags & 0x100  source goes through the 256-byte remap table at 0x474200
//                               (identity by default)
//   4    = buffer flags & 0x80   only draw onto dst pixels that are still 0 (always keyed;
//                               bit 0x10 is ignored)
//   8    = buffer flags & 4      checkerboard: every other pixel, starting phase from the parity
//                               arg ((x + y) & 1) and flipped each row
//   0x10 = buffer flags & 0x200  XOR onto dst (always keyed)
// All cdecl, ebp frame, ebx/esi/edi saved; esi = src, edi = dst, ecx mostly the pixel count.
// DECOMP: hand-written MASM in the original (no C prologue patterns, no 16-byte alignment),
// reproduced as naked functions with MSVC inline asm; D_xxxxxxxx are absolute addresses.
#define TB_NAKED __declspec(naked)

extern "C" char D_004450e5[];
extern "C" char D_004450ec[];
extern "C" char D_00445190[];
extern "C" char D_00445197[];
extern "C" char D_004451aa[];
extern "C" char D_00445241[];
extern "C" char D_00445248[];
extern "C" char D_004452f6[];
extern "C" char D_004452fd[];
extern "C" char D_0044531a[];
extern "C" char D_004453b1[];
extern "C" char D_004453b8[];
extern "C" char D_004453d1[];
extern "C" char D_00445468[];
extern "C" char D_0044546f[];
extern "C" char D_00445492[];
extern "C" char D_00445535[];
extern "C" char D_00445548[];
extern "C" char D_0044555b[];
extern "C" char D_004455fe[];
extern "C" char D_00445611[];
extern "C" char D_0044562a[];
extern "C" char D_004456cd[];
extern "C" char D_004456e0[];
extern "C" char D_004456fd[];
extern "C" char D_004457a0[];
extern "C" char D_004457b3[];
extern "C" char D_004457d6[];
extern "C" char D_00445879[];
extern "C" char D_0044588c[];
extern "C" char D_004458ab[];
extern "C" char D_0044594e[];
extern "C" char D_00445961[];
extern "C" char D_0044598a[];
extern "C" char D_00445a21[];
extern "C" char D_00445a28[];
extern "C" char D_00445a3b[];
extern "C" char D_00445ad2[];
extern "C" char D_00445ad9[];
extern "C" char D_00445af6[];
extern "C" char D_00445b99[];
extern "C" char D_00445bac[];
extern "C" char D_00445bc5[];
extern "C" char D_00445c68[];
extern "C" char D_00445c7b[];
extern "C" char D_00445c9e[];
extern "C" char D_00445ced[];
extern "C" char D_00445cf5[];
extern "C" char D_00445d00[];
extern "C" char D_00445d0b[];
extern "C" char D_00445d2f[];
extern "C" char D_00445d3d[];
extern "C" char D_00445d45[];
extern "C" char D_00445d50[];
extern "C" char D_00445d5e[];
extern "C" char D_00445d85[];
extern "C" char D_00445d91[];
extern "C" char D_00445dbc[];
extern "C" char D_00445dc4[];
extern "C" char D_00445dce[];
extern "C" char D_00445dd4[];
extern "C" char D_00445ddf[];
extern "C" char D_00445deb[];
extern "C" char D_00445df6[];
extern "C" char D_00445e05[];
extern "C" char D_00445e0f[];
extern "C" char D_00445e20[];
extern "C" char D_00445e50[];
extern "C" char D_00445e57[];
extern "C" char D_00445e60[];
extern "C" char D_00445e67[];
extern "C" char D_00445e74[];
extern "C" char D_00445e7f[];
extern "C" char D_00445e86[];
extern "C" char D_00445e8f[];
extern "C" char D_00445e99[];
extern "C" char D_00445ea8[];
extern "C" char D_00445eb4[];
extern "C" char D_00445ed7[];
extern "C" char D_00445eda[];
extern "C" char D_00445ee4[];
extern "C" char D_00445f5f[];
extern "C" char D_00445f71[];
extern "C" char D_00445f87[];
extern "C" char D_00445f94[];
extern "C" char D_00445fc1[];
extern "C" char D_00445fe1[];
extern "C" char D_00445ff7[];
extern "C" char D_00446011[];
extern "C" char D_00446021[];
extern "C" char D_0044604f[];
extern "C" char D_004460df[];
extern "C" char D_004460f1[];
extern "C" char D_004460fe[];
extern "C" char D_0044610c[];
extern "C" char D_00446119[];
extern "C" char D_00446123[];
extern "C" char D_00446131[];
extern "C" char D_00446143[];
extern "C" char D_00446150[];
extern "C" char D_00446168[];
extern "C" char D_0044618c[];
extern "C" char D_004461a2[];
extern "C" char D_004461af[];
extern "C" char D_004461c1[];
extern "C" char D_004461d1[];
extern "C" char D_004461dd[];
extern "C" char D_004461eb[];
extern "C" char D_004461fd[];
extern "C" char D_0044620a[];
extern "C" char D_00446227[];
extern "C" char D_00446270[];
extern "C" char D_00446273[];
extern "C" char D_004462b4[];
extern "C" char D_004462b7[];
extern "C" char D_004462c6[];
extern "C" char D_004462fd[];
extern "C" char D_00446300[];
extern "C" char D_0044630e[];
extern "C" char D_00446345[];
extern "C" char D_00446348[];
extern "C" char D_0044635c[];
extern "C" char D_00446398[];
extern "C" char D_004463a4[];
extern "C" char D_004463ad[];
extern "C" char D_004463eb[];
extern "C" char D_004463f7[];
extern "C" char D_00446405[];
extern "C" char D_00446443[];
extern "C" char D_0044644f[];
extern "C" char D_0044645e[];
extern "C" char D_0044649c[];
extern "C" char D_004464a8[];
extern "C" char D_004464bc[];
extern "C" char D_004464fa[];
extern "C" char D_00446506[];
extern "C" char D_00446519[];
extern "C" char D_00446557[];
extern "C" char D_00446563[];
extern "C" char D_0044657c[];
extern "C" char D_004465b5[];
extern "C" char D_004465b8[];
extern "C" char D_004465c1[];
extern "C" char D_004465f8[];
extern "C" char D_004465fb[];
extern "C" char D_0044660a[];
extern "C" char D_00446646[];
extern "C" char D_00446652[];
extern "C" char D_00446660[];
extern "C" char D_0044669e[];
extern "C" char D_004466aa[];
extern "C" char D_004466be[];
extern "C" char D_00446750[];
extern "C" char D_00446757[];
extern "C" char D_00446808[];
extern "C" char D_0044680f[];
extern "C" char D_0044681e[];
extern "C" char D_004468c5[];
extern "C" char D_004468cc[];
extern "C" char D_004468da[];
extern "C" char D_00446981[];
extern "C" char D_00446988[];
extern "C" char D_0044699c[];
extern "C" char D_004469e7[];
extern "C" char D_00446a48[];
extern "C" char D_00446a58[];
extern "C" char D_00446a61[];
extern "C" char D_00446aa7[];
extern "C" char D_00446b08[];
extern "C" char D_00446b18[];
extern "C" char D_00446b26[];
extern "C" char D_00446b6c[];
extern "C" char D_00446bcd[];
extern "C" char D_00446bdd[];
extern "C" char D_00446bec[];
extern "C" char D_00446c32[];
extern "C" char D_00446c93[];
extern "C" char D_00446ca3[];
extern "C" char D_00446cb7[];
extern "C" char D_00446cfd[];
extern "C" char D_00446d5e[];
extern "C" char D_00446d6e[];
extern "C" char D_00446d81[];
extern "C" char D_00446dc7[];
extern "C" char D_00446e28[];
extern "C" char D_00446e38[];
extern "C" char D_00446e51[];
extern "C" char D_00446ef3[];
extern "C" char D_00446efa[];
extern "C" char D_00446f03[];
extern "C" char D_00446faa[];
extern "C" char D_00446fb1[];
extern "C" char D_00446fc0[];
extern "C" char D_0044700b[];
extern "C" char D_0044706c[];
extern "C" char D_0044707c[];
extern "C" char D_0044708a[];
extern "C" char D_004470d0[];
extern "C" char D_00447131[];
extern "C" char D_00447141[];
extern "C" char D_00447155[];
extern "C" char g_tbRowStepCarry8[]; // 0x00473fe0 y row step + one source row (8-bit sources)
extern "C" char g_tbRowStep8[];      // 0x00473fe4 y row step (8-bit sources)
extern "C" char g_tbRemapTable[];    // 0x00474200 256-byte index remap (draw flag 0x100)
extern "C" char g_tbScale8RowStepCarry[]; // 0x00474300 Scale8 y row step + one row
extern "C" char g_tbScale8RowStep[]; // 0x00474304 Scale8 y row step
extern "C" char g_tbScale8CopyRowStepCarry[]; // 0x00474310 Scale8 [0]/[1] y row step + one row
extern "C" char g_tbScale8CopyRowStep[]; // 0x00474314 Scale8 [0]/[1] y row step

// ---- Scaled 8->16, mirrored (g_tbScale8to16M) ----
// Args (ebp+): 8 src, 0xc src row step, 0x10/0x14 src w/h, 0x18/0x1c full src w/h, 0x20 dst,
// 0x24 dst row skip, 0x28/0x2c w/h to draw, 0x30/0x34 full dst w/h, 0x38/0x3c pixels clipped
// off left/top, 0x40 remap table (8-bit index -> 16-bit pixel), 0x44 parity.
// Steps are 32.32 fixed point: integer part = full src / full dst, fraction = remainder<<32 /
// full dst. x: edx collects the fraction, its carry steps esi one more byte (add edx / adc esi).
// y: rows * row step in 0x473fe4, one row more in 0x473fe0, picked by the y fraction carry.
// dst runs right to left (edi -= 2). ebx = remap >> 1 with bl = the source index, so [ebx*2]
// is remap[index]; this only works with the remap table on a 512-byte boundary.
// Colour key / zero tests are on the 16-bit result.
// Scaled 8->16, mirrored, opaque. g_tbScale8to16M[0]
// FUNCTION: PINBALL 0x0044507a
extern "C" TB_NAKED void TBScale8To16Mirror()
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
L_4450e5:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_4450ec:
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        sub edi, 2
        dec ecx
        jne short L_4450ec
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_4450e5
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, 0 = transparent. g_tbScale8to16M[1]
// FUNCTION: PINBALL 0x00445125
extern "C" TB_NAKED void TBScale8To16MirrorKeyed()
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
L_445190:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_445197:
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_4451aa
        mov word ptr [edi], ax
L_4451aa:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        sub edi, 2
        dec ecx
        jne short L_445197
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_445190
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, remapped through 0x474200. g_tbScale8to16M[2]
// FUNCTION: PINBALL 0x004451d6
extern "C" TB_NAKED void TBScale8To16MirrorRemap()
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
L_445241:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_445248:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        sub edi, 2
        dec ecx
        jne short L_445248
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_445241
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, remapped through 0x474200, 0 = transparent. g_tbScale8to16M[3]
// FUNCTION: PINBALL 0x0044528b
extern "C" TB_NAKED void TBScale8To16MirrorRemapKeyed()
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
L_4452f6:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_4452fd:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_44531a
        mov word ptr [edi], ax
L_44531a:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        sub edi, 2
        dec ecx
        jne short L_4452fd
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_4452f6
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, 0 = transparent, only onto dst pixels that are 0. g_tbScale8to16M[4,5,20,21]
// FUNCTION: PINBALL 0x00445346
extern "C" TB_NAKED void TBScale8To16MirrorKeyedBehind()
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
L_4453b1:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_4453b8:
        cmp word ptr [edi], 0
        jne short L_4453d1
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_4453d1
        mov word ptr [edi], ax
L_4453d1:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        sub edi, 2
        dec ecx
        jne short L_4453b8
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_4453b1
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, remapped through 0x474200, 0 = transparent, only onto dst pixels that are 0. g_tbScale8to16M[6,7,22,23]
// FUNCTION: PINBALL 0x004453fd
extern "C" TB_NAKED void TBScale8To16MirrorRemapKeyedBehind()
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
L_445468:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_44546f:
        cmp word ptr [edi], 0
        jne short L_445492
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_445492
        mov word ptr [edi], ax
L_445492:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        sub edi, 2
        dec ecx
        jne short L_44546f
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_445468
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, checkerboard (every other pixel). g_tbScale8to16M[8]
// FUNCTION: PINBALL 0x004454be
extern "C" TB_NAKED void TBScale8To16MirrorChecker()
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
L_445535:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_445548:
        xor dword ptr [ebp + 0x44], 1
        jne short L_44555b
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
L_44555b:
        sub edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_445548
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_445535
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, 0 = transparent, checkerboard (every other pixel). g_tbScale8to16M[9]
// FUNCTION: PINBALL 0x00445587
extern "C" TB_NAKED void TBScale8To16MirrorKeyedChecker()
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
L_4455fe:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_445611:
        xor dword ptr [ebp + 0x44], 1
        jne short L_44562a
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_44562a
        mov word ptr [edi], ax
L_44562a:
        sub edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_445611
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_4455fe
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, remapped through 0x474200, checkerboard (every other pixel). g_tbScale8to16M[10]
// FUNCTION: PINBALL 0x00445656
extern "C" TB_NAKED void TBScale8To16MirrorRemapChecker()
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
L_4456cd:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_4456e0:
        xor dword ptr [ebp + 0x44], 1
        jne short L_4456fd
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        mov word ptr [edi], ax
L_4456fd:
        sub edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_4456e0
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_4456cd
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, remapped through 0x474200, 0 = transparent, checkerboard (every other pixel). g_tbScale8to16M[11]
// FUNCTION: PINBALL 0x00445729
extern "C" TB_NAKED void TBScale8To16MirrorRemapKeyedChecker()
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
L_4457a0:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_4457b3:
        xor dword ptr [ebp + 0x44], 1
        jne short L_4457d6
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_4457d6
        mov word ptr [edi], ax
L_4457d6:
        sub edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_4457b3
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_4457a0
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, 0 = transparent, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbScale8to16M[12,13,28,29]
// FUNCTION: PINBALL 0x00445802
extern "C" TB_NAKED void TBScale8To16MirrorKeyedBehindChecker()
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
L_445879:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_44588c:
        xor dword ptr [ebp + 0x44], 1
        jne short L_4458ab
        cmp word ptr [edi], 0
        jne short L_4458ab
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_4458ab
        mov word ptr [edi], ax
L_4458ab:
        sub edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_44588c
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_445879
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, remapped through 0x474200, 0 = transparent, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbScale8to16M[14,15,30,31]
// FUNCTION: PINBALL 0x004458d7
extern "C" TB_NAKED void TBScale8To16MirrorRemapKeyedBehindChecker()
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
L_44594e:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_445961:
        xor dword ptr [ebp + 0x44], 1
        jne short L_44598a
        cmp word ptr [edi], 0
        jne short L_44598a
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_44598a
        mov word ptr [edi], ax
L_44598a:
        sub edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_445961
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_44594e
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, 0 = transparent, XORed onto dst. g_tbScale8to16M[16,17]
// FUNCTION: PINBALL 0x004459b6
extern "C" TB_NAKED void TBScale8To16MirrorKeyedXor()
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
L_445a21:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_445a28:
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_445a3b
        xor word ptr [edi], ax
L_445a3b:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        sub edi, 2
        dec ecx
        jne short L_445a28
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_445a21
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, remapped through 0x474200, 0 = transparent, XORed onto dst. g_tbScale8to16M[18,19]
// FUNCTION: PINBALL 0x00445a67
extern "C" TB_NAKED void TBScale8To16MirrorRemapKeyedXor()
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
L_445ad2:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_445ad9:
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_445af6
        xor word ptr [edi], ax
L_445af6:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        sub edi, 2
        dec ecx
        jne short L_445ad9
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_445ad2
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, 0 = transparent, checkerboard (every other pixel), XORed onto dst. g_tbScale8to16M[24,25]
// FUNCTION: PINBALL 0x00445b22
extern "C" TB_NAKED void TBScale8To16MirrorKeyedCheckerXor()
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
L_445b99:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_445bac:
        xor dword ptr [ebp + 0x44], 1
        jne short L_445bc5
        mov bl, byte ptr [esi]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_445bc5
        xor word ptr [edi], ax
L_445bc5:
        sub edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_445bac
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_445b99
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->16, mirrored, remapped through 0x474200, 0 = transparent, checkerboard (every other pixel), XORed onto dst. g_tbScale8to16M[26,27]
// FUNCTION: PINBALL 0x00445bf1
extern "C" TB_NAKED void TBScale8To16MirrorRemapKeyedCheckerXor()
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
L_445c68:
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [ebp + 0x28]
        xor eax, 1
        mov edx, dword ptr [ebp + 0x38]
        mov dword ptr [ebp - 0x14], eax
        push esi
        mov dword ptr [ebp + 0x44], eax
L_445c7b:
        xor dword ptr [ebp + 0x44], 1
        jne short L_445c9e
        mov bl, byte ptr [esi]
        xor eax, eax
        mov al, bl
        mov bl, byte ptr [eax + g_tbRemapTable]
        mov ax, word ptr [ebx*2]
        _emit 0x66
        _emit 0x83
        _emit 0xf8
        _emit 0x00
        je short L_445c9e
        xor word ptr [edi], ax
L_445c9e:
        sub edi, 2
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_445c7b
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbRowStep8]
        dec dword ptr [ebp + 0x2c]
        jne short L_445c68
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Not referenced by any table or call. 8->8 copy with the Blit8 args below: once dst is dword
// aligned it packs four source bytes per store; mirror & 1 reads the source backwards.
// FUNCTION: PINBALL 0x00445cd0
extern "C" TB_NAKED void TBBlit8Aligned()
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
        jne short L_445d3d
L_445ced:
        test edi, 3
        je short L_445d00
L_445cf5:
        mov al, byte ptr [esi]
        inc esi
        mov byte ptr [edi], al
        inc edi
        dec ecx
        jne short L_445ced
        jmp short L_445d2f
L_445d00:
        test ecx, 0xfffffffc
        je short L_445cf5
        sub ecx, 4
L_445d0b:
        xor eax, eax
        mov bl, byte ptr [esi + 2]
        mov al, byte ptr [esi]
        mov bh, byte ptr [esi + 3]
        mov ah, byte ptr [esi + 1]
        shl ebx, 0x10
        or eax, ebx
        add esi, 4
        mov dword ptr [edi], eax
        add edi, 4
        sub ecx, 4
        jns short L_445d0b
        add ecx, 4
        jne short L_445cf5
L_445d2f:
        add esi, dword ptr [ebp + 0x18]
        add edi, dword ptr [ebp + 0x1c]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_445ced
        jmp short L_445d91
L_445d3d:
        test edi, 3
        je short L_445d50
L_445d45:
        mov al, byte ptr [esi]
        dec esi
        mov byte ptr [edi], al
        inc edi
        dec ecx
        jne short L_445d3d
        jmp short L_445d85
L_445d50:
        test ecx, 0xfffffffc
        je short L_445d45
        sub ecx, 4
        sub esi, 3
L_445d5e:
        xor eax, eax
        mov bl, byte ptr [esi + 1]
        mov al, byte ptr [esi + 3]
        mov bh, byte ptr [esi]
        mov ah, byte ptr [esi + 2]
        shl ebx, 0x10
        or eax, ebx
        sub esi, 4
        mov dword ptr [edi], eax
        add edi, 4
        sub ecx, 4
        jns short L_445d5e
        add esi, 3
        add ecx, 4
        jne short L_445d45
L_445d85:
        add esi, dword ptr [ebp + 0x18]
        add edi, dword ptr [ebp + 0x1c]
        mov ecx, dword ptr [ebp + 0x10]
        dec edx
        jne short L_445d3d
L_445d91:
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// Not referenced either. Keyed version of the above (0 = transparent): in the dword path the
// keyed bytes are taken from the existing dst dword.
// FUNCTION: PINBALL 0x00445d98
extern "C" TB_NAKED void TBBlit8AlignedKeyed()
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
        mov edx, 1
        test dword ptr [ebp + 0x20], 1
        je short L_445dbc
        mov edx, 0xffffffff
L_445dbc:
        test edi, 3
        je short L_445dd4
L_445dc4:
        mov al, byte ptr [esi]
        add esi, edx
        cmp al, 0
        je short L_445dce
        mov byte ptr [edi], al
L_445dce:
        inc edi
        dec ecx
        jne short L_445dbc
        jmp short L_445e20
L_445dd4:
        test ecx, 0xfffffffc
        je short L_445dc4
        sub ecx, 4
L_445ddf:
        mov ebx, dword ptr [edi]
        mov al, byte ptr [esi]
        add esi, edx
        cmp al, 0
        jne short L_445deb
        mov al, bl
L_445deb:
        mov ah, byte ptr [esi]
        add esi, edx
        cmp ah, 0
        jne short L_445df6
        mov ah, bh
L_445df6:
        bswap eax
        bswap ebx
        mov ah, byte ptr [esi]
        add esi, edx
        cmp ah, 0
        jne short L_445e05
        mov ah, bh
L_445e05:
        mov al, byte ptr [esi]
        add esi, edx
        cmp al, 0
        jne short L_445e0f
        mov al, bl
L_445e0f:
        bswap eax
        mov dword ptr [edi], eax
        add edi, 4
        sub ecx, 4
        jns short L_445ddf
        add ecx, 4
        jne short L_445dc4
L_445e20:
        add esi, dword ptr [ebp + 0x18]
        add edi, dword ptr [ebp + 0x1c]
        mov ecx, dword ptr [ebp + 0x10]
        dec dword ptr [ebp + 0x14]
        jne short L_445dbc
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// ---- 8->8 (g_tbBlit8) and scaled 8->8 (g_tbScale8), interleaved ----
// Blit8 args (ebp+): 8 dst, 0xc src, 0x10 w, 0x14 h, 0x18 src skip, 0x1c dst skip, 0x20 mirror
// (bit 0: src steps -1 per pixel), 0x24 parity. Keyed variants skip source (or remapped) 0.
// Scale8 takes the scaled-blit args above with 0x40 = mirror (bit 0: dst steps -1 per pixel);
// row steps go in 0x474300/04 (0x474310/14 for entries 0 and 1).

// 8->8, opaque. g_tbBlit8[0]
// Copies a dword at a time; mirrored rows read backwards and bswap each dword.
// FUNCTION: PINBALL 0x00445e35
extern "C" TB_NAKED void TBBlit8()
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
        mov ebx, dword ptr [ebp + 0x10]
        test dword ptr [ebp + 0x20], 1
        jne short L_445e7f
L_445e50:
        mov ecx, ebx
        and ecx, 3
        je short L_445e60
L_445e57:
        mov al, byte ptr [esi]
        inc esi
        mov byte ptr [edi], al
        inc edi
        dec ecx
        jne short L_445e57
L_445e60:
        mov ecx, ebx
        shr ecx, 2
        je short L_445e74
L_445e67:
        mov eax, dword ptr [esi]
        add esi, 4
        mov dword ptr [edi], eax
        add edi, 4
        dec ecx
        jne short L_445e67
L_445e74:
        add esi, dword ptr [ebp + 0x18]
        add edi, dword ptr [ebp + 0x1c]
        dec edx
        jne short L_445e50
        jmp short L_445eb4
L_445e7f:
        mov ecx, ebx
        and ecx, 3
        je short L_445e8f
L_445e86:
        mov al, byte ptr [esi]
        dec esi
        mov byte ptr [edi], al
        inc edi
        dec ecx
        jne short L_445e86
L_445e8f:
        mov ecx, ebx
        shr ecx, 2
        je short L_445ea8
        sub esi, 3
L_445e99:
        mov eax, dword ptr [esi]
        sub esi, 4
        bswap eax
        mov dword ptr [edi], eax
        add edi, 4
        dec ecx
        jne short L_445e99
L_445ea8:
        add esi, 3
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_445e7f
L_445eb4:
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 8->8, 0 = transparent. g_tbBlit8[1]
// FUNCTION: PINBALL 0x00445eb9
extern "C" TB_NAKED void TBBlit8Keyed()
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
        mov ebx, 1
        test dword ptr [ebp + 0x20], ebx
        je short L_445ed7
        mov ebx, 0xffffffff
L_445ed7:
        mov ecx, dword ptr [ebp + 0x10]
L_445eda:
        mov al, byte ptr [esi]
        add esi, ebx
        cmp al, 0
        je short L_445ee4
        mov byte ptr [edi], al
L_445ee4:
        inc edi
        dec ecx
        jne short L_445eda
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_445ed7
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Packs four source pixels per dword store once dst is aligned (both directions).
// Scaled 8->8, opaque. g_tbScale8[0]
// FUNCTION: PINBALL 0x00445ef6
extern "C" TB_NAKED void TBScale8()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0xc
        push ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScale8CopyRowStepCarry], eax
        add dword ptr [g_tbScale8CopyRowStepCarry], ebx
        mov dword ptr [g_tbScale8CopyRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 8], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ecx, eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov ebx, eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        cmp dword ptr [ebp + 0x40], 0
        jne L_445fe1
L_445f5f:
        mov eax, dword ptr [ebp + 0x28]
        mov dword ptr [ebp - 0xc], eax
        mov edx, dword ptr [ebp + 0x38]
        push esi
        test edi, 3
        je short L_445f87
L_445f71:
        mov al, byte ptr [esi]
        add edx, ebx
        adc esi, ecx
        mov byte ptr [edi], al
        inc edi
        dec dword ptr [ebp - 0xc]
        je short L_445fc1
        test edi, 3
        jne short L_445f71
L_445f87:
        test dword ptr [ebp - 0xc], 0xfffffffc
        je short L_445f71
        sub dword ptr [ebp - 0xc], 4
L_445f94:
        mov al, byte ptr [esi]
        add edx, ebx
        adc esi, ecx
        mov ah, byte ptr [esi]
        add edx, ebx
        adc esi, ecx
        bswap eax
        mov ah, byte ptr [esi]
        add edx, ebx
        adc esi, ecx
        mov al, byte ptr [esi]
        add edx, ebx
        adc esi, ecx
        bswap eax
        mov dword ptr [edi], eax
        add edi, 4
        sub dword ptr [ebp - 0xc], 4
        jns short L_445f94
        add dword ptr [ebp - 0xc], 4
        jne short L_445f71
L_445fc1:
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov eax, dword ptr [ebp - 8]
        add eax, dword ptr [ebp - 4]
        mov dword ptr [ebp - 8], eax
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8CopyRowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_445f5f
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
L_445fe1:
        mov eax, dword ptr [ebp + 0x28]
        mov dword ptr [ebp - 0xc], eax
        mov edx, dword ptr [ebp + 0x38]
        push esi
        not edi
        test edi, 3
        not edi
        je short L_446011
L_445ff7:
        mov al, byte ptr [esi]
        add edx, ebx
        adc esi, ecx
        mov byte ptr [edi], al
        dec edi
        dec dword ptr [ebp - 0xc]
        je short L_44604f
        not edi
        test edi, 3
        not edi
        jne short L_445ff7
L_446011:
        test dword ptr [ebp - 0xc], 0xfffffffc
        je short L_445ff7
        sub edi, 3
        sub dword ptr [ebp - 0xc], 4
L_446021:
        mov al, byte ptr [esi]
        add edx, ebx
        adc esi, ecx
        mov ah, byte ptr [esi]
        add edx, ebx
        adc esi, ecx
        bswap eax
        mov ah, byte ptr [esi]
        add edx, ebx
        adc esi, ecx
        mov al, byte ptr [esi]
        add edx, ebx
        adc esi, ecx
        mov dword ptr [edi], eax
        sub edi, 4
        sub dword ptr [ebp - 0xc], 4
        jns short L_446021
        add edi, 3
        add dword ptr [ebp - 0xc], 4
        jne short L_445ff7
L_44604f:
        inc edi
        pop esi
        add edi, dword ptr [ebp + 0x24]
        dec edi
        mov eax, dword ptr [ebp - 8]
        add eax, dword ptr [ebp - 4]
        mov dword ptr [ebp - 8], eax
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8CopyRowStep]
        dec dword ptr [ebp + 0x2c]
        jne L_445fe1
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, 0 = transparent. g_tbScale8[1]
// FUNCTION: PINBALL 0x00446075
extern "C" TB_NAKED void TBScale8Keyed()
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
        mov dword ptr [g_tbScale8CopyRowStepCarry], eax
        add dword ptr [g_tbScale8CopyRowStepCarry], ebx
        mov dword ptr [g_tbScale8CopyRowStep], eax
        mov eax, 0
        pop edx
        div dword ptr [ebp + 0x34]
        mov dword ptr [ebp - 4], eax
        mul dword ptr [ebp + 0x3c]
        mov dword ptr [ebp - 0xc], eax
        mov eax, dword ptr [ebp + 0x18]
        mov edx, 0
        div dword ptr [ebp + 0x30]
        mov ecx, eax
        mov eax, 0
        div dword ptr [ebp + 0x30]
        mov dword ptr [ebp - 8], eax
        mul dword ptr [ebp + 0x38]
        mov dword ptr [ebp + 0x38], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        cmp dword ptr [ebp + 0x40], 0
        jne L_44618c
L_4460df:
        mov eax, dword ptr [ebp + 0x28]
        mov dword ptr [ebp - 0x10], eax
        mov edx, dword ptr [ebp + 0x38]
        push esi
        test edi, 3
        je short L_44610c
L_4460f1:
        mov al, byte ptr [esi]
        add edx, dword ptr [ebp - 8]
        adc esi, ecx
        cmp al, 0
        je short L_4460fe
        mov byte ptr [edi], al
L_4460fe:
        inc edi
        dec dword ptr [ebp - 0x10]
        je short L_446168
        test edi, 3
        jne short L_4460f1
L_44610c:
        test dword ptr [ebp - 0x10], 0xfffffffc
        je short L_4460f1
        sub dword ptr [ebp - 0x10], 4
L_446119:
        mov ebx, dword ptr [edi]
        mov al, byte ptr [esi]
        cmp al, 0
        jne short L_446123
        mov al, bl
L_446123:
        add edx, dword ptr [ebp - 8]
        adc esi, ecx
        mov ah, byte ptr [esi]
        cmp ah, 0
        jne short L_446131
        mov ah, bh
L_446131:
        add edx, dword ptr [ebp - 8]
        adc esi, ecx
        bswap eax
        bswap ebx
        mov ah, byte ptr [esi]
        cmp ah, 0
        jne short L_446143
        mov ah, bh
L_446143:
        add edx, dword ptr [ebp - 8]
        adc esi, ecx
        mov al, byte ptr [esi]
        cmp al, 0
        jne short L_446150
        mov al, bl
L_446150:
        add edx, dword ptr [ebp - 8]
        adc esi, ecx
        bswap eax
        mov dword ptr [edi], eax
        add edi, 4
        sub dword ptr [ebp - 0x10], 4
        jns short L_446119
        add dword ptr [ebp - 0x10], 4
        jne short L_4460f1
L_446168:
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov eax, dword ptr [ebp - 0xc]
        add eax, dword ptr [ebp - 4]
        mov dword ptr [ebp - 0xc], eax
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8CopyRowStep]
        dec dword ptr [ebp + 0x2c]
        jne L_4460df
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
L_44618c:
        mov eax, dword ptr [ebp + 0x28]
        mov dword ptr [ebp - 0x10], eax
        mov edx, dword ptr [ebp + 0x38]
        push esi
        not edi
        test edi, 3
        not edi
        je short L_4461c1
L_4461a2:
        mov al, byte ptr [esi]
        add edx, dword ptr [ebp - 8]
        adc esi, ecx
        cmp al, 0
        je short L_4461af
        mov byte ptr [edi], al
L_4461af:
        dec edi
        dec dword ptr [ebp - 0x10]
        je short L_446227
        not edi
        test edi, 3
        not edi
        jne short L_4461a2
L_4461c1:
        test dword ptr [ebp - 0x10], 0xfffffffc
        je short L_4461a2
        sub edi, 3
        sub dword ptr [ebp - 0x10], 4
L_4461d1:
        mov ebx, dword ptr [edi]
        bswap ebx
        mov al, byte ptr [esi]
        cmp al, 0
        jne short L_4461dd
        mov al, bl
L_4461dd:
        add edx, dword ptr [ebp - 8]
        adc esi, ecx
        mov ah, byte ptr [esi]
        cmp ah, 0
        jne short L_4461eb
        mov ah, bh
L_4461eb:
        add edx, dword ptr [ebp - 8]
        adc esi, ecx
        bswap eax
        bswap ebx
        mov ah, byte ptr [esi]
        cmp ah, 0
        jne short L_4461fd
        mov ah, bh
L_4461fd:
        add edx, dword ptr [ebp - 8]
        adc esi, ecx
        mov al, byte ptr [esi]
        cmp al, 0
        jne short L_44620a
        mov al, bl
L_44620a:
        add edx, dword ptr [ebp - 8]
        adc esi, ecx
        mov dword ptr [edi], eax
        sub edi, 4
        sub dword ptr [ebp - 0x10], 4
        jns short L_4461d1
        add edi, 3
        add dword ptr [ebp - 0x10], 4
        jne L_4461a2
L_446227:
        inc edi
        pop esi
        add edi, dword ptr [ebp + 0x24]
        dec edi
        mov eax, dword ptr [ebp - 0xc]
        add eax, dword ptr [ebp - 4]
        mov dword ptr [ebp - 0xc], eax
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8CopyRowStep]
        dec dword ptr [ebp + 0x2c]
        jne L_44618c
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 8->8, remapped through 0x474200. g_tbBlit8[2]
// FUNCTION: PINBALL 0x0044624d
extern "C" TB_NAKED void TBBlit8Remap()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_446270
        mov eax, 0xffffffff
L_446270:
        mov ecx, dword ptr [ebp + 0x10]
L_446273:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        mov byte ptr [edi], bl
        add esi, eax
        inc edi
        dec ecx
        jne short L_446273
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_446270
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 8->8, remapped through 0x474200, 0 = transparent. g_tbBlit8[3]
// FUNCTION: PINBALL 0x00446291
extern "C" TB_NAKED void TBBlit8RemapKeyed()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_4462b4
        mov eax, 0xffffffff
L_4462b4:
        mov ecx, dword ptr [ebp + 0x10]
L_4462b7:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_4462c6
        mov byte ptr [edi], bl
L_4462c6:
        add esi, eax
        inc edi
        dec ecx
        jne short L_4462b7
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_4462b4
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 8->8, 0 = transparent, only onto dst pixels that are 0. g_tbBlit8[4,5,20,21]
// FUNCTION: PINBALL 0x004462da
extern "C" TB_NAKED void TBBlit8KeyedBehind()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_4462fd
        mov eax, 0xffffffff
L_4462fd:
        mov ecx, dword ptr [ebp + 0x10]
L_446300:
        cmp byte ptr [edi], 0
        jne short L_44630e
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_44630e
        mov byte ptr [edi], bl
L_44630e:
        add esi, eax
        inc edi
        dec ecx
        jne short L_446300
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_4462fd
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 8->8, remapped through 0x474200, 0 = transparent, only onto dst pixels that are 0. g_tbBlit8[6,7,22,23]
// FUNCTION: PINBALL 0x00446322
extern "C" TB_NAKED void TBBlit8RemapKeyedBehind()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_446345
        mov eax, 0xffffffff
L_446345:
        mov ecx, dword ptr [ebp + 0x10]
L_446348:
        cmp byte ptr [edi], 0
        jne short L_44635c
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_44635c
        mov byte ptr [edi], bl
L_44635c:
        add esi, eax
        inc edi
        dec ecx
        jne short L_446348
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_446345
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 8->8, checkerboard (every other pixel). g_tbBlit8[8]
// FUNCTION: PINBALL 0x00446370
extern "C" TB_NAKED void TBBlit8Checker()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_446398
        mov eax, 0xffffffff
L_446398:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_4463a4:
        xor bh, 1
        jne short L_4463ad
        mov bl, byte ptr [esi]
        mov byte ptr [edi], bl
L_4463ad:
        add esi, eax
        inc edi
        dec ecx
        jne short L_4463a4
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_446398
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->8, 0 = transparent, checkerboard (every other pixel). g_tbBlit8[9]
// FUNCTION: PINBALL 0x004463c3
extern "C" TB_NAKED void TBBlit8KeyedChecker()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_4463eb
        mov eax, 0xffffffff
L_4463eb:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_4463f7:
        xor bh, 1
        jne short L_446405
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_446405
        mov byte ptr [edi], bl
L_446405:
        add esi, eax
        inc edi
        dec ecx
        jne short L_4463f7
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_4463eb
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->8, remapped through 0x474200, checkerboard (every other pixel). g_tbBlit8[10]
// FUNCTION: PINBALL 0x0044641b
extern "C" TB_NAKED void TBBlit8RemapChecker()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_446443
        mov eax, 0xffffffff
L_446443:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_44644f:
        xor bh, 1
        jne short L_44645e
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        mov byte ptr [edi], bl
L_44645e:
        add esi, eax
        inc edi
        dec ecx
        jne short L_44644f
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_446443
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->8, remapped through 0x474200, 0 = transparent, checkerboard (every other pixel). g_tbBlit8[11]
// FUNCTION: PINBALL 0x00446474
extern "C" TB_NAKED void TBBlit8RemapKeyedChecker()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_44649c
        mov eax, 0xffffffff
L_44649c:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_4464a8:
        xor bh, 1
        jne short L_4464bc
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_4464bc
        mov byte ptr [edi], bl
L_4464bc:
        add esi, eax
        inc edi
        dec ecx
        jne short L_4464a8
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_44649c
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->8, 0 = transparent, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbBlit8[12,13,28,29]
// FUNCTION: PINBALL 0x004464d2
extern "C" TB_NAKED void TBBlit8KeyedBehindChecker()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_4464fa
        mov eax, 0xffffffff
L_4464fa:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_446506:
        xor bh, 1
        jne short L_446519
        cmp byte ptr [edi], 0
        jne short L_446519
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_446519
        mov byte ptr [edi], bl
L_446519:
        add esi, eax
        inc edi
        dec ecx
        jne short L_446506
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_4464fa
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->8, remapped through 0x474200, 0 = transparent, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbBlit8[14,15,30,31]
// FUNCTION: PINBALL 0x0044652f
extern "C" TB_NAKED void TBBlit8RemapKeyedBehindChecker()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_446557
        mov eax, 0xffffffff
L_446557:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_446563:
        xor bh, 1
        jne short L_44657c
        cmp byte ptr [edi], 0
        jne short L_44657c
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_44657c
        mov byte ptr [edi], bl
L_44657c:
        add esi, eax
        inc edi
        dec ecx
        jne short L_446563
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_446557
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->8, 0 = transparent, XORed onto dst. g_tbBlit8[16,17]
// FUNCTION: PINBALL 0x00446592
extern "C" TB_NAKED void TBBlit8KeyedXor()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_4465b5
        mov eax, 0xffffffff
L_4465b5:
        mov ecx, dword ptr [ebp + 0x10]
L_4465b8:
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_4465c1
        xor byte ptr [edi], bl
L_4465c1:
        add esi, eax
        inc edi
        dec ecx
        jne short L_4465b8
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_4465b5
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 8->8, remapped through 0x474200, 0 = transparent, XORed onto dst. g_tbBlit8[18,19]
// FUNCTION: PINBALL 0x004465d5
extern "C" TB_NAKED void TBBlit8RemapKeyedXor()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_4465f8
        mov eax, 0xffffffff
L_4465f8:
        mov ecx, dword ptr [ebp + 0x10]
L_4465fb:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_44660a
        xor byte ptr [edi], bl
L_44660a:
        add esi, eax
        inc edi
        dec ecx
        jne short L_4465fb
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_4465f8
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// 8->8, 0 = transparent, checkerboard (every other pixel), XORed onto dst. g_tbBlit8[24,25]
// FUNCTION: PINBALL 0x0044661e
extern "C" TB_NAKED void TBBlit8KeyedCheckerXor()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_446646
        mov eax, 0xffffffff
L_446646:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_446652:
        xor bh, 1
        jne short L_446660
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_446660
        xor byte ptr [edi], bl
L_446660:
        add esi, eax
        inc edi
        dec ecx
        jne short L_446652
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_446646
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// 8->8, remapped through 0x474200, 0 = transparent, checkerboard (every other pixel), XORed onto dst. g_tbBlit8[26,27]
// FUNCTION: PINBALL 0x00446676
extern "C" TB_NAKED void TBBlit8RemapKeyedCheckerXor()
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
        mov eax, 1
        test dword ptr [ebp + 0x20], eax
        je short L_44669e
        mov eax, 0xffffffff
L_44669e:
        xor dword ptr [ebp + 0x24], 1
        mov ebx, dword ptr [ebp + 0x24]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x10]
L_4466aa:
        xor bh, 1
        jne short L_4466be
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_4466be
        xor byte ptr [edi], bl
L_4466be:
        add esi, eax
        inc edi
        dec ecx
        jne short L_4466aa
        add edi, dword ptr [ebp + 0x1c]
        add esi, dword ptr [ebp + 0x18]
        dec edx
        jne short L_44669e
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, remapped through 0x474200. g_tbScale8[2]
// FUNCTION: PINBALL 0x004466d4
extern "C" TB_NAKED void TBScale8Remap()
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
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, 0
        mov dword ptr [ebp - 0x10], ebx
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x40], eax
        je short L_446750
        mov eax, 0xffffffff
L_446750:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_446757:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        mov byte ptr [edi], bl
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, eax
        dec ecx
        jne short L_446757
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_446750
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, remapped through 0x474200, 0 = transparent. g_tbScale8[3]
// FUNCTION: PINBALL 0x0044678c
extern "C" TB_NAKED void TBScale8RemapKeyed()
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
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, 0
        mov dword ptr [ebp - 0x10], ebx
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x40], eax
        je short L_446808
        mov eax, 0xffffffff
L_446808:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_44680f:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_44681e
        mov byte ptr [edi], bl
L_44681e:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, eax
        dec ecx
        jne short L_44680f
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_446808
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, 0 = transparent, only onto dst pixels that are 0. g_tbScale8[4,5,20,21]
// FUNCTION: PINBALL 0x00446849
extern "C" TB_NAKED void TBScale8KeyedBehind()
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
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, 0
        mov dword ptr [ebp - 0x10], ebx
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x40], eax
        je short L_4468c5
        mov eax, 0xffffffff
L_4468c5:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_4468cc:
        cmp byte ptr [edi], 0
        jne short L_4468da
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_4468da
        mov byte ptr [edi], bl
L_4468da:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, eax
        dec ecx
        jne short L_4468cc
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_4468c5
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, remapped through 0x474200, 0 = transparent, only onto dst pixels that are 0. g_tbScale8[6,7,22,23]
// FUNCTION: PINBALL 0x00446905
extern "C" TB_NAKED void TBScale8RemapKeyedBehind()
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
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, 0
        mov dword ptr [ebp - 0x10], ebx
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x40], eax
        je short L_446981
        mov eax, 0xffffffff
L_446981:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_446988:
        cmp byte ptr [edi], 0
        jne short L_44699c
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_44699c
        mov byte ptr [edi], bl
L_44699c:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, eax
        dec ecx
        jne short L_446988
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_446981
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, checkerboard (every other pixel). g_tbScale8[8]
// FUNCTION: PINBALL 0x004469c7
extern "C" TB_NAKED void TBScale8Checker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_4469e7
        mov dword ptr [ebp - 0x10], 0xffffffff
L_4469e7:
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, ebx
L_446a48:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_446a58:
        xor bh, 1
        jne short L_446a61
        mov bl, byte ptr [esi]
        mov byte ptr [edi], bl
L_446a61:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_446a58
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_446a48
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, 0 = transparent, checkerboard (every other pixel). g_tbScale8[9]
// FUNCTION: PINBALL 0x00446a87
extern "C" TB_NAKED void TBScale8KeyedChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_446aa7
        mov dword ptr [ebp - 0x10], 0xffffffff
L_446aa7:
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, ebx
L_446b08:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_446b18:
        xor bh, 1
        jne short L_446b26
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_446b26
        mov byte ptr [edi], bl
L_446b26:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_446b18
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_446b08
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, remapped through 0x474200, checkerboard (every other pixel). g_tbScale8[10]
// FUNCTION: PINBALL 0x00446b4c
extern "C" TB_NAKED void TBScale8RemapChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_446b6c
        mov dword ptr [ebp - 0x10], 0xffffffff
L_446b6c:
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, ebx
L_446bcd:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_446bdd:
        xor bh, 1
        jne short L_446bec
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        mov byte ptr [edi], bl
L_446bec:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_446bdd
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_446bcd
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, remapped through 0x474200, 0 = transparent, checkerboard (every other pixel). g_tbScale8[11]
// FUNCTION: PINBALL 0x00446c12
extern "C" TB_NAKED void TBScale8RemapKeyedChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_446c32
        mov dword ptr [ebp - 0x10], 0xffffffff
L_446c32:
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, ebx
L_446c93:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_446ca3:
        xor bh, 1
        jne short L_446cb7
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_446cb7
        mov byte ptr [edi], bl
L_446cb7:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_446ca3
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_446c93
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, 0 = transparent, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbScale8[12,13,28,29]
// FUNCTION: PINBALL 0x00446cdd
extern "C" TB_NAKED void TBScale8KeyedBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_446cfd
        mov dword ptr [ebp - 0x10], 0xffffffff
L_446cfd:
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, ebx
L_446d5e:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_446d6e:
        xor bh, 1
        jne short L_446d81
        cmp byte ptr [edi], 0
        jne short L_446d81
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_446d81
        mov byte ptr [edi], bl
L_446d81:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_446d6e
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_446d5e
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, remapped through 0x474200, 0 = transparent, only onto dst pixels that are 0, checkerboard (every other pixel). g_tbScale8[14,15,30,31]
// FUNCTION: PINBALL 0x00446da7
extern "C" TB_NAKED void TBScale8RemapKeyedBehindChecker()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_446dc7
        mov dword ptr [ebp - 0x10], 0xffffffff
L_446dc7:
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, ebx
L_446e28:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_446e38:
        xor bh, 1
        jne short L_446e51
        cmp byte ptr [edi], 0
        jne short L_446e51
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_446e51
        mov byte ptr [edi], bl
L_446e51:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_446e38
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_446e28
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, 0 = transparent, XORed onto dst. g_tbScale8[16,17]
// FUNCTION: PINBALL 0x00446e77
extern "C" TB_NAKED void TBScale8KeyedXor()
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
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, 0
        mov dword ptr [ebp - 0x10], ebx
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x40], eax
        je short L_446ef3
        mov eax, 0xffffffff
L_446ef3:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_446efa:
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_446f03
        xor byte ptr [edi], bl
L_446f03:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, eax
        dec ecx
        jne short L_446efa
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_446ef3
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, remapped through 0x474200, 0 = transparent, XORed onto dst. g_tbScale8[18,19]
// FUNCTION: PINBALL 0x00446f2e
extern "C" TB_NAKED void TBScale8RemapKeyedXor()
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
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, 0
        mov dword ptr [ebp - 0x10], ebx
        mov ebx, 0
        mov eax, 1
        test dword ptr [ebp + 0x40], eax
        je short L_446faa
        mov eax, 0xffffffff
L_446faa:
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_446fb1:
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_446fc0
        xor byte ptr [edi], bl
L_446fc0:
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        add edi, eax
        dec ecx
        jne short L_446fb1
        pop esi
        add edi, dword ptr [ebp + 0x24]
        mov ecx, dword ptr [ebp - 0x10]
        add ecx, dword ptr [ebp - 8]
        mov dword ptr [ebp - 0x10], ecx
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_446faa
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, 0 = transparent, checkerboard (every other pixel), XORed onto dst. g_tbScale8[24,25]
// FUNCTION: PINBALL 0x00446feb
extern "C" TB_NAKED void TBScale8KeyedCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_44700b
        mov dword ptr [ebp - 0x10], 0xffffffff
L_44700b:
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, ebx
L_44706c:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_44707c:
        xor bh, 1
        jne short L_44708a
        mov bl, byte ptr [esi]
        cmp bl, 0
        je short L_44708a
        xor byte ptr [edi], bl
L_44708a:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_44707c
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_44706c
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}

// Scaled 8->8, remapped through 0x474200, 0 = transparent, checkerboard (every other pixel), XORed onto dst. g_tbScale8[26,27]
// FUNCTION: PINBALL 0x004470b0
extern "C" TB_NAKED void TBScale8RemapKeyedCheckerXor()
{
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x10
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x10], 1
        test dword ptr [ebp + 0x40], 1
        je short L_4470d0
        mov dword ptr [ebp - 0x10], 0xffffffff
L_4470d0:
        and dword ptr [ebp + 0x44], 1
        xor dword ptr [ebp + 0x44], 1
        mov eax, dword ptr [ebp + 0x1c]
        mov edx, 0
        div dword ptr [ebp + 0x34]
        mov ebx, dword ptr [ebp + 0xc]
        push edx
        mul ebx
        mov dword ptr [g_tbScale8RowStepCarry], eax
        add dword ptr [g_tbScale8RowStepCarry], ebx
        mov dword ptr [g_tbScale8RowStep], eax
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
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0x20]
        mov eax, ebx
L_447131:
        xor dword ptr [ebp + 0x44], 1
        mov ebx, dword ptr [ebp + 0x44]
        mov bh, bl
        mov ecx, dword ptr [ebp + 0x28]
        mov edx, dword ptr [ebp + 0x38]
        push esi
L_447141:
        xor bh, 1
        jne short L_447155
        mov bl, byte ptr [esi]
        mov bl, byte ptr [ebx + g_tbRemapTable]
        cmp bl, 0
        je short L_447155
        xor byte ptr [edi], bl
L_447155:
        add edi, dword ptr [ebp - 0x10]
        add edx, dword ptr [ebp - 4]
        adc esi, dword ptr [ebp - 0xc]
        dec ecx
        jne short L_447141
        pop esi
        add edi, dword ptr [ebp + 0x24]
        add eax, dword ptr [ebp - 8]
        sbb edx, edx
        add esi, dword ptr [edx*4 + g_tbScale8RowStep]
        dec dword ptr [ebp + 0x2c]
        jne short L_447131
        pop edi
        pop esi
        pop ebx
        leave 
        ret 
    }
}
