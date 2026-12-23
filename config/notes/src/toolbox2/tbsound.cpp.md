# Matching notes: src/toolbox2/tbsound.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBSoundOpenDirect (PINBALL 0x0044abd0)
- at `|| (create = (TBDSCreate)GetProcAddress(g_tbDSoundLib, "DirectSoundCreate"), !g_tbDSoundLib)`: retests the lib, as the original

## TBSoundDeviceDirect::Play (PINBALL 0x0044b0b0)
- before `unsigned int TBSoundDeviceDirect::Play(unsigned int id, unsigned int prio, unsigned int flags, int p`: status declared before the lock (in the inner block it lands in vol's dead slot).
- before `ch->buf->SetFrequency(!freq ? 0 : freq <= 100 ? 100 : freq >= 100000 ? 100000 : freq);`: one conditional expression (0 stays 0, else clamped to 100..100000); the if-chain form puts freq in eax instead of the original's ecx.

## TBSoundDeviceDirect::Stop (PINBALL 0x0044b410)
- before `void TBSoundDeviceDirect::Stop(unsigned int id)`: the found voice `break`s to the one LeaveCriticalSection (a return inside the loop keeps ebp pushed at entry; the original shrink-wraps it).
