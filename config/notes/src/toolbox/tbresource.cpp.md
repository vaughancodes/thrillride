# Matching notes: src/toolbox/tbresource.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## (file scope)
- before `struct TBResRecord { int f[6]; };`: a file-static TBArray of 24-byte records (block size 5) follows the TBResource code; its users are not identified yet. $E5 calls the constructor thunk $E2 and registers the destructor thunk $E3 via atexit ($E4).
