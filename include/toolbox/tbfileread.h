#ifndef TBFILEREAD_H
#define TBFILEREAD_H
// Inline field readers for the resource loaders. Kept out of tbfile.h: defining them there changes
// how unrelated files that include tbfile.h compile (it broke TBIEditButton::SetMaxLength).
#include "toolbox/tbfile.h"

// Field readers used by the resource loaders (TBLoadAnim, TBFont::Load). Each read stays a virtual
// TBFile::Read call.
// DECOMP: the originals read every field through inline helpers like these. Code that keeps
// `int n = TBReadShort(f)` then reloads `movsx reg, word [temp]` from the inlined helper's stack
// temp instead of spilling n, which is what the retail code does; `short s; f.Get(&s, 2);` doesn't.
static inline char TBReadChar(TBFile& f) { char c; f.Get(&c, 1); return c; }
static inline unsigned char TBReadUChar(TBFile& f) { unsigned char c; f.Get(&c, 1); return c; }
static inline short TBReadShort(TBFile& f) { short v; f.Get(&v, 2); return v; }
static inline unsigned short TBReadUShort(TBFile& f) { unsigned short v; f.Get(&v, 2); return v; }
static inline unsigned int TBReadLong(TBFile& f) { unsigned int v; f.Get(&v, 4); return v; }

#endif
