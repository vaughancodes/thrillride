// Interface list boxes. TBIListBox is the generic part (tbilistbox.cpp, a separate unit):
// selection, focus and hover ("hot") item, marks for range selection, top item and scrolling
// (it is also a scroll-bar buddy); most item calls are stubs there. TBIStringListBox stores the items (TBListString: text,
// data, height, state flags) and draws them with a text control (GDI font .tbf or bitmap
// font .tbb). Item state bits: 1 focus, 2 hot, 4 selected, 0x10 needs redraw (0x40 together
// with 0x10: something changed since the last draw). m_style: 1 multi-select, 4 sorted
// (m_sortOrder = 1 ascending, -1 descending).
#include "toolbox2/tblistbox.h"
#include "toolbox2/tbtextctl.h"

unsigned int __fastcall TBStrLen(const char* s);                          // 0x004330f0
int __fastcall TBStrCmp(const char* a, const char* b);           // 0x00433210
int __fastcall TBStrNICmp(const char* a, const char* b, int n);  // 0x004331a0

extern int g_tbError;   // 0x0048da98 (4: write failed)

// Font resource (toolbox1 TBFont); only what the list box calls.
class TBIFont {
public:
    virtual void Release();                    // 0
    const char* GetPath();                     // 0x0043ef10 (TBResource::GetPath)
    static TBIFont* __fastcall Load(const char* name);   // 0x00435d90
};

// vtable 0x004668ac (toolbox1's TBFontTextControl).
class TBFontTextControl : public TBTextControl {
public:
    TBFontTextControl(const char* text, unsigned int flags, TBIFont* font)
        : TBTextControl(text, flags) { m_font = font; }
    virtual int GetTextWidth(const char* s, unsigned int len, int unused);
    virtual int GetTextHeight(const char* s, unsigned int len);
    virtual void DrawString(const char* s, int x, int y, unsigned int len);
    TBIFont* m_font;   // +0x20
};

char* __fastcall TBRelativePath(const char* base, const char* path);   // 0x004568b0
char* __fastcall TBPathExt(const char* path);                          // 0x00456a50
char* __fastcall TBPathFileName(const char* path);                     // 0x0044aac0
extern void* g_tbPalette;                                              // 0x00489b04

// File data after the TBIListBox part: u32 version, u32 text flags, five fg/bg colour pairs,
// u32 text control flags, then the font file name. Text flags & 7 == 3: GDI font, 5: bitmap font.
// FUNCTION: PINBALL 0x00451fe0
TBIStringListBox::TBIStringListBox(int itf, int type, TBFile* file)
    : TBIListBox(itf, type, file), m_items(5)
{
    Init();
    if (file) {
        int v;
        char name[300];
        file->Read(&v, 4);
        file->Read(&v, 4);
        m_textFlags = v;
        file->Read(&v, 4);
        m_normalColor.fg = v;
        file->Read(&v, 4);
        m_normalColor.bg = v;
        file->Read(&v, 4);
        m_selColor.fg = v;
        file->Read(&v, 4);
        m_selColor.bg = v;
        file->Read(&v, 4);
        m_focusColor.fg = v;
        file->Read(&v, 4);
        m_focusColor.bg = v;
        file->Read(&v, 4);
        m_selFocusColor.fg = v;
        file->Read(&v, 4);
        m_selFocusColor.bg = v;
        file->Read(&v, 4);
        m_hotColor.fg = v;
        file->Read(&v, 4);
        m_hotColor.bg = v;
        file->Read(&v, 4);
        file->ReadString(name, 0);
        if ((m_textFlags & 7) == 3)
            SetTextControl(new TBFontTextControl(0, 7, 0), name);
        else if ((m_textFlags & 7) == 5)
            SetTextControl(new TBBitmapTextControl(0, 7), name);
        if (m_text) {
            m_textFlags |= 1;
            m_text->m_flags = v;
        }
    }
    Nop();
}

// FUNCTION: PINBALL 0x00452250
TBIStringListBox::~TBIStringListBox()
{
    SetTextControl(0, 0);
}

// Inline setters (stand-ins for the original's accessors): MSVC6 /O2 stops inlining once the
// caller has spent its inline budget, and six inline calls after the Clear are what leave
// TBArray<TBListString>::Decrement (0x453e60) out of line here, as in the original (Reset and
// the dtor, with no other inline calls, inline it).
static inline void SetListColor(TBIListColor* c, int fg) { c->fg = fg; }
static inline void SetDestroy(TBListStringArray* a, void (__fastcall* f)(TBListString*, bool))
{
    a->m_destroy = f;
}

