# Matching notes: src/supt/crypt.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## CryptWrite (PINBALL 0x0042c350)
- before `int tail;`: ok flag first, then two returns with their own `if (buf) delete buf;` (fail first).
