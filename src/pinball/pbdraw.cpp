// pbdraw.cpp: sorted draw list, dirty rectangles and ball rendering.
// Original: D:\PB\GAME\Source\pbdraw.cpp, starts at 0x00415bc0 (the static initializer for
// g_drawRect: 0x415bc0/0x415bd0/0x415bf0/0x415c00 are compiler-generated and not annotated).
//
// Each frame, game code queues sprites with PBDraw_AddImage/AddAnim (or PBDraw_Frame); PBDraw_Flush
// then draws them into the back buffer and pushes the dirty rects to the screen.  Draw-item flags:
//   0x002 only draw when overlapping the current ball (clipped to the ball's old+new rect)
//   0x004 draw into the front buffer, then copy that area to the back buffer
//   0x010 no drawing: just dirty + restore the rect
//   0x040 rect.x/y are an offset position, not the frame's own rect
//   0x080 first, unsorted layer (with 0x200: the ball's shadow)
//   0x200 a ball (frame - 30 is the ball frame)
//   0x400 set buffer flag 4 while drawing (the blended blitters)
// The second layer is drawn in descending z*1024+insertion order.  A non-zero z also turns on
// the buffer's z-test (buffer flag 0x80) against g_zBuffer.
#include <stdlib.h>
#include "pinball/pbdraw.h"
#include "pinball/pbanim.h"

// Static initializer for g_drawRect (compiler-generated).
// FUNCTION: PINBALL 0x00415bc0
// SYMBOL: _$E4
// FUNCTION: PINBALL 0x00415bd0
// SYMBOL: _$E1
// FUNCTION: PINBALL 0x00415bf0
// SYMBOL: _$E3
// FUNCTION: PINBALL 0x00415c00
// SYMBOL: _$E2
TBRect g_drawRect;               // 0x00479600
PBDrawItem* g_drawItems;         // 0x00478638
int g_layerCount[2];             // 0x00478640
PBDrawItem* g_layerItems[2][500]; // 0x00478648  [0] = flag 0x80 items, [1] = sorted by key
int g_drawCount;                 // 0x00479b68
unsigned char g_remap[256];      // 0x00478538  8-bit antialias brighten table (BuildRemap)

// FUNCTION: PINBALL 0x00415c10
void __fastcall PBDraw_Init()
{
    g_drawItems = (PBDrawItem*)TBMemAlloc(sizeof(PBDrawItem) * 500, 0);
#line 80
    PB_ASSERT(g_drawItems, "Ran out of memory or disk space.");
    g_drawCount = 0;
}

// FUNCTION: PINBALL 0x00415c50
void __fastcall PBDraw_Free()
{
    if (g_drawItems)
        TBMemFree(g_drawItems);
    g_drawItems = 0;
    g_drawCount = 0;
}

// Queue an image-list frame.  Silently dropped when the rect is empty or the 500-entry list is
// full.
// FUNCTION: PINBALL 0x00415c70
void __fastcall PBDraw_AddImage(TBRect* r, int z, TBBitmapTable* images, int frame, unsigned int flags)
{
    if (r->w && r->h && g_drawCount < 500) {
        PBDrawItem* it = &g_drawItems[g_drawCount++];
        it->rect = *r;
        it->z = z;
        it->key = z * 1024 + g_drawCount;
        it->flags = flags;
        it->ball = g_curBall;
        it->images = images;
        it->anim = 0;
        it->frame = frame;
    }
}

// FUNCTION: PINBALL 0x00415d00
void __fastcall PBDraw_AddAnim(TBRect* r, int z, TBAnim* anim, int frame, unsigned int flags)
{
    if (r->w && r->h && g_drawCount < 500) {
        PBDrawItem* it = &g_drawItems[g_drawCount++];
        it->rect = *r;
        it->z = z;
        it->key = z * 1024 + g_drawCount;
        it->flags = flags;
        it->ball = g_curBall;
        it->images = 0;
        it->anim = anim;
        it->frame = frame;
    }
}

// FUNCTION: PINBALL 0x00415d90
void __fastcall PBDraw_Reset()
{
    g_drawCount = 0;
}

