// TBDirty: dirty-rectangle tracking for buffers. Rect nodes come from one global free list that
// grows in chunks (TBDirty::Init); a list can merge or trim overlapping rects as they are added,
// and Flush pushes every rect of a buffer to the screen.
#include "toolbox/tbwinbuf.h"
#include "toolbox/tbstring.h"
#include "toolbox/tbextern.h"

int TBDirty::s_poolSize;
TBDirtyRect* TBDirty::s_freeList;

// FUNCTION: PINBALL 0x00441db0
int __fastcall TBDirty::Init(int count)
{
    if (count < 0)
        return 0;
    if (count) {
        TBDirtyRect* r = (TBDirtyRect*)TBMemAlloc(count * sizeof(TBDirtyRect), 1);
        if (!r) {
            TBError("TBDirty::Init()\nUnable to allocate %d dirty rectangles.", count);
            return 0;
        }
        r->flags = 2;   // marks the chunk start so Reset knows which pointers to free
        s_poolSize += count;
        while (count--) {
            r->next = s_freeList;
            s_freeList = r;
            r++;
        }
    }
    return s_poolSize;
}

// Free all pool chunks. Refuses (with an error) while any rect is still on a list.
// FUNCTION: PINBALL 0x00441e20
void TBDirty::Reset()
{
    TBDirtyRect* r;
    int n = 0;
    for (r = s_freeList; r; r = r->next)
        n++;
    if (n != s_poolSize) {
        TBError("TBDirty::Reset()\nUnable to free the unused dirty rectangles.  There are still %d rectangles in use.",
                s_poolSize - n);
        return;
    }
    TBDirtyRect* prev = 0;
    for (r = s_freeList; r; r = r->next) {
        if (r->flags & 2)
            prev = r;
        else if (!prev)
            s_freeList = r->next;
        else
            prev->next = r->next;
    }
    r = s_freeList;
    while (r) {
        TBDirtyRect* next = r->next;
        TBMemFree(r);
        r = next;
    }
}

// Add src's rects to this list. If this list is empty, the head and nodes are copied 1:1 instead
// (the head has the same layout as a node, hence the casts).
// FUNCTION: PINBALL 0x00441ea0
void TBDirty::Copy(TBDirty* src, int* clip)
{
    if (!src)
        return;
    if (m_first) {
        for (TBDirtyRect* r = src->m_first; r; r = r->next)
            Add(r->left, r->top, r->right - r->left, r->bottom - r->top, clip);
    } else {
        TBDirtyRect* d = (TBDirtyRect*)this;
        TBDirtyRect* s = (TBDirtyRect*)src;
        while (1) {
            if (!d)
                return;
            d->left = s->left;
            d->right = s->right;
            d->top = s->top;
            d->bottom = s->bottom;
            d->area = s->area;
            d->next = 0;
            m_area += s->area;
            if (s->next && (s_freeList || Init(585))) {   // pool grows by 585 * 0x1c = ~16 KB
                d->next = s_freeList;
                s_freeList = s_freeList->next;
            }
            s = s->next;
            d = d->next;
            if (!s)
                break;
        }
    }
}

