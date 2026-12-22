// Pinball's TBRect (owned by pbdrawA). Same layout/semantics as the Toolbox TBRect
// (include/toolbox/tbbutton.h): the user-declared empty dtor gives every local an EH state.
#ifndef PINBALL_TBRECT_H
#define PINBALL_TBRECT_H
#define TBRECT_DEFINED

class TBRect
{
public:
    int x, y, w, h;
    TBRect() { x = 0; y = 0; w = 0; h = 0; }
    TBRect(int ax, int ay, int aw, int ah) { x = ax; y = ay; w = aw; h = ah; }
    ~TBRect() {}
    bool Contains(int ax, int ay, int aw, int ah)
    {
        return ax >= x && ay >= y && ax + aw <= x + w && ay + ah <= y + h;
    }
};

#endif