// qsort callback: descending key, so far (higher z) items are drawn first.
// FUNCTION: PINBALL 0x00415da0
int __cdecl PBDraw_Compare(const void* a, const void* b)
{
    return (*(PBDrawItem**)b)->key - (*(PBDrawItem**)a)->key;
}

// Draw everything queued this frame into the back buffer, then present back and front.
// FUNCTION: PINBALL 0x00415dc0
void __fastcall PBDraw_Flush()
{
    if (g_map->m_enabled) {
        PBDraw_Reset();
        return;
    }
    TBBuffer::SetCurrent(g_backBuf);
    g_backBuf->Lock(1);
    g_frontBuf->Lock(0);
    int h = g_tbCurBuffer->height;   // clip to the playfield (view rect) height
    if (h > g_table->m_rect[3])
        h = g_table->m_rect[3];
    g_tbCurBuffer->SetClipRect(0, 0, g_tbCurBuffer->width, h);
    g_layerCount[1] = 0;
    g_layerCount[0] = 0;
    int i;
    for (i = 0; i < g_drawCount; i++) {
        PBDrawItem* it = &g_drawItems[i];
        if (it->flags & 0x10)
            PBDraw_Dirty(g_backBuf, it->rect.x, it->rect.y, it->rect.w, it->rect.h, 1, 4);
        else if (it->flags & 0x80)
            g_layerItems[0][g_layerCount[0]++] = it;
        else
            g_layerItems[1][g_layerCount[1]++] = it;
    }
    if (g_layerCount[1])
        qsort(g_layerItems[1], g_layerCount[1], sizeof(PBDrawItem*), PBDraw_Compare);
    for (int l = 0; l < 2; l++) {
        PBDrawItem** list = g_layerItems[l];
        int n = g_layerCount[l];
        for (int j = 0; j < n; j++) {
            PBDrawItem* it = list[j];
            if (it->flags & 0x200) {
                if (it->flags & 0x80)
                    PBDraw_BallShadow(it->ball, it->frame, it->z);
                else
                    PBDraw_Ball(it->ball, it->frame - 30, it->z);
            } else if (it->anim) {
                if (it->flags & 2) {
                    if (!PBDraw_ClipToBall(it->ball))
                        continue;
                } else {
                    g_tbCurBuffer->ResetClip();
                    if (it->anim == g_flipperAnim)
                        PBDraw_DirtyFlipper((it->frame / 7) % g_tableDLL->animCycle, &it->rect);
                }
                if (it->flags & 4) {
                    TBBuffer::SetCurrent(g_frontBuf);
                    it->anim->Draw(it->frame, 0, 0, 0);
                    TBBuffer::SetCurrent(g_backBuf);
                    PBDraw_Restore(&it->rect, 4);
                } else {
                    if (it->flags & 0x400)
                        g_tbCurBuffer->SetFlags(4);
                    if (it->flags & 0x40) {
                        it->anim->GetFrameRect(it->frame, &g_drawRect);
                        it->anim->Draw(it->frame, it->rect.x - g_drawRect.x,
                                            it->rect.y - g_drawRect.y, 0);
                    } else {
                        it->anim->Draw(it->frame, 0, 0, 0);
                    }
                    g_tbCurBuffer->ClearFlags(0x84);
                }
                PBDraw_Dirty(g_backBuf, it->rect.x, it->rect.y, it->rect.w, it->rect.h, 1, 0);
            } else {
                g_tbBufferZ = (short)it->z;
                if (g_tbBufferZ) {
                    g_tbCurBuffer->SetClipRect(g_table->m_rect[0], g_table->m_rect[1], g_table->m_rect[2],
                                               g_table->m_rect[3]);
                    g_tbCurBuffer->SetFlags(0x80);
                }
                if (it->flags & 0x400)
                    g_tbCurBuffer->SetFlags(4);
                int f = it->frame; void* img = it->images->GetBitmap(f);
                g_tbCurBuffer->DrawBitmap(img, it->rect.x, it->rect.y, 0);
                PBDraw_Dirty(g_backBuf, it->rect.x, it->rect.y, it->rect.w, it->rect.h, 1, 0);
                PBDraw_Dirty(g_frontBuf, it->rect.x, it->rect.y, it->rect.w, it->rect.h, 1, 0);
                g_tbCurBuffer->ClearFlags(0x84);
            }
        }
    }
    g_tbCurBuffer->ResetClip();
    g_backBuf->Present(1);
    g_backBuf->GetClipRect(&g_drawRect);
    g_backBuf->surface->Blit(g_frontBuf->surface, &g_drawRect);
    g_frontBuf->Present(1);
    g_backBuf->Unlock(1);
    g_frontBuf->Unlock(0);
    PBDraw_Reset();
}

