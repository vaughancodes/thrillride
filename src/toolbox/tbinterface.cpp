// TBInterface: loads a set of buttons from an "ITF" chunk file (0x438ab0-0x4391a0).
// Every interface gets a group id (a multiple of 100); its buttons are added to the global
// hotspot list tagged with that id, and the interface's art comes from one TBAnim named in
// the file. Button type numbers in the file select the TBIButton subclass (CreateButton).
#include <windows.h>
#include "toolbox/tbinterface.h"
#include "toolbox/tbbfile.h"
#include "toolbox/tbanim.h"
#include "toolbox/tbextern.h"

extern int g_tbBitmapError;   // 0x48da98 (Toolbox error code)

// Button classes implemented elsewhere (only what CreateButton needs).
class TBIWinEditButton : public TBIButton {      // vtable 0x467a9c (toolbox2)
public:
    TBIWinEditButton(TBInterface* itf, int type, TBFile* file);   // 0x44f240
    char m_pad[0x9c - 0x84];
};
class TBIListBox : public TBIButton {            // 0x104 bytes (toolbox2)
public:
    TBIListBox(TBInterface* itf, int type, TBFile* file);         // 0x453f90
    char m_pad[0x104 - 0x84];
};
class TBIStringListBox : public TBIButton {      // 0x150 bytes (toolbox2)
public:
    TBIStringListBox(TBInterface* itf, int type, TBFile* file);   // 0x451fe0
    char m_pad[0x150 - 0x84];
};
class TBIScrollBar : public TBIButton {          // vtable 0x467ad4 (toolbox2)
public:
    TBIScrollBar(TBInterface* itf, int type, TBFile* file);       // 0x450a00
    char m_pad[0x128 - 0x84];
};

// vtable 0x467918
class TBIScrollBarBuddy {
public:
    virtual void SetScrollPos() = 0;
    virtual void GetScrollPos() = 0;
    virtual void GetScrollRange() = 0;
    virtual int GetPageSize() { return 0; }
    virtual void Resize(int, int) {}
};

// vtables 0x4678e4 / 0x4678cc, size 0x11c (toolbox1 F4)
class TBIEditButton : public TBIButton, public TBIScrollBarBuddy {
public:
    TBIEditButton(TBInterface* itf, int type, TBFile* file);      // 0x43a350
    ~TBIEditButton();                                             // 0x43a660
    virtual void Draw();                                          // 0  0x43aeb0
    virtual unsigned int OnEvent(unsigned int flags);             // 1  0x43aa30
    virtual int OnFocus(int how);                                 // 3  0x43b660
    virtual bool Save(TBFile* file);                              // 10 0x43b3b0
    virtual void SetScrollPos();                                  // 0x43de60 (TBIScrollBarBuddy)
    virtual void GetScrollPos();                                  // 0x43de80
    virtual void GetScrollRange();                                // 0x43de90
    virtual int GetPageSize();                                    // 0x43dec0
    virtual void Resize(int, int);                                // 0x43ded0
    void ModifyStyle(int bits, int mode);                         // 0x43c580
    void SetMargins(int l, int t, int r, int b);                  // 0x43c4b0
    char m_pad88[0xc0 - 0x88];
    int m_textBack;                                               // +0xc0 m_textColor.back (-1 = see-through)
    char m_padc4[0x11c - 0xc4];
};

// vtables 0x4677dc / 0x4677c4
class TBITextBox : public TBIEditButton {
public:
    TBITextBox(TBInterface* itf, int type, TBFile* file) : TBIEditButton(itf, type, file)
    {
        if (!file) {
            ModifyStyle(6, 1);
            SetMargins(0, 0, 0, 0);
            m_textBack = -1;
        }
    }
};

// FUNCTION: PINBALL 0x00438ab0
TBInterface::TBInterface()
{
    memset(&m_id, 0, 12 * sizeof(int));
}

// Virtual so a game interface can supply its own button classes. Type 0 is a user-drawn
// button; unknown types log an error and fall back to that.
// FUNCTION: PINBALL 0x00438ae0
TBIButton* TBInterface::CreateButton(int type, TBFile* file)
{
    switch (type) {
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
    case 7:
    case 0xc:
        return new TBIPushButton(this, type, file);
    case 0:
        return new TBIUserButton(this, 0, file);
    case 4:
        return new TBIWinEditButton(this, 4, file);
    case 8:
        return new TBIListBox(this, 8, file);
    case 9:
        return new TBIStringListBox(this, 9, file);
    case 10:
        return new TBIScrollBar(this, 10, file);
    case 0xb:
        return new TBIEditButton(this, 0xb, file);
    case 0xd:
        return new TBITextBox(this, 0xd, file);
    default:
        TBError("TBInterface::CreateButton()\nButton type %d is unsupported.", type);
        g_tbBitmapError = 0xb;      // unsupported button type
        return new TBIUserButton(this, 0, file);
    }
}

TBAnim* __fastcall TBLoadAnim(const char* name, void* unused);  // 0x431100

static inline int TBReadValue(TBFile& f, int n)
{
    int v;
    f.Get(&v, n);
    return v;
}