// Reset to defaults: no text control, empty item list (DestroyItem frees each item's text),
// default colours (fg of the five pairs).
// DECOMP: the setter calls are needed for the inlining decision above (fewer than six inline
// DECOMP: calls after Clear inline Decrement); the m_style update last gives the store order.
// FUNCTION: PINBALL 0x00452460
void TBIStringListBox::Init()
{
    memset(&m_text, 0, 8);   // m_text, m_textFlags (the original clears both through one lea)
    m_items.Clear();
    SetDestroy(&m_items, DestroyItem);
    SetListColor(&m_normalColor, 0x1000000);
    SetListColor(&m_selColor, 0x10000a4);
    SetListColor(&m_focusColor, 0x1a4a4a4);
    SetListColor(&m_selFocusColor, 0x10000ff);
    SetListColor(&m_hotColor, -1);
    m_style |= 0x10;
}

// FUNCTION: PINBALL 0x00452530
int TBIStringListBox::Save(TBFile* file)
{
    const char* path = 0;
    m_textFlags &= ~6;   // recompute the font type bits from the control
    if (m_textFlags & 1) {
        if (dynamic_cast<TBFontTextControl*>(m_text)) {
            m_textFlags |= 2;
            if (((TBFontTextControl*)m_text)->m_font)
                path = ((TBFontTextControl*)m_text)->m_font->GetPath();
        }
        if (dynamic_cast<TBBitmapTextControl*>(m_text) && ((TBBitmapTextControl*)m_text)->m_table)
            path = ((TBBitmapTextControl*)m_text)->m_table->GetPath();
    }
    TBIListBox::Save(file);
    {
        int v = 1000;
        file->Write(&v, 4);
    }
    {
        int v = m_textFlags;
        file->Write(&v, 4);
    }
    {
        int v = m_normalColor.fg;
        file->Write(&v, 4);
    }
    {
        int v = m_normalColor.bg;
        file->Write(&v, 4);
    }
    {
        int v = m_selColor.fg;
        file->Write(&v, 4);
    }
    {
        int v = m_selColor.bg;
        file->Write(&v, 4);
    }
    {
        int v = m_focusColor.fg;
        file->Write(&v, 4);
    }
    {
        int v = m_focusColor.bg;
        file->Write(&v, 4);
    }
    {
        int v = m_selFocusColor.fg;
        file->Write(&v, 4);
    }
    {
        int v = m_selFocusColor.bg;
        file->Write(&v, 4);
    }
    {
        int v = m_hotColor.fg;
        file->Write(&v, 4);
    }
    {
        int v = m_hotColor.bg;
        file->Write(&v, 4);
    }
    {
        int v = m_text ? m_text->m_flags : 0;
        file->Write(&v, 4);
    }
    file->WriteString(TBRelativePath(0, path), 0);   // font path relative to the current dir
    return g_tbError != 4;
}

// Replaces the text control, releasing what the old one owned (m_textFlags: 1 control,
// 2 font, 4 bitmap table). With ctl null a control is created from name's extension (".tbf" GDI
// font, ".tbb" bitmap font). The font is loaded by full name, then by file name alone.
// FUNCTION: PINBALL 0x00452740
void TBIStringListBox::SetTextControl(TBTextControl* ctl, const char* name)
{
    if (m_text) {
        if ((m_textFlags & 2) && dynamic_cast<TBFontTextControl*>(m_text) &&
            ((TBFontTextControl*)m_text)->m_font)
            ((TBFontTextControl*)m_text)->m_font->Release();
        if ((m_textFlags & 4) && dynamic_cast<TBBitmapTextControl*>(m_text) &&
            ((TBBitmapTextControl*)m_text)->m_table)
            ((TBBitmapTextControl*)m_text)->m_table->Release();
        if (m_textFlags & 1) {
            if (m_text)
                delete m_text;
            m_text = 0;
        }
    }
    m_textFlags &= ~7;
    m_text = ctl;
    if (!ctl && !TBStrCmp(TBPathExt(name), ".tbf")) {
        m_text = new TBFontTextControl(0, 7, 0);
        m_textFlags |= 1;
    } else if (!m_text && !TBStrCmp(TBPathExt(name), ".tbb")) {
        m_text = new TBBitmapTextControl(0, 7);
        m_textFlags |= 1;
    }
    if (m_text && !(m_text->m_flags & 0x38))   // none of 0x08/0x10/0x20 set: default to 8
        m_text->m_flags |= 8;
    if (!name)
        return;
    if (dynamic_cast<TBFontTextControl*>(m_text)) {
        TBIFont* f = TBIFont::Load(name);
        if (!f)
            f = TBIFont::Load(TBPathFileName(name));
        if (f) {
            ((TBFontTextControl*)m_text)->m_font = f;
            m_textFlags |= 2;
        }
    }
    if (dynamic_cast<TBBitmapTextControl*>(m_text)) {
        TBBitmapTable* t = TBBitmapTable::Load(name, g_tbPalette);
        if (!t) {
            t = TBBitmapTable::Load(TBPathFileName(name), g_tbPalette);
            if (!t)
                return;
        }
        ((TBBitmapTextControl*)m_text)->m_table = t;
        m_textFlags |= 4;
    }
}