// Add a dirty rect to buf, optionally restoring it (restore = PBDraw_Restore flags).  The rect is
// split so it never covers the corner below y=500 left of x=175, nor (while the scoreboard has
// its second overlay up) the corner right of x=743 below y=503.
// FUNCTION: PINBALL 0x004161d0
void __fastcall PBDraw_Dirty(TBBuffer* buf, int x, int y, int w, int h, bool clip, unsigned int restore)
{
    if (x <= 174 && x + w >= 176 && y + h >= 501) {
        int h1 = 500 - y;
        int w2 = x + w - 175;
        int h2 = y + h - 500;
        buf->AddDirty(x, y, w, h1, clip);
        buf->AddDirty(175, 500, w2, h2, clip);
        if (restore) {
            TBRect upper(x, y, w, h1);
            TBRect lower(175, 500, w2, h2);
            PBDraw_Restore(&upper, restore);
            PBDraw_Restore(&lower, restore);
        }
    } else if (y + h > 503 && x + w > 743 && y < 503 && x < 743 && g_scoreBoard->HasOverlayB()) {
        int h2 = 503 - y;
        int w2 = 743 - x;
        if (w > 0 && h2 > 0)
            buf->AddDirty(x, y, w, h2, clip);
        if (w2 > 0 && h > 0)
            buf->AddDirty(x, y, w2, h, clip);
        if (restore) {
            TBRect upper(x, y, w, h2);
            TBRect left(x, y, w2, h);
            if (w > 0 && h2 > 0)
                PBDraw_Restore(&upper, restore);
            if (w2 > 0 && h > 0)
                PBDraw_Restore(&left, restore);
        }
    } else {
        buf->AddDirty(x, y, w, h, clip);
        if (restore) {
            TBRect r(x, y, w, h);
            PBDraw_Restore(&r, restore);
        }
    }
}

// Clip the current buffer to the ball's rect (grown to include its previous rect when
// g_detailLevel >= 50).  False if nothing is left on screen.
// FUNCTION: PINBALL 0x00416450
bool __fastcall PBDraw_ClipToBall(PBBall* ball)
{
    g_drawRect = ball->m_rect;
    if (g_detailLevel >= 50) {
        TBRect* d = &g_drawRect;
        TBRect* p = &ball->m_shadowRect;
        if (p->w + p->x > d->w + d->x)
            d->w = p->x - d->x + p->w;
        if (p->x < d->x) {
            d->w += d->x - p->x;
            d->x = p->x;
        }
        if (p->y + p->h > d->h + d->y)
            d->h = p->y - d->y + p->h;
        if (p->y < d->y) {
            d->h += d->y - p->y;
            d->y = p->y;
        }
    }
    if (g_drawRect.x < 0)
        g_drawRect.x = 0;
    if (g_drawRect.y < 0)
        g_drawRect.y = 0;
    if (g_drawRect.w + g_drawRect.x > g_tbCurBuffer->width)
        g_drawRect.w = g_tbCurBuffer->width - g_drawRect.x;
    if (g_drawRect.h + g_drawRect.y > g_tbCurBuffer->height)
        g_drawRect.h = g_tbCurBuffer->height - g_drawRect.y;
    if (g_drawRect.h >= 0 && g_drawRect.w >= 0) {
        g_tbCurBuffer->SetClipRect(&g_drawRect);
        return true;
    }
    return false;
}

