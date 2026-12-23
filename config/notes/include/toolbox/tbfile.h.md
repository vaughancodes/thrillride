# Matching notes: include/toolbox/tbfile.h

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## (file scope)
- address comment removed (0x004898e0): `// No vtable, size 0x17c. Kept in a list sorted by descending priority (s_head 0x4898e0).`
- address comment removed (0x004320e0): `~TBVolume();                                         // 0x4320e0`
- address comment removed (0x00467728, 0x00467a84, 0x00467930): `// vtable 0x467728, size 0x1c. Derived: TBBFile (0x467a84), TBClipboard (0x467930) [toolbox2].`
- address comment removed (0x00432680): `~TBFile();                                           // 0x432680`
- address comment removed (0x0044d8b0): `virtual bool FindChunk(const char* id, int n);       // 2  0x432650 (TBBFile: 0x44d8b0)`
- address comment removed (0x0044d770): `virtual bool StartChunk(const char* id);             // 3  0x432660 (TBBFile: 0x44d770)`
- address comment removed (0x0044d800): `virtual bool EndChunk();                             // 4  0x432670 (TBBFile: 0x44d800)`
