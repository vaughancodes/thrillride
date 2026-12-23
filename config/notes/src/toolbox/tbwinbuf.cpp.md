# Matching notes: src/toolbox/tbwinbuf.cpp

Moved out of the source (decompilation notes, not the original developers' comments).
Addresses: config/symbols.csv.

## TBWinBufferManager::~TBWinBufferManager (PINBALL 0x00439200)
- before `TBPalette TBWinBuffer::s_palette(0, false);`: TU statics: TBWinBuffer::s_palette (0x48aaa0) and the exit-time cleanup object (0x48aa99).

## TBWinBuffer::AllocateImage (PINBALL 0x00439400)
- before `HDC mdc = m_memDC;`: the DC through a local (moves the register choice of the later m_memDC loads).