// FUNCTION: PINBALL 0x00416590
void __fastcall PBDraw_LoadBackground(const char* name)
{
    TBBitmapTable* img = TBBitmapTable::Load(name, g_tbBitmapOption);
    if (img) {
        g_tbCurBuffer->Clear(TBMapColor(g_tbCurBuffer, 0x1000000));
        TBBuffer* buf = g_tbCurBuffer;
        buf->DrawBitmap(img->GetBitmap(0), 0, 0, 0);
        img->Remove();
        return;
    }
#line 589
    PB_ASSERT(0, "Failed to load background.");
}

// id > 0: draw string id centred on the back buffer (VerdanaB20, remembering its rect).
// id <= 0: erase the last message and mark every 0x4769f8 object for redraw.
// FUNCTION: PINBALL 0x00416610
void __fastcall PBDraw_Message(int id)
{
    unsigned int flags = 2;
    TBBuffer::SetCurrent(g_backBuf);
    static TBRect s_rect;
    if (id > 0) {
        TBRect* t = PBDrawText(g_backBuf, 0, g_backBuf->width / 2, g_backBuf->height / 2,
                                PBGetString(id), "VerdanaB20.TBF", 0x27);
        s_rect = *t;
    } else {
        flags = 6;
        for (int i = 0; i < g_numFlippers; i++)
            g_flippers[i]->m_dirty = 1;
    }
    PBDraw_Restore(&s_rect, flags);
}

// atexit destructor of PBDraw_Message's static s_rect (compiler-generated)
// FUNCTION: PINBALL 0x00416710
// SYMBOL: _$E7

// Queue animation frame `frame` at its own rect, shifted by (x, y).  With flag 2 it is only
// queued if it overlaps the current ball.
// FUNCTION: PINBALL 0x00416720
void __fastcall PBDraw_Frame(int frame, TBAnim* anim, unsigned int flags, int x, int y, int z)
{
    if (!anim || !anim->GetFrameRect(frame, &g_drawRect))
        return;
    if (x || y) {
        flags |= 0x40;
        g_drawRect.x += x;
        g_drawRect.y += y;
    }
    if (g_drawRect.w > 0 && g_drawRect.h > 0) {
        if (!(flags & 2)) {
            PBDraw_AddAnim(&g_drawRect, z, anim, frame, flags);
        } else if (g_drawRect.x + g_drawRect.w >= g_curBall->m_rect.x &&
                   g_drawRect.x <= g_curBall->m_rect.w + g_curBall->m_rect.x &&
                   g_drawRect.y + g_drawRect.h >= g_curBall->m_rect.y &&
                   g_drawRect.y <= g_curBall->m_rect.h + g_curBall->m_rect.y) {
            PBDraw_AddAnim(&g_drawRect, z, anim, frame, flags);
        }
        if (flags & 0x20)
            DirtyFlippersInRect(&g_drawRect);
    }
}

// Clip r to the current buffer's clip rect, then per flags: 4 copy front -> back, 8 copy
// back -> front, 2 invalidate the back buffer area.
// FUNCTION: PINBALL 0x00416810
void __fastcall PBDraw_Restore(TBRect* r, unsigned int flags)
{
    g_drawRect = *r;
    int cx = g_tbCurBuffer->clip.x;
    int cy = g_tbCurBuffer->clip.y;
    int cw = g_tbCurBuffer->clip.w;
    int ch = g_tbCurBuffer->clip.h;
    if (g_drawRect.x < cx) {
        g_drawRect.w += g_drawRect.x - cx;
        g_drawRect.x = cx;
    }
    if (g_drawRect.x + g_drawRect.w > cw + cx)
        g_drawRect.w = cw - g_drawRect.x + cx;
    if (g_drawRect.w <= 0) {
        TBError("Darn!");
        return;
    }
    if (g_drawRect.y < cy) {
        g_drawRect.h += g_drawRect.y - cy;
        g_drawRect.y = cy;
    }
    if (g_drawRect.h + g_drawRect.y > ch + cy)
        g_drawRect.h = ch - g_drawRect.y + cy;
    if (g_drawRect.h <= 0) {
        TBError("Darn!");
        return;
    }
    if (flags & 4)
        g_frontBuf->Copy(&g_drawRect, g_backBuf, &g_drawRect);
    if (flags & 8)
        g_backBuf->Copy(&g_drawRect, g_frontBuf, &g_drawRect);
    if (flags & 2)
        g_backBuf->Invalidate(&g_drawRect);
}

