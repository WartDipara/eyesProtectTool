#ifndef _TIMER_MANAGER_H_
#define _TIMER_MANAGER_H_
#include <Windows.h>
#include <chrono>
#include <atomic>

class TimerManager
{
public:
    TimerManager(HWND hwnd);
    ~TimerManager();
    
    void Start();           // 开始计时
    void Stop();            // 停止计时
    void Reset();           // 重置计时（从消息中调用）
    bool IsRunning() const; // 是否运行中
    
    void SetInterval(DWORD minutes);  // 设置间隔（默认20分钟）
    
    DWORD GetElapsedSeconds() const;  // 获取已过秒数

private:
    // 定时器工作线程（合并计时和监控功能）
    static DWORD WINAPI WorkerThreadProc(LPVOID lpParam);
    DWORD WorkerThread();
    
    HWND m_hwnd;                    // 主窗口句柄，用于发送消息
    HANDLE m_hWorkerThread;         // 工作线程
    HANDLE m_hStopEvent;            // 停止事件
    HANDLE m_hResetEvent;           // 重置事件
    
    std::atomic<DWORD> m_intervalMinutes;  // 间隔时间（分钟）- 使用原子操作
    std::chrono::steady_clock::time_point m_startTime;  // 开始时间
    std::atomic<bool> m_isRunning;  // 是否运行中 - 使用原子操作
    
    mutable CRITICAL_SECTION m_cs;  // 保护时间点数据
};

#endif