// Add rect x,y,w,h (clipped to clip = {x, y, w, h}). Flag 0x10 trims it against rects it
// overlaps along one edge (and drops it if it ends up empty); flag 8 merges it with any rect when
// the union is at most 20 pixels bigger than the two areas. Merging restarts the scan.
// DECOMP: the scan is a `while (cur != end)` with end = 0 at entry (MSVC rotates it; a do-while
// inside `if (cur)` puts the free-and-return blocks before the bounds update instead of after).
// FUNCTION: PINBALL 0x00441f70
void TBDirty::Add(int x, int y, int w, int h, int* clip)
{
    if (m_flags & 0x20)
        return;
    if (clip) {
        if (x < clip[0]) {
            w += x - clip[0];
            x = clip[0];
        }
        if (y < clip[1]) {
            h += y - clip[1];
            y = clip[1];
        }
        if (x + w > clip[0] + clip[2])
            w = clip[0] + clip[2] - x;
        if (y + h > clip[1] + clip[3])
            h = clip[1] + clip[3] - y;
    }
    if (w <= 0 || h <= 0)
        return;
    if (!s_freeList && !Init(1170))   // ~32 KB
        return;
    TBDirtyRect* r = s_freeList;
    s_freeList = r->next;
    r->left = x;
    r->top = y;
    r->right = x + w;
    r->next = 0;
    r->bottom = y + h;
    r->area = w * h;
    if (m_flags & 0x18) {
        TBDirtyRect* prev = 0;
        TBDirtyRect* stop = 0;
        TBDirtyRect* cur = m_first;
        {
            TBDirtyRect* next;
            TBDirtyRect* end = 0;
            while (cur != end) {
                end = stop;
                next = cur->next;
                if (m_flags & 0x10) {
                    if (r->left < cur->left || r->right > cur->right) {
                        if (r->top >= cur->top && r->bottom <= cur->bottom) {
                            if (r->left >= cur->left && r->left < cur->right && r->right >= cur->right)
                                r->left = cur->right;
                            else if (r->left < cur->left && r->right > cur->left && r->right <= cur->right)
                                r->right = cur->left;
                            else
                                goto merge;
                        } else
                            goto merge;
                    } else {
                        if (r->top >= cur->top && r->top < cur->bottom && r->bottom >= cur->bottom)
                            r->top = cur->bottom;
                        else if (r->top < cur->top && r->bottom > cur->top && r->bottom <= cur->bottom)
                            r->bottom = cur->top;
                        else
                            goto merge;
                    }
                    if (r->left >= r->right || r->top >= r->bottom) {
                        r->next = s_freeList;
                        s_freeList = r;
                        return;
                    }
                    r->area = (r->bottom - r->top) * (r->right - r->left);
                }
merge:
                if (m_flags & 8) {
                    unsigned int sum = r->area + cur->area;
                    int l = cur->left < r->left ? cur->left : r->left;
                    int rr = cur->right > r->right ? cur->right : r->right;
                    int t = cur->top < r->top ? cur->top : r->top;
                    int b = cur->bottom > r->bottom ? cur->bottom : r->bottom;
                    unsigned int area = (b - t) * (rr - l);
                    if (area <= sum + 20) {
                        r->left = l;
                        r->right = rr;
                        r->top = t;
                        r->bottom = b;
                        r->area = area;
                        m_area -= cur->area;
                        if (r->left >= r->right || r->top >= r->bottom) {
                            TBError("TBDirty::Add()\nInternal error; created an invalid dirty rectangle.");
                            r->next = s_freeList;
                            s_freeList = r;
                            return;
                        }
                        if (prev)
                            prev->next = next;
                        else
                            m_first = next;
                        end = prev;
                        cur->next = s_freeList;
                        s_freeList = cur;
                        cur = prev;
                        stop = next;
                    }
                }
                prev = cur;
                if (!next) {
                    if (!end)
                        break;
                    cur = m_first;
                    prev = 0;
                } else
                    cur = next;
            }
        }
    }
    if (!m_right || m_left > r->left)
        m_left = r->left;
    if (m_right < r->right)
        m_right = r->right;
    if (!m_bottom || m_top > r->top)
        m_top = r->top;
    if (m_bottom < r->bottom)
        m_bottom = r->bottom;
    m_area += r->area;
    r->next = m_first;
    m_first = r;
}

int TBDirty::s_depth;