// Queue frame `frame` of sequence seq of g_obstructionAnim; erase draws via the front buffer (item
// flag 4).
// FUNCTION: PINBALL 0x00416960
void __fastcall PBDraw_Light(int seq, int frame, bool erase)
{
    if (g_obstructionAnim)
        PBDraw_Frame(g_obstructionAnim->FindSequence(seq) + frame, g_obstructionAnim, erase ? 4 : 0, 0, 0, 0);
}

struct PBPalEntry { unsigned char r, g, b, flags; };   // TBPalette entries start at data + 0x400

// FUNCTION: PINBALL 0x004169a0
// 8-bit mode: builds g_remap, mapping each palette entry to the nearest colour of the entry
// brightened by g_antiAlias tenths towards white.
void __fastcall PBDraw_BuildRemap(TBPalette* pal)
{
    if (g_bitDepth != 8)
        return;
    int i = 0;
    int k = 10 - g_antiAlias;
    int add = g_antiAlias * 255;
    PBPalEntry* e = (PBPalEntry*)(pal->data + 0x400);
    for (; i < 256; i++, e++) {
        PBPalEntry c = *e;
        unsigned char rgb[3];
        rgb[0] = (unsigned char)((unsigned int)(c.r * k + add) / 10);
        rgb[1] = (unsigned char)((unsigned int)(c.g * k + add) / 10);
        rgb[2] = (unsigned char)((unsigned int)(c.b * k + add) / 10);
        g_remap[i] = (unsigned char)pal->FindNearest(rgb, 0, 0x100);
    }
}

// Ball pixel masks, one per ball frame, from the .tbb image lists: g_ballMask = pixels of value
// 10 (reflection area), g_ballAnti = all non-zero pixels (edge ring to antialias).
PBMask* g_ballMask;      // 0x00479b6c
int g_ballMaskCount;     // 0x00479b70
PBMask* g_ballAnti;      // 0x00479b74
int g_ballAntiCount;     // 0x00479b78

// FUNCTION: PINBALL 0x00416a70
void __fastcall PBDraw_LoadBallAnti()
{
    TBBitmapTable* list = TBBitmapTable::Load("ballanti.tbb", 2);
    if (!list) {
        TBFatal("ball mask missing!", 0);
        return;
    }
    g_ballAntiCount = list->m_count;
    g_ballAnti = (PBMask*)TBMemAlloc(g_ballAntiCount * sizeof(PBMask), 0);
#line 855
    PB_ASSERT(g_ballAnti, "Ran out of memory or disk space.");
    for (int i = 0; i < g_ballAntiCount; i++) {
        TBBitmap* img = list->GetBitmap(i);
        int n = 0;
        int x, y;
        for (y = 0; y < img->height; y++) {
            for (x = 0; x < img->width; x++) {
                if (img->bits[img->pitch * y + img->depth * x])
                    n++;
            }
        }
        g_ballAnti[i].pts = (char*)TBMemAlloc(n * 2, 0);
        g_ballAnti[i].count = n;
        char* d = g_ballAnti[i].pts;
        for (y = 0; y < img->height; y++) {
            for (x = 0; x < img->width; x++) {
                if (img->bits[img->pitch * y + img->depth * x]) {
                    *d++ = x;
                    *d++ = y;
                }
            }
        }
    }
    list->FreeBits(-1);
}

// FUNCTION: PINBALL 0x00416bc0
void __fastcall PBDraw_FreeBallAnti()
{
    if (g_ballAnti) {
        for (int i = 0; i < g_ballAntiCount; i++)
            TBMemFree(g_ballAnti[i].pts);
        TBMemFree(g_ballAnti);
        g_ballAnti = 0;
        g_ballAntiCount = 0;
    }
}

