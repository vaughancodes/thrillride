// pbobjanim.cpp (name unknown): per-table-object animations, 0x00417e90-0x004180f0.
// Split out of the pbdraw.cpp address range; see docs/agents/pbdraw.md.
// Each table object (PBWire, index >= 1) can run one pbanim.cpp animation from the table's
// object anim (g_obstructionAnim); the slot id is kept in the object's animId.
// Sequence numbering in that anim: object i, variant seq -> (seq - 1) * 1000 + i.
#include "pinball/pbdraw.h"
#include "pinball/pbanim.h"

void __fastcall PBObj_StopAnim(int i);
void __cdecl PBObj_ShowLast(int i);

// Steps every object animation; clears animId once the slot has finished.
// FUNCTION: PINBALL 0x00417e90
void __fastcall PBObj_UpdateAnims()
{
    for (int i = 1; i < g_table->m_numWires; i++) {
        int* id = &g_table->m_wires[i].m_animId;
        if (*id) {
            PBAnimSlot* s = PBAnim_GetSlot(*id);
            PBAnim_Update(s);
            if (!s->id)
                *id = 0;
        }
    }
}

// Starts variant `seq` of object i's animation (replacing any running one); the object index is
// passed as the callback's user data. Args after seq are as for PBAnim_StartEx.
// FUNCTION: PINBALL 0x00417ef0
void __fastcall PBObj_StartAnim(int i, int seq, int fps, int loops, unsigned int flags,
                                unsigned int drawFlags, int z, PBAnimCallback cb, void* user,
                                int margin, int x, int y, int step)
{
    if (!g_obstructionAnim)
        return;
    PBWire* o = &g_objects[i];
    PBObj_StopAnim(i);
    int s = i - 1000 + seq * 1000;
    o->m_baseFrame = g_obstructionAnim->FindSequence(s);
    o->m_numFrames = g_obstructionAnim->SequenceLength(s);
    if (o->m_numFrames)
        o->m_animId = PBAnim_StartEx(g_obstructionAnim, s, fps, loops, flags, drawFlags, z, cb,
                                   (void*)i, margin, x, y, step);
}

// Table API +0xf0: StartAnim with the defaults (no flags, no callback, step 1).
// FUNCTION: PINBALL 0x00417fa0
void __fastcall PBObj_StartAnimSimple(int i, int seq, int fps, int loops, int z)
{
    PBObj_StartAnim(i, seq, fps, loops, 0, 0, z, 0, 0, 0, 0, 0, 1);
}

// FUNCTION: PINBALL 0x00417fd0
void __fastcall PBObj_StopAnim(int i)
{
    PBWire* o = &g_table->m_wires[i];
    if (o->m_animId) {
        PBAnim_Stop(o->m_animId);
        o->m_animId = 0;
    }
}

// FUNCTION: PINBALL 0x00418000
void __fastcall PBObj_StopAll()
{
    if (g_table) {
        for (int i = 1; i < g_table->m_numWires; i++)
            PBObj_StopAnim(i);
    }
}

// Points object i at sequence `seq` (a full sequence number here, not a variant) without animating.
// FUNCTION: PINBALL 0x00418030
void __fastcall PBObj_SetSequence(int i, int seq, int unused)
{
    if (!g_obstructionAnim)
        return;
    PBWire* o = &g_objects[i];
    o->m_baseFrame = g_obstructionAnim->FindSequence(seq);
    o->m_numFrames = g_obstructionAnim->SequenceLength(seq);
}

// Draws object i's last frame straight into the front buffer.
// FUNCTION: PINBALL 0x00418070
void __cdecl PBObj_ShowLast(int i)
{
    if (!g_obstructionAnim)
        return;
    PBWire* o = &g_objects[i];
    TBBuffer::SetCurrent(g_frontBuf);
    g_obstructionAnim->Draw(o->m_numFrames - 1 + o->m_baseFrame, 0, 0, 0);
    TBBuffer::SetCurrent(g_backBuf);
}

// PBAnimCallback: when an object animation finishes, leave its last frame showing.
// FUNCTION: PINBALL 0x004180d0
bool __cdecl PBObj_AnimDone(int event, PBAnimSlot* s, void* data)
{
    if (event == 0)
        PBObj_ShowLast((int)s->user);
    return 1;
}
