// TBInterface: a set of TBIButtons loaded from an "ITF" chunked file (owned by toolbox1/F3).
#ifndef TOOLBOX_TBINTERFACE_H
#define TOOLBOX_TBINTERFACE_H

#include "toolbox/tbbutton.h"

// vtable 0x46681c, size 0x34
class TBInterface {
public:
    TBInterface();                                                 // 0x438ab0
    virtual TBIButton* CreateButton(int type, TBFile* file);       // 0  0x438ae0
    virtual int Reserved1(int) { return 0; }                       // 1  (folded 0x455270; never overridden or called)
    virtual int Reserved2(int) { return 0; }                       // 2  (folded 0x455270; never overridden or called)

    unsigned int Load(const char* path, unsigned int flags);       // 0x438d00 returns group id
    void Unload();                                                 // 0x439040
    void LoadAnim();                                               // 0x4390a0 (m_anim->Load(all))
    void Move(int dx, int dy);                                     // 0x4390c0
    void SetBuffer(TBBuffer* buf);                                 // 0x439110

    unsigned int m_id;        // +0x04 group id (multiples of 100)
    int m_pad08;              // +0x08 (only zeroed by the ctor)
    TBBuffer* m_buffer;       // +0x0c
    TBAnim* m_anim;           // +0x10
    TBRect m_bounds;          // +0x14
    int m_colors[4];          // +0x24
};

extern unsigned int g_tbInterfaceNextId;  // 0x48aa88
extern int g_tbInterfaceVersion;          // 0x48aa90 (file version, e.g. 2005)

#endif
