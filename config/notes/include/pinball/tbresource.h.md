# Matching notes: include/pinball/tbresource.h

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## (file scope)
- before `#ifndef PINBALL_TBRESOURCE_H`: a static data member declaration bumps MSVC's $E counter, and the game TUs' static-initializer symbols ($E2.. in pbdraw, pbpalglobal, pbscore) only match without it, so the game was built against a header that did not declare it, while the Toolbox TUs' numbering needs it.
- address comment removed (0x00467720): `// 0x467720, size 0x18) minus the static list head. a static data member declaration bumps`
