// pbphys.cpp - collision record pool, wire riding, and input.
// A ball on a wire (m_state 2) leaves normal physics and slides along the wire's vertex path:
// its speed comes from conserving m_wireEnergy = g*height + speed^2/2, so it slows going up and can roll
// back. The rest of the file is DirectInput keyboard and winmm joystick polling, plus a hidden
// dialog's proc.
#include <windows.h>
#include <mmsystem.h>
#include <dinput.h>
#include <string.h>
#include "pinball/pbcore.h"

int g_numCollisions;
PBCollision g_collisions[600];

// Next free g_collisions slot (the current one is g_curCollision); NULL after 600.
// FUNCTION: PINBALL 0x00407e20
PBCollision* NewCollision()
{
    if (++g_numCollisions >= 600) {
        PBAssert(false, true, "D:\\PB\\GAME\\Source\\pbphys.cpp", 798, "Too many collisions!");
        return 0;
    }
    return &g_collisions[g_numCollisions];
}

// Point on a wire path; 0x00407fb0 is its only method.
struct PBWirePt {
    float x, y, z;
    float Drop(float k);   // |z| * k: the potential-energy term
};

// Puts the ball at the start of wire `wire`, moving along the first segment at `speed`;
// m_wireEnergy = height * g + speed^2 / 2 is the energy kept while following the wire.
// DECOMP: Length(d) before the stores gives the fst of d.y; the Drop() result in a local lets the
// DECOMP: 0.5 multiply sink past the last stores.
// FUNCTION: PINBALL 0x00407e60
void __fastcall PutOnWire(PBBall* b, int wire, float speed, float g)
{
    int first = g_table->m_wires[wire].m_firstPoint;
    Vec3* p = &g_table->m_verts[first];
    Vec3 p0 = *p;
    Vec3 d = g_table->m_verts[first + 1] - *p;
    float len = Length(d);
    b->m_state = 2;
    b->m_wireSeg = 0;
    b->m_pos = p0;
    b->m_wire = wire;
    b->m_wireGravity = g;
    b->m_vel.x = d.x * speed / len;
    b->m_vel.y = d.y * speed / len;
    b->m_vel.z = d.z * speed / len;
    float e = ((PBWirePt*)&p0)->Drop(g);
    b->m_wireEnergy = e + speed * speed * 0.5f;
    b->m_wireEnd = 0;
    b->m_wireDir = 1;
    b->m_lastWireSeg = -1;
}

// FUNCTION: PINBALL 0x00407fb0
float PBWirePt::Drop(float k)
{
    return (float)sqrt(z * z) * k;
}