// TBArray destroy callback: frees the item's _strdup'ed text.
// FUNCTION: PINBALL 0x00452990
void __fastcall TBIStringListBox::DestroyItem(TBListString* e, bool create)
{
    if (!create && e->text)
        free(e->text);
}

// FUNCTION: PINBALL 0x004529b0
TBListString* TBIStringListBox::GetItem(int i)
{
    return &m_items[i];
}

// FUNCTION: PINBALL 0x004529f0
void TBIStringListBox::Reset()
{
    TBIListBox::Reset();
    m_items.Clear();
}

// Add a string: in a sorted list the position is found by binary search, else it is appended.
// Inserts through InsertString. Returns its result.
// FUNCTION: PINBALL 0x00452af0
int TBIStringListBox::AddString(int text, int data)
{
    int pos = m_count;
    if ((m_style & 4) && m_sortOrder && pos) {
        int hi = m_count;
        int lo = 0;
        pos = hi / 2;
        while (lo < hi) {
            int c = TBStrCmp((const char*)text, GetItemText(pos));
            if (c == 0)
                break;
            if ((c > 0) == (m_sortOrder == 1))
                lo = pos + 1;
            else
                hi = pos;
            pos = (hi + lo) / 2;
        }
    }
    return InsertString(pos, text, data);
}

extern char g_tbEmptyString[];      // 0x00477f68

// Insert a copy of the string at index i (0..count). Returns i, or -1 if i is out of range.
// FUNCTION: PINBALL 0x00452b90
int TBIStringListBox::InsertString(int i, int text, int data)
{
    if (i < 0 || i > m_count)
        return -1;
    TBListString e;
    memset(&e, 0, sizeof(e));
    e.flags = 0;   // DECOMP: redundant, but it is what keeps the flags/text/data zero stores
    e.text = _strdup(text ? (const char*)text : g_tbEmptyString);
    e.data = data;
    m_items.Insert(i, e);
    m_dirty = 1;
    m_redraw = true;
    m_count++;
    if (m_top < 0)
        m_top = 0;
    return i;
}

// Delete item i, keeping the top item and (single-select) the selection in range.
// FUNCTION: PINBALL 0x00452f30
bool TBIStringListBox::DeleteString(int i)
{
    if (i >= 0 && i < m_count) {
        m_items.Remove(i);
        int n = m_count - 1;
        m_dirty = 1;
        m_redraw = true;
        m_count = n;
        if (m_top + m_visible > n) {
            m_top = n - m_visible < 0 ? 0 : n - m_visible;
        }
        if (m_top >= n)
            m_top--;
        if (!(m_style & 1)) {
            if (GetCurrent() >= m_count)
                Select(m_count - 1, 1);
        }
        return true;
    }
    return false;
}

// FUNCTION: PINBALL 0x00453090
int TBIStringListBox::SetItemData(int i, int data)
{
    if (i >= 0 && i < m_count) {
        TBListString* it = GetItem(i);
        int old = it->data;
        it->data = data;
        return old;
    }
    return -1;
}

// FUNCTION: PINBALL 0x004530c0
int TBIStringListBox::GetItemData(int i)
{
    if (i >= 0 && i < m_count)
        return GetItem(i)->data;
    return -1;
}