// FUNCTION: PINBALL 0x00416c10
void __fastcall PBDraw_LoadBallMask()
{
    TBBitmapTable* list = TBBitmapTable::Load("ballmask.tbb", 2);
    if (!list) {
        TBFatal("ball mask missing!", 0);
        return;
    }
    g_ballMaskCount = list->m_count;
    g_ballMask = (PBMask*)TBMemAlloc(g_ballMaskCount * sizeof(PBMask), 0);
#line 929
    PB_ASSERT(g_ballMask, "Ran out of memory or disk space.");
    for (int i = 0; i < g_ballMaskCount; i++) {
        TBBitmap* img = list->GetBitmap(i);
        int n = 0;
        int x, y;
        for (y = 0; y < img->height; y++) {
            for (x = 0; x < img->width; x++) {
                if (img->bits[img->pitch * y + img->depth * x] == 10)
                    n++;
            }
        }
        g_ballMask[i].pts = (char*)TBMemAlloc(n * 2, 0);
#line 947
        PB_ASSERT(g_ballMask[i].pts, "Ran out of memory or disk space.");
        g_ballMask[i].count = n;
        char* d = g_ballMask[i].pts;
        for (y = 0; y < img->height; y++) {
            for (x = 0; x < img->width; x++) {
                if (img->bits[img->pitch * y + img->depth * x] == 10) {
                    *d++ = x;
                    *d++ = y;
                }
            }
        }
    }
    list->Remove();
    PBDraw_LoadBallAnti();
}

// FUNCTION: PINBALL 0x00416d70
void __fastcall PBDraw_FreeBallMask()
{
    if (g_ballMask) {
        for (int i = 0; i < g_ballMaskCount; i++)
            TBMemFree(g_ballMask[i].pts);
        TBMemFree(g_ballMask);
        g_ballMask = 0;
        g_ballMaskCount = 0;
    }
    PBDraw_FreeBallAnti();
}

static inline int SinLookup(int i)
{
    return i < 0 ? -g_sinTable[-i] : g_sinTable[i];
}

// 8-bit ball reflection: each reflection pixel's offset from the ball's bottom centre is bent
// through g_sinTable and mirrored below that point; the back-buffer pixel there is written into
// the ball image itself.
// FUNCTION: PINBALL 0x00416dd0
void __fastcall PBDraw_Reflect(TBBitmap* img, int frame, int x, int y, int unused)
{
    PBMask* m = &g_ballMask[frame];
    char* p = m->pts;
    if (!img)
        return;
    if (frame < 0 || frame >= g_ballMaskCount)
        TBFatal("Reflections on non existent ball", 0);
    int hw = img->width >> 1;
    int h = img->height;
    x += hw;
    y += h;
    for (int i = 0; i < m->count; i++) {
        int px = p[0];
        int py = p[1];
        int dx = px - hw;
        int dy = h - py;
        if (dx < 0)
            dx = -g_sinTable[-dx];
        else
            dx = g_sinTable[dx];
        if (dy < 0)
            dy = -g_sinTable[-dy];
        else
            dy = g_sinTable[dy];
        int sx = x + dx;
        if (sx <= g_table->m_width - 1 && sx >= 0) {
            int sy = y + dy;
            if (sy <= g_table->m_height - 1 && sy >= 0) {
                if (g_bitDepth == 8)
                    img->bits[img->pitch * py + img->depth * px] =
                        g_backBuf->pixels[g_backBuf->pitch * sy + g_backBuf->bpp * sx];
                else
                    *(short*)&img->bits[img->pitch * py + img->depth * px] =
                        *(short*)&g_backBuf->pixels[g_backBuf->pitch * sy + g_backBuf->bpp * sx];
                p += 2;
            }
        }
    }
}

TBBitmap g_reflImg;               // 0x004795e8 (0x14 bytes) scratch copy of the ball image
char g_reflBits[0x1000];         // 0x00479620  its pixels (4 KB, enough for one ball frame)

