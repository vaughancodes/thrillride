# Matching notes: src/toolbox/tbfile.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBVolumeInit::~TBVolumeInit (PINBALL 0x00432080)
- before `struct TBVolumeInit {`: $E? calls the construct and atexit stubs; the atexit stub jumps to the out-of-line dtor.
- address comment removed (0x004897b0): `// Static guard object (0x4897b0): creates the volume lock, unmounts all volumes at exit.`

## TBVolume::Hash (PINBALL 0x00432450)
- before `int TBVolume::Hash(const char* name)`: the separator test is a `?:` whose false arm is the `:`/`|` `||` (wave 34); the plain three-way `||` swaps the hash loop's registers, three separate ifs make p + 1 the IV.