// FUNCTION: PINBALL 0x004530f0
int TBIStringListBox::SetItemHeight(int i, int h)
{
    if (i >= 0 && i < m_count) {
        GetItem(i)->height = h;
        return 1;
    }
    if (i == -1)
        return TBIListBox::SetItemHeight(i, h);
    return 0;
}

// Per-item height if set, else the list's item height, else the text control's line height.
// FUNCTION: PINBALL 0x00453130
int TBIStringListBox::GetItemHeight(int i)
{
    if (i >= 0 && i < m_count) {
        TBListString* it = GetItem(i);
        if (it->height)
            return it->height;
        if (!m_itemHeight && m_text)
            return m_text->GetTextHeight(GetItemText(i), -1);
    }
    return m_itemHeight;
}

// Stores the item's own flags (focus/hot live in TBIListBox) and invalidates it when the
// selection bit changes. Returns old flags. i == -1 applies to the list itself.
// FUNCTION: PINBALL 0x00453190
unsigned int TBIStringListBox::SetItemState(int i, unsigned int s)
{
    if (g_tbListBoxNoRedraw)
        return s;
    if (i >= 0 && i < m_count) {
        TBListString* it = GetItem(i);
        unsigned int old = it->flags;
        it->flags = s & ~3;
        if (!(m_style & 1))
            it->flags &= ~4;
        if ((s == 0 || (m_style & 1)) && ((it->flags ^ s) & 4))
            it->flags |= 0x10;
        if ((it->flags & 0x10) && m_dirty == 0 && !(m_flags & 0x800)) {
            g_tbListBoxNoRedraw++;
            InvalidateItem(i);
            g_tbListBoxNoRedraw--;
        }
        return TBIListBox::SetItemState(i, s) | old;
    }
    if (i == -1)
        return TBIListBox::SetItemState(-1, s);
    return -1;
}

// FUNCTION: PINBALL 0x00453270
unsigned int TBIStringListBox::GetItemState(int i)
{
    unsigned int s = -1;
    if (i >= -1 && i < m_count) {
        s = TBIListBox::GetItemState(i) & ~0x50;
        if (i >= 0)
            s |= GetItem(i)->flags;
    }
    return s;
}

// Set the text of item i (copied; null = "").
// FUNCTION: PINBALL 0x004532b0
bool TBIStringListBox::SetItemText(int i, int text)
{
    if (i >= 0 && i < m_count) {
        TBListString* it = GetItem(i);
        free(it->text);
        it->text = _strdup(text ? (const char*)text : "");
        InvalidateItem(i);
        return true;
    }
    return false;
}

// FUNCTION: PINBALL 0x00453310
const char* TBIStringListBox::GetItemText(int i)
{
    if (i >= 0 && i < m_count)
        return GetItem(i)->text;
    return 0;
}

// sel: 1 select, 0 deselect, < 0 toggle. Multi-select lists keep the bit per item.
// Returns whether it was selected before.
// FUNCTION: PINBALL 0x00453340
bool TBIStringListBox::Select(int i, int sel)
{
    if (i < 0 || i >= m_count)
        return false;
    TBListString* it = GetItem(i);
    int was;
    if ((it->flags & 4) || IsSelected(i))
        was = 1;
    else
        was = 0;
    if (sel < 0)
        sel = was == 0;
    TBIListBox::Select(i, sel);
    if (m_style & 1)
        it->flags = (it->flags & ~4) | (sel ? 4 : 0);
    if (was != sel)
        it->flags |= 0x10;
    return was != 0;
}

// FUNCTION: PINBALL 0x004533f0
void TBIListBox::SelectPrefix(const char* s, int sel, int start)
{
    Select(FindPrefix(s, start), sel);
}

// FUNCTION: PINBALL 0x00453420
bool TBIStringListBox::IsSelected(int i)
{
    bool r = TBIListBox::IsSelected(i);
    if (!r && i >= 0 && i < m_count)
        r = (GetItem(i)->flags >> 2) & 1;
    return r;
}

// FUNCTION: PINBALL 0x00453460
int __cdecl TBIStringListBox::CompareUp(const void* a, const void* b)
{
    return TBStrCmp(((const TBListString*)a)->text, ((const TBListString*)b)->text);
}