// FUNCTION: PINBALL 0x00416f60
// 16-bit reflection: returns a copy of the ball image with the antialias edge pixels blended
// 50% with the background under them.
TBBitmap* __fastcall PBDraw_Reflect16(TBBitmap* img, int frame, int x, int y)
{
    PBMask* m = &g_ballAnti[frame];
    char* p = m->pts;
    if (!img)
        return 0;
    if (frame < 0 || frame >= g_ballAntiCount)
        TBFatal("Reflections on non existent ball", 0);
    g_reflImg = *img;
    g_reflImg.bits = g_reflBits;
    memcpy(g_reflBits, img->bits, g_reflImg.height * g_reflImg.pitch);
    for (int i = 0; i < m->count; i++) {
        int px = p[0];
        int py = p[1];
        int sx = x + px;
        if (sx <= g_table->m_width - 1 && sx >= 0) {
            int sy = y + py;
            if (sy <= g_table->m_height - 1 && sy >= 0) {
                unsigned short* d = (unsigned short*)(g_reflImg.bits + g_reflImg.pitch * py +
                                                      g_reflImg.depth * px);
                unsigned short a = *d;
                unsigned short b = *(unsigned short*)(g_backBuf->pixels + g_backBuf->pitch * sy +
                                                      g_backBuf->bpp * sx);
                unsigned short r = ((b >> 10) & 0x1f) + ((a >> 10) & 0x1f);
                unsigned short g = ((b >> 5) & 0x1f) + ((a >> 5) & 0x1f);
                unsigned short bl = (b & 0x1f) + (a & 0x1f);
                r >>= 1;
                g >>= 1;
                bl >>= 1;
                *d = (((r << 5) + g) << 5) + bl;
                p += 2;
            }
        }
    }
    return &g_reflImg;
}

// 8-bit edge antialias: remaps the ball's edge pixels through g_remap, only where the ball's z
// is in front of the z-buffer.  Mask pixels that fall off-screen are re-read (p only advances
// on a hit).
// FUNCTION: PINBALL 0x004170e0
void __fastcall PBDraw_AntiAlias(TBBuffer* buf, int frame, int x, int y, int z)
{
    if (g_bitDepth != 8)
        return;
    if (frame < 0 || frame >= g_ballAntiCount)
        TBFatal("Antialias on non existent ball", 0);
    PBMask* m = &g_ballAnti[frame];
    int zpitch = g_table->m_rect[2];
    char* p = m->pts;
    for (int i = 0; i < m->count; i++) {
        int px = p[0] + x;
        int py = p[1] + y;
        if (px < g_table->m_width && px >= 0 && py < g_table->m_rect[3] && py >= 0) {
            if (z > g_zBuffer[py * zpitch + px]) {
                unsigned char* d = (unsigned char*)&buf->pixels[buf->pitch * py + buf->bpp * px];
                *d = g_remap[*d];
            }
            p += 2;
        }
    }
}

// 16-bit version: each 555 channel goes g_antiAlias tenths of the way to full (31).
// FUNCTION: PINBALL 0x004171c0
void __fastcall PBDraw_AntiAlias16(TBBuffer* buf, int frame, int x, int y, int z)
{
    if (g_bitDepth != 16) {
        PBDraw_AntiAlias(buf, frame, x, y, z);
        return;
    }
    if (frame < 0 || frame >= g_ballAntiCount)
        TBFatal("Antialias on non existent ball", 0);
    int a = g_antiAlias;
    PBMask* m = &g_ballAnti[frame];
    int inv = 10 - a;
    int zpitch = g_table->m_rect[2];
    char* p = m->pts;
    for (int i = 0; i < m->count; i++) {
        int px = p[0] + x;
        int py = p[1] + y;
        if (px < g_table->m_width && px >= 0 && py < g_table->m_rect[3] && py >= 0) {
            if (z > g_zBuffer[py * zpitch + px]) {
                unsigned short* d =
                    (unsigned short*)&buf->pixels[buf->pitch * py + buf->bpp * px];
                int c = *d;
                int k = a * 31;
                *d = (((((c >> 10) & 0x1fu) * inv + k) / 10 << 5) +
                      (((c >> 5) & 0x1fu) * inv + k) / 10) * 32 +
                     ((c & 0x1fu) * inv + k) / 10;
            }
            p += 2;
        }
    }
}

