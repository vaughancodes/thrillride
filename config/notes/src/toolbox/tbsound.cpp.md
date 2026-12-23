# Matching notes: src/toolbox/tbsound.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBSound_Stop (PINBALL 0x00441210)
- at `d->Stop(d->m_base);`: passes the device's base id, not -1

## TBSoundDevice::Close
- before `void TBSoundDevice::Close() {}`: base-class no-op virtuals (most ICF-folded with identical bodies elsewhere).
