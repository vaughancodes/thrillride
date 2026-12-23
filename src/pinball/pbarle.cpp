// pbarle.cpp: run-length encoded sprite blitters (8/16 bit, remapped, shaded) and the
// full-screen shade masks. Original: D:\PB\GAME\Source\PBArle.cpp (assert string),-
// The TU also defines the static null TBBuffer (g_tbNullBufferObj) that TBBuffer code
// compares against. Several blitters are inline assembly (ebp frame, cld, params spilled).
//
// Blitting is split in two: PBArle_Draw validates/clips and sets up the g_rle* globals (dest
// pointer, pitch, remap table), then a per-format row decoder walks the runs.  Only the bottom
// edge is clipped; anything else outside the clip rect is rejected outright.
// Shade masks: when g_shadeBuf exists (16-bit mode only), 16-bit sprites are multiplied by an
// 800x600 8-bit brightness map (0xff = full brightness) built from RLE mask files.
#include "pinball/pbdraw_tb.h"   // TBRect, TBBuffer + helper types, TBMemAlloc/TBAssert
#include "pinball/pbcore.h"      // PBZBuffer g_zbuf

// RLE image header: ushort 0x1234, ushort w, ushort h, then rows of runs:
// byte n|0x80 + pixel (fill, pixel 0 = skip) or byte n + n pixels (copy); byte 0 ends a row.
struct PBRleImage
{
    short pad00;                // 0x00 never read here
    short type;                 // 0x02 1..5 (anything else is refused)
    short depth;                // 0x04 2 = 16-bit pixels, else 8-bit indices
    short pad06;                // 0x06 never read here
    unsigned short* data;       // 0x08 -> 0x1234 header + runs
    unsigned short* remap;      // 0x0c 8 -> 16 bit table
};

extern int g_bitDepth;
extern TBBuffer* g_backBuf;
extern TBBuffer* g_frontBuf;
void* __fastcall ResLoad(const char* name, bool complain);
void __fastcall ResFree(void* p);
char* __cdecl PBFormat(const char* fmt, ...);

TBBuffer g_tbNullBufferObj(1, 1, 1, 1);
TBBuffer* g_tbNullBuffer = &g_tbNullBufferObj;

int g_rleH;
int g_rlePitch;
int g_rleW;
unsigned short* g_rleRemap;
void* g_shadeMasks[10];
char* g_rleDst;
TBBuffer* g_rleBuf;
TBBuffer* g_shadeBuf;           // 8-bit 800x600 shade amounts

void __fastcall PBArle_Draw16(unsigned char* src, int h);
void __fastcall PBArle_DrawShade(unsigned char* src, int h, int x, int y);
unsigned short __fastcall PBArle_Shade(unsigned char lo, unsigned char hi, unsigned char a);
void __fastcall PBArle_DrawRemap(unsigned char* src, int h);
void __fastcall PBArle_Draw8(unsigned char* src, int h);
void __fastcall PBArle_DarkenPixel(int x, int y, unsigned char a);

// Draw an RLE image with its top-left at (x, y).  Returns false for a bad image (type out of range,
// wrong magic); true otherwise, including an empty image, one outside the clip, or one clipped away.
// unused1/unused2 are ignored.  8-bit images on a 16-bit buffer go through the image's remap table; buffer
// flag 0x80 suppresses the direct (non-remapped) paths.
bool __fastcall PBArle_Draw(TBBuffer* buf, PBRleImage* img, int x, int y, int unused1, int unused2)
{
    if (img->type > 5 || img->type < 1)
        return false;
    if (buf->flags & 0x200)     // buffer flag 0x200: accept but draw nothing
        return true;
    unsigned short* p = img->data;
    int magic = *p++;
    if (magic != 0x1234)
        return false;
    int w = *p++;
    int h = *p++;
    g_rleW = w;
    g_rleH = h;
    if (!w || !h)
        return true;
    TBRect* clip = &buf->clip;
    int avail = clip->y - y + clip->h;   // rows left above the clip bottom
    if (h > avail) {
        g_rleH = avail;
        h = avail;
        if (h <= 0) {
            g_rleH = 0;
            return true;
        }
    }
    if (clip->Contains(x, y, w, h)) {
        buf->Lock(0);
        g_rleBuf = buf;
        TBBuffer* b = buf;
        TBBuffer* rb = g_rleBuf;
        g_rleDst = b->pixels + x * rb->bpp + y * b->pitch;
        g_rlePitch = rb->pitch;
        if (img->depth == 2) {
            if (!(buf->flags & 0x80)) {
                if (g_shadeBuf)
                    PBArle_DrawShade((unsigned char*)p, h, x, y);
                else
                    PBArle_Draw16((unsigned char*)p, h);
            }
        } else if (buf->bpp == 2) {
            g_rleRemap = img->remap;
            PBArle_DrawRemap((unsigned char*)p, h);
        } else if (!(buf->flags & 0x80)) {
            PBArle_Draw8((unsigned char*)p, h);
        }
        buf->Unlock(0);
        if (buf->surface && (buf->flags & 0x10))   // 0x10: track dirty rects for the screen update
            buf->surface->Add(x, y, w, h, clip);
    }
    return true;
}

