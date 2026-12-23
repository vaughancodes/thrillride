// IMA ADPCM encoder for the sound code (the decoder is TBAdpcmDecodeBlock in tbadpcm.cpp; both
// share the TBSoundDecoder state block, see include/toolbox2/tbsound.h).
// DECOMP: hand-written MASM in the original (no C prologue patterns, no 16-byte alignment),
// reproduced as a naked function with MSVC inline asm; D_xxxxxxxx are absolute addresses.
#define TB_NAKED __declspec(naked)

extern "C" char D_00456fcf[];
extern "C" char D_00456fd9[];
extern "C" char D_00456fe8[];
extern "C" char D_00456ff3[];
extern "C" char D_00457005[];
extern "C" char D_0045701d[];
extern "C" char D_0045702f[];
extern "C" char D_00457052[];
extern "C" char D_00457060[];
extern "C" char D_00457079[];
extern "C" char D_00457087[];
extern "C" char D_00457096[];
extern "C" char D_004570a8[];
extern "C" char D_004570ba[];
extern "C" char D_004570c6[];
extern "C" char D_004570e9[];
extern "C" char D_004570f6[];
extern "C" char g_tbAdpcmIndexTable[]; // 0x00474bb0 step index adjust per code (short[16]: -1,-1,-1,-1,2,4,6,8 x2)
extern "C" char g_tbAdpcmStepTable[]; // 0x00474bd0 IMA step table (short[89], 7, 8, 9, ...)
extern "C" char g_tbAdpcmCount[];    // 0x00474c82 samples left
extern "C" char g_tbAdpcmBytes[];    // 0x00474c86 byte count as passed in
extern "C" char g_tbAdpcmTestStep[]; // 0x00474c8c step being tested in the code loop

// TBAdpcmEncodeBlock(state, bytes), cdecl. Encodes bytes of PCM from state->src (+0) into 4-bit
// codes at state->dst (+4). Input is 16-bit signed when state->bits (+0x24) is 16 (bytes is
// halved to a sample count), else 8-bit unsigned (moved to the top byte and ^0x80). Two codes
// per output byte, first one in the low nibble (+0x10 counts samples, +0x1c holds the pending
// nibble). Predictor at +0x14 is clamped to 16 bits, step index at +0x22 to 0..88. src/dst are
// written back; returns bytes / 4 (the output size for 16-bit input). No call or pointer to it
// was found in Pinball.exe.
// FUNCTION: PINBALL 0x00456fb3
extern "C" TB_NAKED void TBAdpcmEncodeBlock()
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
        jne short L_456fcf
        shr eax, 1
L_456fcf:
        mov dword ptr [g_tbAdpcmCount], eax
        mov esi, dword ptr [ebx]
        mov edi, dword ptr [ebx + 4]
L_456fd9:
        cmp word ptr [ebx + 0x24], 0x10
        jne short L_456fe8
        movsx eax, word ptr [esi]
        add esi, 2
        jmp short L_456ff3
L_456fe8:
        mov ah, byte ptr [esi]
        inc esi
        xor al, al
        xor ah, 0x80
        movsx eax, ax
L_456ff3:
        movsx ecx, word ptr [ebx + 0x14]
        sub eax, ecx
        xor ecx, ecx
        cmp eax, 0
        jge short L_457005
        neg eax
        or ecx, 8
L_457005:
        mov word ptr [ebx + 0x1e], cx
        movsx ecx, word ptr [ebx + 0x20]
        mov dword ptr [g_tbAdpcmTestStep], ecx
        mov edx, 4
        mov ecx, 3
L_45701d:
        cmp eax, dword ptr [g_tbAdpcmTestStep]
        jl short L_45702f
        or word ptr [ebx + 0x1e], dx
        sub eax, dword ptr [g_tbAdpcmTestStep]
L_45702f:
        shr dword ptr [g_tbAdpcmTestStep], 1
        shr edx, 1
        loop L_45701d
        mov dword ptr [ebx + 0x18], eax
        test dword ptr [ebx + 0x10], 1
        jne short L_457052
        movzx eax, word ptr [ebx + 0x1e]
        and eax, 0xf
        mov word ptr [ebx + 0x1c], ax
        jmp short L_457060
L_457052:
        movzx eax, word ptr [ebx + 0x1e]
        shl eax, 4
        or ax, word ptr [ebx + 0x1c]
        mov byte ptr [edi], al
        inc edi
L_457060:
        mov dword ptr [ebx + 0x18], 0
        movzx ecx, word ptr [ebx + 0x20]
        movzx eax, word ptr [ebx + 0x1e]
        test eax, 4
        je short L_457079
        add dword ptr [ebx + 0x18], ecx
L_457079:
        test eax, 2
        je short L_457087
        mov edx, ecx
        shr edx, 1
        add dword ptr [ebx + 0x18], edx
L_457087:
        test eax, 1
        je short L_457096
        mov edx, ecx
        shr edx, 2
        add dword ptr [ebx + 0x18], edx
L_457096:
        mov edx, ecx
        shr edx, 3
        add dword ptr [ebx + 0x18], edx
        test eax, 8
        je short L_4570a8
        neg dword ptr [ebx + 0x18]
L_4570a8:
        mov eax, dword ptr [ebx + 0x14]
        add eax, dword ptr [ebx + 0x18]
        cmp eax, 0x7fff
        jl short L_4570ba
        mov eax, 0x7fff
L_4570ba:
        cmp eax, 0xffff8000
        jg short L_4570c6
        mov eax, 0xffff8000
L_4570c6:
        mov dword ptr [ebx + 0x14], eax
        movzx ecx, word ptr [ebx + 0x1e]
        movzx eax, word ptr [ecx*2 + g_tbAdpcmIndexTable]
        add word ptr [ebx + 0x22], ax
        cmp word ptr [ebx + 0x22], 0x8000
        jb short L_4570e9
        mov word ptr [ebx + 0x22], 0
        jmp short L_4570f6
L_4570e9:
        cmp word ptr [ebx + 0x22], 0x58
        jbe short L_4570f6
        mov word ptr [ebx + 0x22], 0x58
L_4570f6:
        movzx ecx, word ptr [ebx + 0x22]
        movzx eax, word ptr [ecx*2 + g_tbAdpcmStepTable]
        add dword ptr [ebx + 0x10], 1
        mov word ptr [ebx + 0x20], ax
        dec dword ptr [g_tbAdpcmCount]
        jne L_456fd9
        mov dword ptr [ebx], esi
        mov dword ptr [ebx + 4], edi
        mov eax, dword ptr [g_tbAdpcmBytes]
        shr eax, 2
        pop edx
        pop ecx
        pop ebx
        pop edi
        pop esi
        leave 
        ret 
    }
}
