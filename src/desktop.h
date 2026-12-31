#pragma once
#include "pet.h"
#include <windows.h>
#include <chrono>

inline POINT cursor() {
    POINT point{};
    GetCursorPos(&point);
    return point;
}

inline double secondsNow() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

inline int displayRate(HWND hwnd) {
    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    DEVMODEW mode{};
    mode.dmSize = sizeof(mode);
    if (GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&info) &&
        EnumDisplaySettingsW(info.szDevice,ENUM_CURRENT_SETTINGS,&mode) &&
        mode.dmDisplayFrequency>=30) return int(mode.dmDisplayFrequency);
    return 60;
}

inline Area workArea(HMONITOR monitor) {
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(monitor,&info))
        SystemParametersInfoW(SPI_GETWORKAREA,0,&info.rcWork,0);
    auto r = info.rcWork;
    return {r.left,r.top,r.right,r.bottom};
}

// Both pets use the same high-resolution timer and message pump.
struct FrameClock {
    int fps=0;
    int divider=1;
    double deadline=0;
    template<class Tick>
    void messageLoop(HWND hwnd,Tick frame) {
        // Use a one-shot timer without changing the system timer resolution.
        HANDLE timer = CreateWaitableTimerExW(nullptr,nullptr,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                             TIMER_MODIFY_STATE|SYNCHRONIZE);
        double armed = 0;
        MSG msg{};
        for (;;) {
            if (PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
                if (msg.message==WM_QUIT) break;
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
                if (!fps || secondsNow()<deadline) continue;
            }
            if (!fps) {
                if (timer && armed) CancelWaitableTimer(timer);
                armed = 0;
                WaitMessage();
                continue;
            }
            const double now = secondsNow();
            if (now>=deadline) {
                // Anchor deadlines to the animation clock. Drop missed frames
                // instead of replaying a backlog after a slow render.
                const double period = double(divider)/fps;
                deadline += (1+std::floor((now-deadline)/period))*period;
                frame(deadline-period);
                continue;
            }
            const double delay = deadline-now;
            if (timer && armed!=deadline) {
                LARGE_INTEGER due{};
                due.QuadPart = -std::max(1LL,LONGLONG(delay*1.e7));
                if (SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE)) armed = deadline;
                else { CloseHandle(timer); timer = nullptr; }
            }
            DWORD timeout = timer ? INFINITE : DWORD(std::ceil(delay*1000));
            DWORD result = MsgWaitForMultipleObjectsEx(timer?1:0,timer?&timer:nullptr,
                                                       timeout,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            if (result==WAIT_FAILED) { DestroyWindow(hwnd); break; }
            if (timer && result==WAIT_OBJECT_0) armed = 0;
        }
        if (timer) CloseHandle(timer);
    }
};
