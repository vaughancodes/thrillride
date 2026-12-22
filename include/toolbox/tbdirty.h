// TBDirty: dirty-rectangle lists drawn from a global pool of TBDirtyRect nodes.
#ifndef TOOLBOX_TBDIRTY_H
#define TOOLBOX_TBDIRTY_H

class TBBuffer;

// size 0x1c
struct TBDirtyRect {
    TBDirtyRect* next;  // +0x00
    int area;           // +0x04
    unsigned int flags; // +0x08  2 = first node of a pool allocation
    int left;           // +0x0c
    int top;            // +0x10
    int right;          // +0x14
    int bottom;         // +0x18
};

// A list head has the same shape as a node (next = first rect, area = total area,
// l/t/r/b = bounding box of all rects). Flags: 4 = Flush clips/marks the buffer,
// 8 = merge overlapping rects, 0x10 = trim new rects against existing ones, 0x20 = disabled.
class TBDirty {
public:
    static int __fastcall Init(int count);  // 0x441db0: grow the pool, returns pool size
    static void Reset();                    // 0x441e20: free the pool (all rects must be free)
    void Copy(TBDirty* src, int* clip);     // 0x441ea0
    void Add(int x, int y, int w, int h, int* clip); // 0x441f70 (clip = {x, y, w, h})
    void AddLine(int* pts, int* clip);      // 0x4422e0 (pts = {x0, y0, x1, y1})
    void Flush(TBBuffer* buf);              // 0x442490
    void Clear();                           // 0x4425c0

    TBDirtyRect* m_first;  // +0x00
    int m_area;            // +0x04
    unsigned int m_flags;  // +0x08
    int m_left;            // +0x0c
    int m_top;             // +0x10
    int m_right;           // +0x14
    int m_bottom;          // +0x18

    static int s_poolSize;           // 0x48daa0
    static TBDirtyRect* s_freeList;  // 0x48daa4
    static int s_depth;              // 0x48da9c AddLine recursion depth
};

#endif