// Moves a ball that is riding a wire (m_state 2) along the wire path for one step.
// The step length is the energy-derived speed (at least 10). Running out of energy turns the
// ball back (m_wireDir 0). Falling off either end ends the ride: m_wireEnd = +1 off the far end, -1
// back off the start, and the wire's Collide_ proc is called (also every step mid-wire, m_wireEnd 0).
// DECOMP: Wave 10: the partial step is the vector add `b->m_pos = b->m_pos + MakeVec3(...)` inside the
// DECOMP: loop (0.874 -> 0.978). Left: ours CSEs `lea [esi+0xc]` (&m_pos) across the loop blocks
// DECOMP: where the original recomputes it, and the add's temps land in other slots.
// DECOMP: Wave 13: `left -= len; m_wireSeg = ..; m_pos = p1;` order in the dir arm (0.978 -> 0.980).
// DECOMP: Wave 37: with `b->m_pos = p1/p0` FIRST in both arms (0.900) the loop body is byte-identical to the
// DECOMP: original as soon as the hit block's `m_pos = m_pos + step` is gone: that add's two &m_pos uses are what
// DECOMP: makes ours keep &m_pos as a cross-block CSE temp (edx), costing p1.y its ebx. Margin ~1 C1 reference
// DECOMP: (one extra int read of p1.y also undoes it); no code-free spelling found, so HEAD's arm order stays.
// FUNCTION: PINBALL 0x00407fc0
void __fastcall FollowWire(PBBall* b)
{
    PBWire* w = &g_table->m_wires[b->m_wire];
    float e = (b->m_wireEnergy - ((PBWirePt*)&b->m_pos)->Drop(b->m_wireGravity)) * 2.0f;   // speed^2
    if (e <= 0.0f) {
        b->m_wireDir = 0;
        e = -e;
    }
    int v = (int)sqrt(e);
    int s = 10;
    if (v >= 10)
        s = v;
    float speed = (float)s;
    float left = speed;
    Vec3 d;
    float len;
    int seg;
    bool more;
    int k;                  // DECOMP: k/p0/p1/t/dir hoisted so the goto below may jump into their scope
    Vec3 p0, p1, t;
    char dir;
    do {
        seg = b->m_wireSeg;
        more = !(w->m_numPoints <= seg + 1 || seg < 0);
        if (more) {
            k = w->m_firstPoint + seg;
            p0 = g_table->m_verts[k];
            p1 = g_table->m_verts[k + 1];
            if (b->m_wireDir)
                t = p1;
            else
                t = p0;
            d = t - b->m_pos;
            len = (float)sqrt(d.z * d.z + d.y * d.y + d.x * d.x);
            if (len > left) {
                b->m_pos = b->m_pos + MakeVec3(d.x * left / len, d.y * left / len, d.z * left / len);
            X:  // DECOMP: target of the dead goto at the end (see there)
                b->m_vel.x = d.x * speed / len;
                b->m_vel.y = (d.y - 4.0f) * speed / len;   // exit velocity nudged by (0, -4, -2)
                b->m_vel.z = (d.z - 2.0f) * speed / len;
                if (w->m_onEnd) {
                    b->m_wireEnd = 0;
                    w->m_onEnd(b);
                }
                return;
            }
            if (b->m_wireDir) {
                b->m_pos = p1;
                left -= len;
                b->m_wireSeg = seg + 1;
            } else {
                b->m_pos = p0;
                left -= len;
                b->m_wireSeg = seg - 1;
            }
        }
    } while (more);
    dir = b->m_wireDir;
    b->m_wire = -1;
    b->m_wireSeg = -1;
    b->m_state = 0;
    b->m_wireEnergy = -1.0f;
    b->m_wireDir = 0;
    if (b->m_pos.z < 380.0f)   // not below the floor
        b->m_pos.z = 380.0f;
    b->m_wireEnd = dir ? 1 : -1;
    if (w->m_onEnd)
        w->m_onEnd(b);
    // DECOMP: dead edge (no code) from the end into the hit block just past its m_pos add. The extra
    // pred of X stops &b->m_pos being CSE'd across the d/arm/hit blocks (per-block leas, p1.y in ebx),
    // and the post-loop arm no longer falls into the exit: the exit is laid out after the hit block,
    // with this arm's null-callback test jumping back to it, as in the orig.
    if (0)
        goto X;
}

// ---------------------------------------------------------------------------
// DirectInput keyboard + winmm joystick input.
// DECOMP: falls inside pbphys.cpp's range; may really be a separate source file.

extern HINSTANCE g_hInstance;   // 0x00489da0
extern HWND g_hWnd;             // 0x00489b28
extern int g_useJoystick;       // 0x0047b6dc (option)

struct PBJoystick {             // 0x3c bytes
    UINT id;                    // +0x00
    int x;                      // +0x04 (-128..127)
    int y;                      // +0x08
    UINT rawX;                  // +0x0c
    UINT rawY;                  // +0x10
    unsigned char btn[37];      // +0x14 history per button: bit0 = down now, bit1 = last poll; [33..36] = left/right/up/down
    char present;               // +0x39
};