// Shadow frames: 0..14 in 16-bit mode, 15..29 in 8-bit.  In 16-bit mode a z-tested shadow is
// also drawn with buffer flag 4 (blend).
// FUNCTION: PINBALL 0x00417350
void __fastcall PBDraw_BallShadow(PBBall* ball, int frame, int z)
{
    TBBitmapTable* list = g_ballImages;
    if (g_bitDepth != 16)
        frame += 15;
    void* img = list->GetBitmap(frame);
    g_tbBufferZ = (short)z;
    if (g_tbBufferZ) {
        if (g_bitDepth == 16)
            g_tbCurBuffer->SetFlags(4);
        g_tbCurBuffer->SetClipRect(g_table->m_rect[0], g_table->m_rect[1], g_table->m_rect[2], g_table->m_rect[3]);
        g_tbCurBuffer->SetFlags(0x80);
    }
    g_tbCurBuffer->DrawBitmap(img, ball->m_shadowRect.x, ball->m_shadowRect.y, 0);
    g_backBuf->AddDirty(ball->m_shadowRect.x, ball->m_shadowRect.y, ball->m_shadowRect.w, ball->m_shadowRect.h, 1);
    g_frontBuf->AddDirty(ball->m_shadowRect.x, ball->m_shadowRect.y, ball->m_shadowRect.w, ball->m_shadowRect.h, 1);
    g_tbCurBuffer->ClearFlags(0x84);
}

// Ball images: 15 frames per ball type, starting at index (type + 2) * 15.  Type 0 gets the
// reflection pass.
// FUNCTION: PINBALL 0x00417450
void __fastcall PBDraw_Ball(PBBall* ball, int frame, int z)
{
    TBBitmap* img = g_ballImages->GetBitmap(frame + (ball->m_type + 2) * 15);
    if (ball->m_type == 0)
        PBDraw_Reflect(img, frame, ball->m_rect.x, ball->m_rect.y, 0);
    if (g_bitDepth == 16 && g_detailLevel >= 50)
        img = PBDraw_Reflect16(img, frame, ball->m_rect.x, ball->m_rect.y);
    g_tbBufferZ = (short)z;
    if (g_tbBufferZ) {
        g_tbCurBuffer->SetClipRect(g_table->m_rect[0], g_table->m_rect[1], g_table->m_rect[2], g_table->m_rect[3]);
        g_tbCurBuffer->SetFlags(0x80);
    }
    g_tbCurBuffer->DrawBitmap(img, ball->m_rect.x, ball->m_rect.y, 0);
    g_backBuf->AddDirty(ball->m_rect.x, ball->m_rect.y, ball->m_rect.w, ball->m_rect.h, 1);
    g_frontBuf->AddDirty(ball->m_rect.x, ball->m_rect.y, ball->m_rect.w, ball->m_rect.h, 1);
    g_tbCurBuffer->ClearFlags(0x84);
    if (g_antiAlias)
        PBDraw_AntiAlias16(g_tbCurBuffer, frame, ball->m_rect.x, ball->m_rect.y, z);
}

// Dirty the union of r and object i's previous rect (x == -1: none yet), then remember r.
// FUNCTION: PINBALL 0x004175b0
void __fastcall PBDraw_DirtyFlipper(int i, TBRect* r)
{
    TBRect* prev = &g_flippers[i]->m_rect;
    if (prev->x == -1) {
        g_backBuf->AddDirty(r->x, r->y, r->w, r->h, 1);
    } else {
        g_drawRect.x = r->x < prev->x ? r->x : prev->x;
        g_drawRect.y = r->y < prev->y ? r->y : prev->y;
        g_drawRect.w = (r->w + r->x > prev->x + prev->w ? r->w + r->x : prev->x + prev->w) - g_drawRect.x;
        g_drawRect.h = (r->h + r->y > prev->y + prev->h ? r->h + r->y : prev->y + prev->h) - g_drawRect.y;
        g_backBuf->AddDirtyRect(&g_drawRect, 1);
        r = &g_drawRect;
    }
    *prev = *r;
}
