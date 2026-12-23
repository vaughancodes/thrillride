// Game timers on timeGetTime() (ms). All timers share one clock: time spent while
// g_tbTimerPaused is set, or any gap longer than g_tbTimerMaxGap between two reads (debugger,
// window drag, disk load), is added to s_timerLost and doesn't count as elapsed time.
#include <windows.h>
#include <mmsystem.h>
#include "toolbox2/tbtimer.h"

static DWORD s_timerLast;            // last timeGetTime seen by any timer
int g_tbTimerPaused;
static DWORD s_timerLost;            // total ms excluded from all timers
unsigned int g_tbTimerMaxGap = 500;  // longer gaps are treated as stalls

TBTimer::TBTimer(unsigned int max, unsigned char autoReset)
{
    m_max = max;
    m_start = s_timerLast - s_timerLost;
    m_autoReset = autoReset;
}

// Returns ms since the timer started, capped at m_max (the start is slid forward so the cap
// holds). reset: 1 restarts the timer after reading, 0 doesn't, -1 uses m_autoReset.
unsigned int TBTimer::Get(int reset)
{
    DWORD now = timeGetTime();
    if (s_timerLast == 0) {
        s_timerLast = timeGetTime();
        s_timerLost = now;
    }
    if (g_tbTimerPaused || now > g_tbTimerMaxGap + s_timerLast)
        s_timerLost += now - s_timerLast;
    s_timerLast = now;
    if (!m_start)
        m_start = now - s_timerLost;
    unsigned int el = now - m_start - s_timerLost;
    if ((int)el < 0)
        el = 0;
    if (el > m_max) {
        m_start = m_start - m_max + el;
        el = m_max;
    }
    if (reset == -1)
        reset = m_autoReset;
    if (reset)
        m_start = now - s_timerLost;
    return el;
}

// Restarts the timer and moves its start ms earlier (ms of credit). Returns the elapsed time.
unsigned int TBTimer::Adjust(int ms)
{
    unsigned int r = Get(1);
    m_start -= ms;
    return r;
}

// Returns ms remaining (m_max - elapsed). With reset == -1 it restarts itself on reaching 0.
unsigned int TBCountDownTimer::Get(int reset)
{
    unsigned int r = m_max - TBTimer::Get(reset > 0);
    if (r == 0 && reset == -1)
        Get(1);
    return r;
}

// Sets the time remaining to ms.
unsigned int TBCountDownTimer::Adjust(int ms)
{
    return TBTimer::Adjust(m_max - ms);
}