// 16-bit runs straight to g_rleDst; h rows.  Pixel 0 in a fill run is transparent (skip).
void __fastcall PBArle_Draw16(unsigned char* src, int h)
{
    __asm {
        cld
        mov esi, src
        mov edi, g_rleDst
        xor eax, eax
    next:
        mov al, [esi]
        add esi, 1
        mov ecx, eax
        and ecx, 0x7f
        je endrow
        or al, al
        jns copy
        mov al, [esi]
        mov ah, [esi + 1]
        add esi, 2
        or eax, eax
        jne fill
        add edi, ecx
        add edi, ecx
        jmp next
    fill:
        mov [edi], al
        mov [edi + 1], ah
        add edi, 2
        dec ecx
        jne fill
        jmp next
    copy:
        mov al, [esi]
        mov ah, [esi + 1]
        mov [edi], al
        mov [edi + 1], ah
        add esi, 2
        add edi, 2
        dec ecx
        jne copy
        jmp next
    endrow:
        mov edi, g_rleDst
        add edi, g_rlePitch
        mov g_rleDst, edi
        sub h, 1
        jne next
    }
}

// Like PBArle_Draw16 but every pixel is scaled by the shade-map value under it; (x, y) locates
// the sprite in the shade map.
void __fastcall PBArle_DrawShade(unsigned char* src, int h, int x, int y)
{
    while (h-- > 0) {
        unsigned short* dst = (unsigned short*)g_rleDst;
        g_rleDst += g_rlePitch;
        int row = y++;
        unsigned char* shade = (unsigned char*)(g_shadeBuf->pitch * row + g_shadeBuf->bpp * x +
                                                g_shadeBuf->pixels);
        while (1) {
            unsigned char c = *src++;
            unsigned char n = c & 0x7f;
            if (!n)
                break;
            if (c & 0x80) {
                unsigned char lo = *src++;
                unsigned char hi = *src++;
                if (lo | hi) {
                    while (n--)
                        *dst++ = PBArle_Shade(lo, hi, *shade++);
                } else {
                    dst += n;
                    shade += n;   // transparent run: the shade mask advances too
                }
            } else {
                while (n--) {
                    unsigned char lo = *src++;
                    unsigned char hi = *src++;
                    *dst++ = PBArle_Shade(lo, hi, *shade++);
                }
            }
        }
    }
}

// Repack 8-bit r/g/b (low 3 bits dropped) into 555.  The 0x200 bit lands above bit 15 and is
// cut off by the 16-bit result.
static inline int ArleRGB16(int r, int g, int b)
{
    return ((((r & ~7) | 0x200) << 5) | (g & ~7)) * 4 | b >> 3;
}

// Scale a 555 pixel (given as its two bytes) by a/256.  a > 0xfa is treated as full brightness
// and returns the pixel unchanged.
unsigned short __fastcall PBArle_Shade(unsigned char lo, unsigned char hi, unsigned char a)
{
    unsigned short c = (unsigned short)((hi << 8) | lo);
    if (a > 0xfa)
        return c;
    int r = ((c >> 7) & 0xf8) * a;
    int g = ((c >> 2) & 0xf8) * a;
    int b = ((c & 0x1f) << 3) * a / 256;
    return ArleRGB16(r / 256, g / 256, b);
}

// 8-bit image to a 16-bit buffer: each index is looked up in g_rleRemap (256 RGB555 entries).
void __fastcall PBArle_DrawRemap(unsigned char* src, int h)
{
    __asm {
        cld
        mov esi, src
        mov edi, g_rleDst
        mov ebx, g_rleRemap
        xor eax, eax
    next:
        mov al, [esi]
        add esi, 1
        mov ecx, eax
        and ecx, 0x7f
        je endrow
        or al, al
        jns copy
        mov al, [esi]
        inc esi
        or eax, eax
        jne fill
        add edi, ecx
        add edi, ecx
        jmp next
    fill:
        mov dl, [ebx + eax*2]
        mov dh, [ebx + eax*2 + 1]
    fill2:
        mov [edi], dl
        mov [edi + 1], dh
        add edi, 2
        dec ecx
        jne fill2
        jmp next
    copy:
        mov al, [esi]
        add edi, 2
        mov dl, [ebx + eax*2]
        add esi, 1
        mov dh, [ebx + eax*2 + 1]
        mov [edi - 2], dl
        mov [edi - 1], dh
        dec ecx
        jne copy
        jmp next
    endrow:
        mov edi, g_rleDst
        add edi, g_rlePitch
        mov g_rleDst, edi
        sub h, 1
        jne next
    }
}