LPDIRECTINPUT g_di;                 // 0x00476a08
PBJoystick g_joy[4];                // 0x00476a10
HMODULE g_diModule;                 // 0x00476b00
char g_keys[256];          // 0x00476b04
int g_joyMap[4];                    // 0x00476c04
LPDIRECTINPUTDEVICE g_keyboard;     // 0x00476c14
bool g_keyboardOk;                  // 0x00476c18
int g_numJoys;                      // 0x00476c1c
bool g_joyPoll = true;              // 0x0046d1ac

void ShutdownInput();
int __fastcall PollJoysticks();
bool __fastcall KeyDown(int dik);

// FUNCTION: PINBALL 0x004082c0
bool InitInput()
{
    ShutdownInput();
    HRESULT hr = DirectInputCreateA(g_hInstance, DIRECTINPUT_VERSION, &g_di, 0);
    if (hr == 0) {
        hr = g_di->CreateDevice(GUID_SysKeyboard, &g_keyboard, 0);
        if (hr == 0) {
            hr = g_keyboard->SetDataFormat(&c_dfDIKeyboard);
            if (hr == 0) {
                hr = g_keyboard->SetCooperativeLevel(g_hWnd, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);
                if (hr == 0) {
                    hr = g_keyboard->Acquire();
                    if (hr == 0 || hr == 1) {   // DI_OK / S_FALSE (already acquired)
                        g_keyboardOk = true;
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// FUNCTION: PINBALL 0x00408350
void ShutdownInput()
{
    memset(g_keys, 0, sizeof(g_keys));
    if (g_keyboard) {
        g_keyboard->Unacquire();
        g_keyboard->Release();
        g_keyboard = 0;
    }
    if (g_di) {
        g_di->Release();
        g_di = 0;
    }
    if (g_diModule) {
        FreeLibrary(g_diModule);
        g_diModule = 0;
    }
    g_keyboardOk = false;
}

// Reads the key state into g_keys (DIK_ index, bit 7 = down); reacquires after focus loss
// and reads again.
// DECOMP: the retry is a real tail call (`jmp rel32` to the entry, no loop): a direct self call
// DECOMP: becomes a rotated loop, but a call through a function-pointer local is constant-folded
// DECOMP: after tail-recursion elimination, so it stays a tail jump (and edi is then pushed only
// DECOMP: around the memset, as in the original).
// FUNCTION: PINBALL 0x004083c0
void __fastcall PollKeyboard()
{
    if (!g_keyboardOk)
        return;
    HRESULT hr = g_keyboard->GetDeviceState(sizeof(g_keys), g_keys);
    if (hr)
        memset(g_keys, 0, sizeof(g_keys));
    if (hr == DIERR_INPUTLOST) {
        hr = g_keyboard->Acquire();
        if (hr == 0 || hr == 1) {   // reacquired: read again
            void (__fastcall* retry)() = PollKeyboard;
            retry();
        }
    } else if (hr == DIERR_NOTACQUIRED)
        g_keyboard->Acquire();
}

// FUNCTION: PINBALL 0x00408430
bool KeyboardOk()
{
    return g_keyboardOk;
}

// FUNCTION: PINBALL 0x00408440
bool LeftShiftDown()
{
    return KeyDown(DIK_LSHIFT);
}

// FUNCTION: PINBALL 0x00408450
bool RightShiftDown()
{
    return KeyDown(DIK_RSHIFT);
}

// FUNCTION: PINBALL 0x00408460
bool __fastcall KeyDown(int dik)
{
    return (g_keys[dik] & 0x80) != 0;
}

// Turns joystick polling back on and rescans.
// FUNCTION: PINBALL 0x00408470
int EnableJoysticks()
{
    g_joyPoll = true;
    return PollJoysticks();
}

// Rescans up to 4 winmm joysticks (if the option is on) and shifts in the current buttons.
// Returns the number found; g_joyMap maps stick number -> joystick id.
// DECOMP: The g_joyMap reset as a loop (unrolled by the compiler) gives the original's
// DECOMP: `mov eax,[g_useJoystick]; cmp eax,ebx`; the g_joyMap store first gives g_numJoys eax.
// DECOMP: Wave 13: matched by the store order id, present, rawX, rawY, x, y (a 720-way
// DECOMP: permutation of the six stores; `present` before the raw stores is what flips wX/wY regs).
// FUNCTION: PINBALL 0x00408480
int __fastcall PollJoysticks()
{
    if (!g_joyPoll)
        return 0;
    g_numJoys = 0;
    for (int m = 0; m < 4; m++)
        g_joyMap[m] = -1;
    if (!g_useJoystick)
        return 0;
    for (int i = 0; i < 4; i++) {
        PBJoystick* j = &g_joy[i];
        JOYINFO ji;
        memset(j, 0, sizeof(PBJoystick));
        if (joyGetPos(i, &ji) == 0) {
            g_joyMap[g_numJoys++] = i;
            j->id = i;
            j->present = 1;
            j->rawX = ji.wXpos;
            j->rawY = ji.wYpos;
            j->x = (ji.wXpos >> 8) - 128;   // 0..65535 -> -128..127
            j->y = (ji.wYpos >> 8) - 128;
            unsigned bit = 1;
            for (int b = 1; b < 37; b++, bit <<= 1) {   // buttons 1..32 = wButtons bits 0..31
                j->btn[b] <<= 1;
                if (bit & ji.wButtons)
                    j->btn[b] |= 1;
            }
            if (j->x < -120)   // stick pushed to an edge counts as a button
                j->btn[33] |= 1;
            if (j->x > 120)
                j->btn[34] |= 1;
            if (j->y < -120)
                j->btn[35] |= 1;
            if (j->y > 120)
                j->btn[36] |= 1;
        }
    }
    return g_numJoys;
}

// Is button (1..32, or 33..36 for stick directions) of the stick-th joystick down now?
// FUNCTION: PINBALL 0x004085c0
bool __fastcall JoyButton(int stick, int button)
{
    if (stick >= 0 && stick < 4 && button >= 0 && button < 37) {
        int j = g_joyMap[stick];
        if (j >= 0 && j < 4)
            return g_joy[j].btn[button] & 1;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Hidden dialog (item 0x61a9 gets the 0x00408600 tick callback; key-sequence easter egg).

struct TBItem;
typedef UINT (__fastcall *PBItemFn)(TBItem* item, UINT flags);
LRESULT CALLBACK TBDefDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);   // 0x00434b50
void __fastcall TBSetItemProcs(int id, void* draw, PBItemFn click, int x);  // 0x00438a20
TBItem* __fastcall TBFindItem(int id, int group);                           // 0x004382b0
UINT __fastcall SecretDlgTick(TBItem* item, UINT flags);                    // 0x00408600 (DECOMP: not attempted)
extern int g_tbMouseLeft;                // 0x0048aa00
extern int g_tbKeyChar;                // 0x0048aa24
char g_secretDone;                  // 0x00476c20
int g_secretTimer;                  // 0x00476c24
TBItem* g_secretItem;               // 0x00476c2c

// FUNCTION: PINBALL 0x00408c60
LRESULT CALLBACK SecretDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CLOSE:
        EndDialog(hwnd, 0);
        break;
    case WM_INITDIALOG:
        TBDefDlgProc(hwnd, WM_INITDIALOG, wp, lp);
        TBSetItemProcs(0x61a9, 0, SecretDlgTick, 0);
        g_secretTimer = 250;
        g_secretDone = 0;
        g_secretItem = TBFindItem(0x61a9, 0);
        return 0;
    case WM_ENTERIDLE:
        TBDefDlgProc(hwnd, WM_ENTERIDLE, wp, lp);
        if (g_tbMouseLeft || g_tbKeyChar || g_secretDone)
            SendMessageA(hwnd, WM_CLOSE, 0, 0);
        return 1;
    }
    return TBDefDlgProc(hwnd, msg, wp, lp);
}
