// In-place vertical flip of a bitmap (the BMP reader uses it: BMP rows are stored bottom-up).
// DECOMP: hand-written MASM in the original (no C prologue patterns, no 16-byte alignment),
// reproduced as a naked function with MSVC inline asm; D_xxxxxxxx are absolute addresses.
#define TB_NAKED __declspec(naked)

extern "C" char D_0045814a[];
extern "C" char D_00458150[];
extern "C" char D_00458170[];

// TBFlipRows(bits, rowBytes, rows, pitch), cdecl: swaps row i with row rows-1-i, a dword at a
// time (rowBytes / 4 dwords per row, so a rowBytes remainder of 1..3 is left alone; the middle
// row of an odd count stays). esi = top row, edi = bottom row, ebx = row pairs left.
// FUNCTION: PINBALL 0x00458120
extern "C" TB_NAKED void TBFlipRows()
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        mov esi, dword ptr [ebp + 8]
        mov edi, esi
        mov eax, dword ptr [ebp + 0x14]
        mul dword ptr [ebp + 0x10]
        sub eax, dword ptr [ebp + 0x14]
        add edi, eax
        mov eax, dword ptr [ebp + 0xc]
        shr eax, 2
        je short L_458170
        mov ebx, dword ptr [ebp + 0x10]
        shr ebx, 1
        cmp ebx, 0
        je short L_458170
L_45814a:
        mov ecx, dword ptr [ebp + 0xc]
        shr ecx, 2
L_458150:
        mov eax, dword ptr [esi]
        mov edx, dword ptr [edi]
        mov dword ptr [esi], edx
        mov dword ptr [edi], eax
        add esi, 4
        add edi, 4
        dec ecx
        jne short L_458150
        sub edi, dword ptr [ebp + 0xc]
        sub edi, dword ptr [ebp + 0x14]
        sub esi, dword ptr [ebp + 0xc]
        add esi, dword ptr [ebp + 0x14]
        dec ebx
        jne short L_45814a
L_458170:
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave 
        ret 
    }
}