// File layout: "ITF:" chunk starting either with the "TB" signature or with an "ITF:INF:"
// subchunk; then u16 version, anim file name, u16 button count, (version >= 2005) palette
// colour indices, then one "ITF:BTN:" chunk per button (version >= 2000; older files have a
// u16 table instead, skipped). Versions above 2006 are rejected.
// flags 1/2: make the button coordinates relative to the interface's top-left corner.
// Returns the group id, or 0 on failure.
// FUNCTION: PINBALL 0x00438d00
unsigned int TBInterface::Load(const char* path, unsigned int flags)
{
    TBBFile file;
    int ok = 1;
    if (file.Open(path, "rb")) {
        if (file.FindChunk("ITF:", 0)
            && (((char)TBReadValue(file, 1) == 'T' && (char)TBReadValue(file, 1) == 'B')
                || file.FindChunk("ITF:INF:", 0))) {
            g_tbInterfaceVersion = (unsigned short)TBReadValue(file, 2);
            char name[300];
            file.ReadString(name, 300);
            int count = (unsigned short)TBReadValue(file, 2);
            if (g_tbInterfaceVersion >= 2005) {
                int n;
                if (g_tbInterfaceVersion >= 2006) {
                    n = (short)TBReadValue(file, 2);
                } else {
                    n = 4;
                }
                for (int i = 0; i < n; i++) {
                    m_colors[i] = (short)TBReadValue(file, 2);
                }
            }
            if (g_tbInterfaceVersion > 2006) {
                g_tbBitmapError = 0xc;      // file version too new
            } else {
                m_anim = TBLoadAnim(name, 0);
                m_id = g_tbInterfaceNextId += 100;
                if (g_tbInterfaceVersion < 2000)
                    file.Seek(count * 2, 1);
                for (; count; count--) {
                    if (g_tbInterfaceVersion >= 2000 && !file.FindChunk("ITF:BTN:", 0))
                        break;
                    TBIButton* b = CreateButton((unsigned short)TBReadValue(file, 2), &file);
                    if (!b)
                        return 0;
                    b->m_group = m_id;
                    b->m_interface = this;
                    b->m_flags |= TBHS_BUTTON;
                    if (!b->m_next && !TBHotspotAdd(b))
                        ok = 0;
                }
                if (flags & 1)
                    flags |= 2;
                TBHotspot* list = TBHotspotCollect(g_tbHotspots, m_id, 0);
                int minY = 7777;    // "big" sentinel for the bounding box
                int minX = 7777;
                int maxY = 0;
                int maxX = 0;
                TBHotspot* h;
                for (h = list; h; h = h->m_link) {
                    if (h->x < minX)
                        minX = h->x;
                    if (h->w + h->x > maxX)
                        maxX = h->w + h->x;
                    if (h->y < minY)
                        minY = h->y;
                    if (h->h + h->y > maxY)
                        maxY = h->h + h->y;
                }
                if (flags & 2) {
                    for (h = list; h; h = h->m_link) {
                        h->x -= minX;
                        h->y -= minY;
                    }
                    maxX -= minX;
                    maxY -= minY;
                    minY = 0;
                    minX = 0;
                }
                m_bounds.x = minX;
                m_bounds.y = minY;
                m_bounds.w = maxX - minX;
                m_bounds.h = maxY - minY;
                return ok ? m_id : 0;
            }
        } else {
            g_tbBitmapError = 2;            // not an interface file
        }
    }
    return 0;
}

// Removes and deletes all of this interface's buttons and releases its anim. The id counter
// only goes back down if this was the most recently loaded interface.
// FUNCTION: PINBALL 0x00439040
void TBInterface::Unload()
{
    if (m_id) {
        TBHotspot* next = TBHotspotRemove(0, m_id);
        if (next) {
            TBHotspot* h = next;
            do {
                next = h->m_next;
                delete (TBIButton*)h;
                h = next;
            } while (next);
            if (m_anim)
                m_anim->Remove();
            if (m_id == g_tbInterfaceNextId)
                g_tbInterfaceNextId -= 100;
            memset(&m_id, 0, 12 * sizeof(int));
        }
    }
}

// FUNCTION: PINBALL 0x004390a0
void TBInterface::LoadAnim()
{
    if (m_anim)
        m_anim->Load(TBANIM_ALL);
}

// FUNCTION: PINBALL 0x004390c0
void TBInterface::Move(int dx, int dy)
{
    if (dx || dy) {
        for (TBHotspot* h = TBHotspotCollect(g_tbHotspots, m_id, 0); h; h = h->m_link)
            if (h->m_flags & TBHS_BUTTON)
                ((TBIButton*)h)->Move(dx, dy, true);
    }
}

// FUNCTION: PINBALL 0x00439110
void TBInterface::SetBuffer(TBBuffer* buf)
{
    for (TBHotspot* h = TBHotspotFind(0, m_id); h && h->m_group == m_id; h = h->m_next)
        h->m_buffer = buf;
    m_buffer = buf;
}

// DECOMP: scalar deleting destructor of TBITextBox (implicit ~TBITextBox -> ~TBIEditButton), emitted
// here because CreateButton news a TBITextBox.
// FUNCTION: PINBALL 0x00439150
// SYMBOL: ??_GTBITextBox@@UAEPAXI@Z
