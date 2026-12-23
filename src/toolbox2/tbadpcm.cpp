// IMA-style ADPCM block decoder (hand-written MASM in the original: ebp frame, no alignment).
// Same style as asm_adpcm.cpp's encoder (0x456fb3, owned by toolbox2asm). Parameter: a decoder
// state block (+0 src, +4 dst, +0x10 nibble index, +0x14 predictor, +0x18 diff, +0x1c byte,
// +0x1e code, +0x20 step, +0x22 step index, +0x24 bits) and a sample count.
// Output is 16-bit signed when bits == 16, else 8-bit unsigned (top byte of the sample ^ 0x80).
// The count is in output bytes (halved for 16-bit). Nibbles: even index reads a new source byte
// and uses its low nibble, odd index uses the high nibble of the saved byte. Returns the count.
#define TB_NAKED __declspec(naked)

extern "C" char g_tbAdpcmIndexTable[]; // 0x00474bb0 index adjust table (short[16])
extern "C" char g_tbAdpcmStepTable[]; // 0x00474bd0 step table (short[89])
extern "C" char g_tbAdpcmCount[];    // 0x00474c82 loop counter
extern "C" char g_tbAdpcmBytes[];    // 0x00474c86 saved count (returned in eax)

// FUNCTION: PINBALL 0x00456e90
extern "C" TB_NAKED void TBAdpcmDecodeBlock()
{
    __asm {
        push ebp
        mov ebp, esp
        push esi
        push edi
        push ebx
        push ecx
        push edx
        mov ebx, dword ptr [ebp + 8]
        mov eax, dword ptr [ebp + 0xc]
        mov dword ptr [g_tbAdpcmBytes], eax
        cmp word ptr [ebx + 0x24], 0x10
        jne L1
        shr eax, 1
    L1:
        mov dword ptr [g_tbAdpcmCount], eax
        mov esi, dword ptr [ebx]
        mov edi, dword ptr [ebx + 4]
    Lloop:
        test dword ptr [ebx + 0x10], 1
        je Llow
        movzx eax, word ptr [ebx + 0x1c]
        shr eax, 4
        and eax, 0xf
        mov word ptr [ebx + 0x1e], ax
        jmp Lcode
    Llow:
        xor eax, eax
        mov al, byte ptr [esi]
        mov word ptr [ebx + 0x1c], ax
        inc esi
        and eax, 0xf
        mov word ptr [ebx + 0x1e], ax
    Lcode:
        mov dword ptr [ebx + 0x18], 0
        movzx ecx, word ptr [ebx + 0x20]
        test eax, 4
        je L4
        add dword ptr [ebx + 0x18], ecx
    L4:
        test eax, 2
        je L2
        mov edx, ecx
        shr edx, 1
        add dword ptr [ebx + 0x18], edx
    L2:
        test eax, 1
        je L0
        mov edx, ecx
        shr edx, 2
        add dword ptr [ebx + 0x18], edx
    L0:
        mov edx, ecx
        shr edx, 3
        add dword ptr [ebx + 0x18], edx
        test eax, 8
        je Lpos
        neg dword ptr [ebx + 0x18]
    Lpos:
        mov eax, dword ptr [ebx + 0x14]
        add eax, dword ptr [ebx + 0x18]
        cmp eax, 0x7fff                 // clamp predictor to signed 16 bits
        jl Lhi
        mov eax, 0x7fff
    Lhi:
        cmp eax, 0xffff8000
        jg Llo
        mov eax, 0xffff8000
    Llo:
        mov dword ptr [ebx + 0x14], eax
        cmp word ptr [ebx + 0x24], 0x10
        jne L8bit
        stosw
        jmp Lstep
    L8bit:
        xor ah, 0x80
        mov al, ah
        stosb
    Lstep:
        movzx ecx, word ptr [ebx + 0x1e]
        movzx eax, word ptr [ecx*2 + g_tbAdpcmIndexTable]
        add word ptr [ebx + 0x22], ax
        cmp word ptr [ebx + 0x22], 0x8000   // step index went negative -> 0, cap at 88
        jb Lnoneg
        mov word ptr [ebx + 0x22], 0
        jmp Lidx
    Lnoneg:
        cmp word ptr [ebx + 0x22], 0x58
        jbe Lidx
        mov word ptr [ebx + 0x22], 0x58
    Lidx:
        movzx ecx, word ptr [ebx + 0x22]
        movzx eax, word ptr [ecx*2 + g_tbAdpcmStepTable]
        add dword ptr [ebx + 0x10], 1
        mov word ptr [ebx + 0x20], ax
        dec dword ptr [g_tbAdpcmCount]
        jne Lloop
        mov dword ptr [ebx], esi
        mov dword ptr [ebx + 4], edi
        mov eax, dword ptr [g_tbAdpcmBytes]
        pop edx
        pop ecx
        pop ebx
        pop edi
        pop esi
        leave
        ret
    }
}