// FUNCTION: PINBALL 0x00453480
int __cdecl TBIStringListBox::CompareDown(const void* a, const void* b)
{
    return TBStrCmp(((const TBListString*)b)->text, ((const TBListString*)a)->text);
}

// order: 1 ascending, -1 descending, -2 the list's own order (m_sortOrder). Returns false otherwise.
// FUNCTION: PINBALL 0x004534a0
bool TBIStringListBox::Sort(int order)
{
    if (order == -2)
        order = m_sortOrder;
    switch (order) {
    case -1:
        m_items.m_compare = CompareDown;
        m_items.Sort();
        break;
    case 1:
        m_items.m_compare = CompareUp;
        m_items.Sort();
        break;
    default:
        return false;
    }
    m_dirty = 1;
    m_redraw = true;
    return true;
}

char* __fastcall TBStrChr(const char* s, char c);         // 0x00433310

// Item -1: the background (colour pair 0's bg, or the interface behind). Item -2: a column
// separator line at x (pair 0's fg). Items: state bits 1/2/4 pick the colour pair (a pair whose
// fg is -1 drops its bit), 0x40 fills the background first; the text is drawn through the text
// control, per tab-separated column (aligned by column flags 0x10 centre / 0x20 right, clipped
// to the column) with separators between columns in style 0x40 (column flag 2: none).
// DECOMP: wave 18 (0.774 -> 0.944): cx is the dead parameter x (the original keeps it in x's
// DECOMP: stack slot), tf is masked to 0x81 right after the flag change, and the r/clip field store
// DECOMP: orders plus the `(void)y;` come from permute --regs. Wave 21 (0.944 -> 0.961): the colour
// DECOMP: pair is picked by a struct copy (`col = m_focusColor;`), so the fg == -1 tests are not CSE'd
// DECOMP: with the case loads: they compare memory and -1 goes to ebx (compiler_rules C2). Left: the
// DECOMP: bg/fg load order in the cases (orig loads bg first), r store order, the tf copy register.
// DECOMP: Wave 22: r in its own block shares the i == -2 line's stack slot as in the original.
// DECOMP: Wave 24 (0.972 -> 0.976): th/ty locals for m_text->m_h/m_y give the original's r block
// DECOMP: (m_text loaded first, stores y, w, h, x). Left: the case copies load bg before fg in the
// DECOMP: original (struct copy order), and `lea ebp,[ecx+edx]` operand order in the inlined TBIClipRect.
// DECOMP: Wave 26 (0.976 -> 0.981): per-field case reads, bg first, fg through a volatile read (no CSE
// DECOMP: with the fg == -1 tests, which stay memory compares against ebx = -1). Left: the lea only.
// DECOMP: Wave 28 (0.981 -> match): `(void)cr.m_x;` after the first column's `cr = clip` copy (an early
// DECOMP: reference to m_x) gives `lea ebp,[m_w + m_x]` in the inlined TBIClipRect; the old
// DECOMP: `(void)clip.m_w;` stand-in is then unnecessary.
// FUNCTION: PINBALL 0x004535b0
bool TBIStringListBox::DrawItem(int i, int x, int y, unsigned int state)
{
    int tw;
    unsigned int c;
    if (i == -1) {
        if (m_normalColor.bg != -1) {
            unsigned int f = m_buffer->SetFlags(8);
            unsigned int c = m_buffer->SetColor(m_normalColor.bg);
            m_buffer->FillRect((TBIListRect*)this);
            if (!f)
                m_buffer->ClearFlags(8);
            m_buffer->SetColor(c);
            return true;
        }
        TBButtonRedrawRect(m_id, this, 0);
        return true;
    }
    if (i == -2) {
        if (m_normalColor.fg != -1) {
            c = m_buffer->SetColor(m_normalColor.fg);
            RECT line;
            line.left = x;
            line.top = y;
            line.right = x;
            line.bottom = m_h + m_y - 1;
            m_buffer->DrawLine(&line);
            m_buffer->SetColor(c);
        }
        return true;
    }
    if (!m_text || i < 0 || i >= m_count)
        return false;
    {   // r's own scope: it shares the i == -2 line's stack slot, as in the original
    TBIListRect r;
    m_text->m_text = GetItem(i)->text;
    m_text->m_x = x;
    m_text->m_y = y;
    m_text->m_w = m_w;
    (void)y;
    m_text->m_h = GetItemHeight(i);
    int th = m_text->m_h;   // named reads: m_text is loaded before m_x and r's stores come late
    int ty = m_text->m_y;
    r.m_x = m_x;
    r.m_h = th;
    r.m_y = ty;
    r.m_w = m_w;
    if (m_hotColor.fg == -1)
        state &= ~2;
    if (m_focusColor.fg == -1)
        state &= ~1;
    if (m_selColor.fg == -1)
        state &= ~4;
    // DECOMP: stand-in (wave 26): the original reads each pair bg first, and its fg read is not
    // DECOMP: CSE'd with the fg == -1 test above; only a volatile read reproduces that so far.
    int bg, fg;
    switch (state & 7) {
    case 0: bg = m_normalColor.bg; fg = *(const volatile int*)&m_normalColor.fg; break;
    case 1: bg = m_focusColor.bg; fg = *(const volatile int*)&m_focusColor.fg; break;
    case 4: bg = m_selColor.bg; fg = *(const volatile int*)&m_selColor.fg; break;
    case 5: bg = m_selFocusColor.bg; fg = *(const volatile int*)&m_selFocusColor.fg; break;
    default: bg = m_hotColor.bg; fg = *(const volatile int*)&m_hotColor.fg; break;
    }
    if (state & 0x40) {
        if (bg != -1) {
            unsigned int f = m_buffer->SetFlags(8);
            unsigned int c = m_buffer->SetColor(bg);
            m_buffer->FillRect(&r);
            if (!f)
                m_buffer->ClearFlags(8);
            m_buffer->SetColor(c);
        } else
            TBButtonRedrawRect(m_id, &r, 0);
    }
    if (fg != -1) {
        TBIBuffer* cur = TBIBuffer::SetCurrent(m_buffer);
        unsigned int c = m_buffer->SetColor(fg);
        unsigned int tf = m_text->m_flags & 0x81;
        m_text->m_flags |= 0x80;
        m_text->m_flags &= ~1;
        if (!m_columns.m_count)
            m_text->Draw();
        else {
            TBIListRect clip;
            clip.m_h = clip.m_w = clip.m_y = clip.m_x = 0;
            m_buffer->GetClip((RECT*)&clip);
            x = m_text->m_x;
            const char* s = m_text->m_text;
            for (int col = 0; col < m_columns.m_count; col++) {
                if (!*s)
                    break;
                const char* tab = TBStrChr(s, 9);
                int len;
                if (tab)
                    len = tab - s;
                else
                    len = TBStrLen(s);
                unsigned int cf;
                cf = m_columns[col].flags;
                int cw = m_columns[col].width;
                tw = m_text->GetTextWidth(s, len, 1);
                if (m_style & 0x40)
                    cw -= 8;
                if (cw > 0) {
                    int tx = x;
                    if (cf & 0x10)
                        tx = (cw - tw) / 2 + x;
                    else if (cf & 0x20)
                        tx = cw - tw + x;
                    TBIListRect cr = clip;
                    (void)cr.m_x;  // DECOMP: stand-in (wave 28): early reference ranks m_w first in the w + x clip sum
                    TBIClipRect(cr, x, clip.m_y, cw, clip.m_h);
                    if (cr.m_w >= 0 && cr.m_h >= 0)
                        m_buffer->SetClip((RECT*)&cr);
                    m_text->DrawString(s, tx, m_text->m_y, len);
                }
                x += cw;
                if (m_style & 0x40)
                    x += 8;
                if (tab)
                    s = tab + 1;
                else
                    s += len;
                if ((m_style & 0x40) && !(cf & 2)) {
                    TBIListRect cr = clip;
                    TBIClipRect(cr, r.m_x, r.m_y, r.m_w, r.m_h);
                    TBIClipRect(cr, x - 8, r.m_y, 8, r.m_h);
                    if (cr.m_w >= 0 && cr.m_h >= 0) {
                        m_buffer->SetClip((RECT*)&cr);
                        DrawItem(-2, x - 4, y, 0);
                    }
                }
            }
            m_buffer->SetClip((RECT*)&clip);
        }
        m_text->m_flags &= ~0x81;
        m_text->m_flags |= tf;
        TBIBuffer::SetCurrent(cur);
        m_buffer->SetColor(c);
    }
    }
    return true;
}

// FUNCTION: PINBALL 0x00453f70
// SYMBOL: ??_GTBIStringListBox@@UAEPAXI@Z