// Adds the bounding box of a line (plus a 1-pixel border on the thin side); long diagonal
// lines are split recursively (up to 2 levels) into smaller boxes.
// FUNCTION: PINBALL 0x004422e0
void TBDirty::AddLine(int* pts, int* clip)
{
    if (m_flags & 0x20)
        return;
    // DECOMP: the box is two point structs (lo.x stays in a stack slot, the rest go to registers).
    // As 8-byte locals, lo shares its slot with the 8-byte end point e below; one 16-byte box
    // shared r[4]'s slot instead (stack slots are shared between same-sized locals).
    struct Pt { int x, y; } lo, hi;
    if (pts[0] < pts[2]) {
        lo.x = pts[0];
        hi.x = pts[2];
    } else {
        lo.x = pts[2];
        hi.x = pts[0];
    }
    if (pts[1] < pts[3]) {
        lo.y = pts[1];
        hi.y = pts[3];
    } else {
        lo.y = pts[3];
        hi.y = pts[1];
    }
    int wide = hi.x - lo.x < hi.y - lo.y;
    int tall = !wide;
    lo.x -= wide;
    hi.x += wide;
    lo.y -= tall;
    hi.y += tall;
    int w = hi.x - lo.x + 1;
    int h = hi.y - lo.y + 1;
    if (w > 16 && h > 16 && s_depth < 2) {
        s_depth++;
        // DECOMP: the end points are struct locals (slot order) and the third box is computed
        // in place into a and the midpoint before the stores.
        Pt a, e;
        a.x = pts[0];
        a.y = pts[1];
        e.x = pts[2];
        e.y = pts[3];
        // DECOMP: the midpoint is read through reference locals: with them the quarter points
        // `mx += ..` / `my += ..` are computed in place in mx/my's registers as in the original
        // (plain ints give the sums fresh scratch registers, 0.957 -> 0.988).
        int mx0 = (e.x - a.x) / 2 + a.x;
        int& mx = mx0;
        int r[4];
        int my0 = (e.y - a.y) / 2 + a.y;
        int& my = my0;
        r[0] = a.x;
        r[1] = a.y;
        r[2] = mx;
        r[3] = my;
        AddLine(r, clip);
        r[0] = mx;
        r[1] = my;
        r[2] = e.x;
        r[3] = e.y;
        AddLine(r, clip);
        a.x = (a.x - mx) / 4 + mx;
        a.y = (a.y - my) / 4 + my;
        mx += (e.x - mx) / 4;
        my += (e.y - my) / 4;
        r[0] = a.x;
        r[2] = mx;
        r[1] = a.y;
        r[3] = my;
        AddLine(r, clip);
        s_depth--;
        return;
    }
    Add(lo.x, lo.y, w, h, clip);
}

// Copies every dirty rect of `buf` (0 = current buffer) to its window/linked buffer; with
// flag 4 the rects are first cleared (FillRect) with clipping and dirty tracking disabled.
// FUNCTION: PINBALL 0x00442490
void TBDirty::Flush(TBBuffer* buf)
{
    unsigned int savedFlags;
    int clip[4] = {0, 0, 0, 0};
    int rect[4] = {0, 0, 0, 0};
    unsigned int saved;
    if (!m_first)
        return;
    if (!buf)
        buf = g_tbCurBuffer;
    if (m_flags & 4) {
        savedFlags = buf->ClearFlags(8);
        buf->GetClipRect(clip);
        buf->SetClipRect(0, 0, buf->m_width, buf->m_height);
        if (buf->m_dirty) {
            saved = buf->m_dirty->m_flags & ~3;
            buf->m_dirty->m_flags = (saved & 0x1c) | 0x21;   // 0x20: stop tracking our own FillRects
        }
    }
    buf->Lock(1);
    TBDirtyRect* next;
    for (TBDirtyRect* r = m_first; r; r = next) {
        next = r->next;
        int left = r->left, top = r->top, right = r->right, bottom = r->bottom;
        rect[0] = left;
        rect[1] = top;
        rect[2] = right - left;
        rect[3] = bottom - top;
        if (m_flags & 4)
            buf->FillRect((RECT*)rect);
        buf->Invalidate((RECT*)rect);
    }
    buf->Unlock(1);
    if (m_flags & 4) {
        buf->SetFlags(savedFlags);
        buf->SetClipRect(clip);
        if (buf->m_dirty)
            buf->m_dirty->m_flags = (saved & 0x3c) | 1;
    }
}

// Give every rect back to the free list and reset the bounding box.
// FUNCTION: PINBALL 0x004425c0
void TBDirty::Clear()
{
    TBDirtyRect* r;
    for (r = m_first; r && r->next; r = r->next)
        ;
    if (r) {
        r->next = s_freeList;
        s_freeList = m_first;
        m_first = 0;
    }
    m_area = 0;
    m_bottom = 0;
    m_top = 0;
    m_right = 0;
    m_left = 0;
}