// 8-bit image to an 8-bit buffer: fills are rep stosb, copies rep movsb.
void __fastcall PBArle_Draw8(unsigned char* src, int h)
{
    __asm {
        cld
        mov esi, src
        mov edi, g_rleDst
        xor eax, eax
    next:
        mov al, [esi]
        inc esi
        mov ecx, eax
        and ecx, 0x7f
        je endrow
        or al, al
        jns copy
        mov al, [esi]
        inc esi
        or eax, eax
        jne fill
        add edi, ecx
        jmp next
    fill:
        rep stosb
        jmp next
    copy:
        rep movsb
        jmp next
    endrow:
        mov edi, g_rleDst
        add edi, g_rlePitch
        mov g_rleDst, edi
        sub h, 1
        jne next
    }
}

// RLE resources come through the normal resource loader (complain = true on a missing file).
void* __fastcall PBArle_Load(const char* name)
{
    return ResLoad(name, true);
}

void __fastcall PBArle_Free(void* p)
{
    if (p)
        ResFree(p);
}

// Multi-frame RLE file: dword table of frame offsets at +4.  Decodes the frame over the whole
// of g_zbuf's 16-bit buffer (no clipping, no header).
void __fastcall PBArle_DrawFrame(char* data, int frame)
{
    unsigned char* src = (unsigned char*)(data + ((int*)(data + 4))[frame]);
    g_rleDst = (char*)g_zbuf->m_data;
    g_rlePitch = g_zbuf->m_width * 2;
    PBArle_Draw16(src, g_zbuf->m_height);
}

void __fastcall PBArle_LoadAndDraw(const char* name, int frame)
{
    char* data = (char*)PBArle_Load(name);
    PBArle_DrawFrame(data, frame);
    PBArle_Free(data);
}

// fmt == 0: free the shade map and masks.  Otherwise make sure the 800x600 map exists (starts all
// 0xff), load masks fmt%d for 1..10 once, and if mask is 0..9 apply that mask: each value is
// subtracted from the map (clamped at 0) and the pixel already on the back and front buffers
// is darkened to match.  No-op outside 16-bit mode.  Always dirties the full screen.
void __fastcall PBArle_ShadeMask(const char* fmt, int mask)
{
    if (g_bitDepth != 16)
        return;
    if (!fmt) {
        if (g_shadeBuf)
            delete g_shadeBuf;
        g_shadeBuf = 0;
        for (int i = 0; i < 10; i++) {
            if (g_shadeMasks[i])
                ResFree(g_shadeMasks[i]);
            g_shadeMasks[i] = 0;
        }
        return;
    }
    if (!g_shadeBuf) {
        g_shadeBuf = new TBBuffer(800, 600, 8, 1);
#line 855
        PB_ASSERT(g_shadeBuf, 0);
        g_shadeBuf->Clear(0xff);
    }
    for (int i = 0; i < 10; i++) {
        if (!g_shadeMasks[i])
            g_shadeMasks[i] = ResLoad(PBFormat(fmt, i + 1), true);
    }
    if (mask < 0 || mask >= 10)
        goto done;
    {
        unsigned char* src = (unsigned char*)g_shadeMasks[mask];
        for (int y = 0; y < 600; y++) {
            int x = 0;
            unsigned char* dst = (unsigned char*)g_shadeBuf->pixels + g_shadeBuf->pitch * y;
            while (1) {
                unsigned char c = *src++;
                unsigned char n = c & 0x7f;
                if (!n)
                    break;
                if (c & 0x80) {
                    unsigned char v = *src++;
                    if (v) {
                        while (n--) {
                            unsigned char d = *dst;
                            *dst = d <= v ? 0 : d - v;
                            dst++;
                            PBArle_DarkenPixel(x++, y, v);
                        }
                    } else {
                        dst += n;
                        x += n;
                    }
                } else {
                    while (n--) {
                        unsigned char v = *src++;
                        unsigned char d = *dst;
                        *dst = d <= v ? 0 : d - v;
                        dst++;
                        PBArle_DarkenPixel(x++, y, v);
                    }
                }
            }
        }
    }
done:
    g_backBuf->AddDirty(0, 0, 800, 600, true);
}
// Darken (x, y) on both back and front buffer by mask value a (0 = unchanged).
void __fastcall PBArle_DarkenPixel(int x, int y, unsigned char a)
{
    a = 0xff - a;
    if (g_bitDepth == 16) {
        unsigned short* p = (unsigned short*)(g_backBuf->pixels + g_backBuf->bpp * x +
                                              g_backBuf->pitch * y);
        *p = PBArle_Shade(((unsigned char*)p)[0], ((unsigned char*)p)[1], a);
        p = (unsigned short*)(g_frontBuf->pixels + g_frontBuf->bpp * x + g_frontBuf->pitch * y);
        *p = PBArle_Shade(((unsigned char*)p)[0], ((unsigned char*)p)[1], a);
    }
}
