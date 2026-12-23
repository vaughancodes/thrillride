// TBBuffer::DrawSpans: draws a run-length "span" sprite. The image is two lists of horizontal
// spans {y, x0, x1 inclusive}, each followed by its pixels. Type 3: list A carries 16-bit pixels,
// list B 24-bit pixels. Type 2: list A is filled with the buffer colour (rgb), list B is an 8-bit
// mask applied to that colour. The blend routines come from TBSelectBlend (alpha = arg).
#include "toolbox2/tbspans.h"

// Draws a span-encoded image. Fully inside the clip: every span is passed straight to the
// active blend function (selected by TBSelectBlend); otherwise each span is clipped.
// DECOMP: every loop copies its span into its own loop-local `TBSpan s` (wave 26): 8447 then gives the
// DECOMP: original's frame (clipped 16/24-bit spans at +0x24 sharing with the mask loop's len, all
// DECOMP: other spans at +0x2c); one or two function-scope span locals pack into a single slot.
// DECOMP: Wave 24: `src = p` before the right-edge test in every clipped loop, and the clipped
// DECOMP: 24-bit / mask loops advance p in the drawn arm and `continue` (the original keeps two
// DECOMP: `p += len*k` copies with different registers; with one shared copy the skip path merges into it).
// DECOMP: The mask loop's skip test is inverted (`x0 + x < 0 && (a = -x) > b`) so the drawn block is laid
// DECOMP: out after the epilogue as in the original; `s.x0 + x` in the a-tests is a register-priority
// DECOMP: lever (x0 spilled). Wave 25: the 16-bit clipped loop also advances p in the drawn arm +
// DECOMP: `continue` (len's extra ref gives it edi, p ebp) and reads s.x0 directly (no x0 local); the
// DECOMP: 24-bit loop tested `x0 + x >= 0` through an x0 local (dropped in wave 30, see below).
// DECOMP: Wave 30: no `yy` local in the clipped loops (`s.y + y` at each use: the original keeps the row in
// DECOMP: ebp and CSEs x0 + x into a stack temp; a named yy outranked it, 0.865 -> 0.895), no x0 local in
// DECOMP: the 24-bit clipped loop (0.941), a third `p += len * 3; continue;` copy at the end of its outer
// DECOMP: if (C1 merged tail: len over p, 0.948; same in the 16-bit loop, +0.001).
// DECOMP: Wave 34: NO named pointer for a span
// DECOMP: list: `p = (char*)d + d->offA + 4; for (n = *(unsigned*)((char*)d + d->offA); ..)` (and the
// DECOMP: same with offB). The CSE'd sum is a single-block scratch temp that walks the eax/ecx/edx
// DECOMP: cursor (compiler_rules F1); a named `pc`/advanced `d` is a C1 web that does not, which left
// DECOMP: every later block one rotation off (fast loop 1, the offA/offB loads, clipped loop 2):
// DECOMP: 0.965 -> 0.991, and the old volatile offB stand-in is gone. Then the mask loop's
// DECOMP: `src = p + (a - s.x0)` through the field (not the x0 local) computes src in p's dying eax as the
// DECOMP: original does: MATCH.
// FUNCTION: PINBALL 0x00447180
void TBBuffer::DrawSpans(TBSpanImage* img, int x, int y, float arg)
{
    if (!img || img->type != 2)
        return;
    TBSpanData* d = img->data;
    unsigned int n;
    TBSpanRect r;
    GetClipEdges(&r);
    TBSelectBlend(flags, GetPixelFormat());
    Lock(0);
    // fast path: whole image inside the clip
    if (x >= 0 && y >= 0 && d->w + x < (unsigned int)r.right && d->h + y < (unsigned int)r.bottom) {
        if (d->type == 3) {
            unsigned char* p = (unsigned char*)d + d->offA + 4;
            for (n = *(unsigned int*)((char*)d + d->offA); n > 0; n--) {
                TBSpan s = *(TBSpan*)p;
                p += 6;
                int len = s.x1 - s.x0 + 1;
                g_tbBlend16(p, pixels + (s.y + y) * pitch + (s.x0 + x) * bpp, len, arg);
                p += len * 2;
            }
            p = (unsigned char*)d + d->offB + 4;
            for (n = *(unsigned int*)((char*)d + d->offB); n > 0; n--) {
                TBSpan s = *(TBSpan*)p;
                p += 6;
                int len = s.x1 - s.x0 + 1;
                g_tbBlend24(p, pixels + (s.y + y) * pitch + (s.x0 + x) * bpp, len, arg);
                p += len * 3;
            }
        } else if (d->type == 2) {
            unsigned char* p = (unsigned char*)d + d->offA + 4;
            for (n = *(unsigned int*)((char*)d + d->offA); n > 0; n--) {
                TBSpan s = *(TBSpan*)p;
                p += 6;
                g_tbBlendFill(rgb, pixels + (s.y + y) * pitch + (s.x0 + x) * bpp, s.x1 - s.x0 + 1, arg);
            }
            p = (unsigned char*)d + d->offB + 4;
            for (n = *(unsigned int*)((char*)d + d->offB); n > 0; n--) {
                TBSpan s = *(TBSpan*)p;
                p += 6;
                int len = s.x1 - s.x0 + 1;
                g_tbBlendMask(rgb, p, pixels + (s.y + y) * pitch + (s.x0 + x) * bpp, len, arg);
                p += len;
            }
        }
    } else if (d->type == 3) {   // clipped: trim each span to [0, r.right) and skip rows outside
        unsigned char* p = (unsigned char*)d + d->offA + 4;
        for (n = *(unsigned int*)((char*)d + d->offA); n > 0; n--) {
            TBSpan s = *(TBSpan*)p;
            p += 6;
            int len = s.x1 - s.x0 + 1;
            if (s.y + y < r.bottom && s.y + y >= 0 && s.x0 + x < r.right && s.x1 + x >= 0) {
                unsigned short a = s.x0;
                unsigned short b = s.x1;
                unsigned char* src = p;
                if (s.x1 + x >= r.right)
                    b = r.right - x - 1;
                if (s.x0 + x >= 0 || (a = -x) <= b) {
                    int cnt = b - a + 1;
                    if (a != s.x0)
                        src = p + (a - s.x0) * 2;
                    g_tbBlend16(src, pixels + (a + x) * bpp + (s.y + y) * pitch, cnt, arg);
                    p += len * 2;
                    continue;
                }
                p += len * 2;
                continue;
            }
            p += len * 2;
        }
        p = (unsigned char*)d + d->offB + 4;
        for (n = *(unsigned int*)((char*)d + d->offB); n > 0; n--) {
            TBSpan s = *(TBSpan*)p;
            p += 6;
            int len = s.x1 - s.x0 + 1;
            if (s.y + y >= 0 && s.x1 + x >= 0 && s.y + y < r.bottom && s.x0 + x < r.right) {
                unsigned short a = s.x0;
                unsigned short b = s.x1;
                unsigned char* src = p;
                if (s.x1 + x >= r.right)
                    b = r.right - x - 1;
                if (s.x0 + x >= 0 || (a = -x) <= b) {
                    int cnt = b - a + 1;
                    if (a != s.x0)
                        src = p + (a - s.x0) * 3;
                    g_tbBlend24(src, pixels + (a + x) * bpp + (s.y + y) * pitch, cnt, arg);
                    p += len * 3;
                    continue;
                }
                p += len * 3;
                continue;
            }
            p += len * 3;
        }
    } else if (d->type == 2) {
        unsigned char* p = (unsigned char*)d + d->offA + 4;
        for (n = *(unsigned int*)((char*)d + d->offA); n > 0; n--) {
            TBSpan s = *(TBSpan*)p;
            p += 6;
            if (s.y + y >= 0 && s.x1 + x >= 0 && s.y + y < r.bottom && s.x0 + x < r.right) {
                unsigned short a = s.x0;
                unsigned short b = s.x1;
                if (s.x1 + x >= r.right)
                    b = r.right - x - 1;
                if (s.x0 + x >= 0 || (a = -x) <= b)
                    g_tbBlendFill(rgb, pixels + (a + x) * bpp + (s.y + y) * pitch, b - a + 1, arg);
            }
        }
        p = (unsigned char*)d + d->offB + 4;
        for (n = *(unsigned int*)((char*)d + d->offB); n > 0; n--) {
            TBSpan s = *(TBSpan*)p;
            p += 6;
            int x0 = s.x0;
            int len = s.x1 - x0 + 1;
            if (s.y + y >= 0 && s.x1 + x >= 0 && s.y + y < r.bottom && x0 + x < r.right) {
                unsigned short a = s.x0;
                unsigned short b = s.x1;
                unsigned char* src = p;
                if (s.x1 + x >= r.right)
                    b = r.right - x - 1;
                if (s.x0 + x < 0 && (a = -x) > b) {
                    p += len;
                    continue;
                }
                int cnt = b - a + 1;
                if (a != s.x0)
                    src = p + (a - s.x0);
                g_tbBlendMask(rgb, src, pixels + (a + x) * bpp + (s.y + y) * pitch, cnt, arg);
                p += len;
                continue;
            }
            p += len;
        }
    }
    Unlock(0);
    if (surface && (flags & 0x10))   // add the drawn area to the dirty-rect list
        surface->Add(x, y, img->w, img->h, &clip);
}
