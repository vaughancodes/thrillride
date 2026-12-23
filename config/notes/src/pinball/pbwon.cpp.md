# Matching notes: src/pinball/pbwon.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## PBWonScore::PBWonScore (PINBALL 0x00430340)
- address comment removed (0x0048978c, 0x00489790): `extern int g_authDirFlags, g_contestDirFlags, g_profileDirFlags;   // 0x00489788, 0x0048978c, 0x00489790 dir-query flags`

## PBWonScores::Exchange (PINBALL 0x00430550)
- before `int PBWonScores::Exchange(const char* user, const char* pw, PBWonTable* in, PBWonTable* out)`: `int size = 4;` up front (live across the allocations) puts size in the original's stack slot (0.984 -> 0.997); the original stores the 4 only before the request loop (every later position gives size a register). Score+id are copied as one 64-bit value (m_score/m_id are the halves of a 64-bit score): that moves both loop IVs to the original's bases (+0x1c / +0x47).
- at `sc->m_extra[0x27] = 0;`: sic: the original terminates past m_extra (0x6f into the record)
