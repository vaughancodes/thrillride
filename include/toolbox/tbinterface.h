// TBInterface: a set of TBIButtons loaded from an "ITF" chunked file (owned by toolbox1/F3).
#ifndef TOOLBOX_TBINTERFACE_H
#define TOOLBOX_TBINTERFACE_H

#include "toolbox/tbbutton.h"

// size 0x34
class TBInterface {
public:
    TBInterface();
    virtual TBIButton* CreateButton(int type, TBFile* file);       // 0
    virtual int Reserved1(int) { return 0; }                       // 1 (folded; never overridden or called)
    virtual int Reserved2(int) { return 0; }                       // 2 (folded; never overridden or called)

    unsigned int Load(const char* path, unsigned int flags);       // returns group id
    void Unload();
    void LoadAnim();                                               // (m_anim->Load(all))
    void Move(int dx, int dy);
    void SetBuffer(TBBuffer* buf);

    unsigned int m_id;        // +0x04 group id (multiples of 100)
    int m_pad08;              // +0x08 (only zeroed by the ctor)
    TBBuffer* m_buffer;       // +0x0c
    TBAnim* m_anim;           // +0x10
    TBRect m_bounds;          // +0x14
    int m_colors[4];          // +0x24
};

extern unsigned int g_tbInterfaceNextId;
extern int g_tbInterfaceVersion;          // file version, e.g. 2005

#endif
