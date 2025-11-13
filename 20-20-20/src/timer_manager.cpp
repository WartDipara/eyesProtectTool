#include "timer_manager.h"
#include "resource.h"

TimerManager::TimerManager(HWND hwnd)
    : m_hwnd(hwnd)
    , m_hWorkerThread(nullptr)
    , m_hStopEvent(nullptr)
    , m_hResetEvent(nullptr)
    , m_intervalMinutes(DEFAULT_INTERVAL_MINUTES)
    , m_isRunning(false)
{
    InitializeCriticalSection(&m_cs);
    m_hStopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    m_hResetEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
}

TimerManager::~TimerManager()
{
    Stop();
    if (m_hStopEvent)
    {
        CloseHandle(m_hStopEvent);
    }
    if (m_hResetEvent)
    {
        CloseHandle(m_hResetEvent);
    }
    DeleteCriticalSection(&m_cs);
}

void TimerManager::Start()
{
    // 使用原子操作检查状态，避免不必要的锁定
    bool expected = false;
    if (m_isRunning.compare_exchange_strong(expected, true))
    {
        ResetEvent(m_hStopEvent);
        ResetEvent(m_hResetEvent);
        
        EnterCriticalSection(&m_cs);
        m_startTime = std::chrono::steady_clock::now();
        LeaveCriticalSection(&m_cs);
        
        // 创建单一工作线程（合并计时和监控功能）
        if (m_hWorkerThread)
        {
            WaitForSingleObject(m_hWorkerThread, INFINITE);
            CloseHandle(m_hWorkerThread);
        }
        m_hWorkerThread = CreateThread(NULL, 0, WorkerThreadProc, this, 0, NULL);
    }
}

void TimerManager::Stop()
{
    // 使用原子操作检查状态
    bool expected = true;
    if (m_isRunning.compare_exchange_strong(expected, false))
    {
        SetEvent(m_hStopEvent);
    }
    
    if (m_hWorkerThread)
    {
        WaitForSingleObject(m_hWorkerThread, INFINITE);
        CloseHandle(m_hWorkerThread);
        m_hWorkerThread = nullptr;
    }
}

void TimerManager::Reset()
{
    if (m_isRunning.load())
    {
        EnterCriticalSection(&m_cs);
        m_startTime = std::chrono::steady_clock::now();
        LeaveCriticalSection(&m_cs);
        SetEvent(m_hResetEvent);  // 通知工作线程重置
    }
}

bool TimerManager::IsRunning() const
{
    return m_isRunning.load();
}

void TimerManager::SetInterval(DWORD minutes)
{
    m_intervalMinutes.store(minutes);
}

DWORD TimerManager::GetElapsedSeconds() const
{
    if (!m_isRunning.load())
    {
        return 0;
    }
    
    // 只锁定必要的时间，减少锁定时间
    std::chrono::steady_clock::time_point startTime;
    EnterCriticalSection(&m_cs);
    startTime = m_startTime;
    LeaveCriticalSection(&m_cs);
    
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - startTime).count();
    return static_cast<DWORD>(elapsed > 0 ? elapsed : 0);
}

// 工作线程：合并计时和监控功能
DWORD WINAPI TimerManager::WorkerThreadProc(LPVOID lpParam)
{
    TimerManager* pThis = static_cast<TimerManager*>(lpParam);
    return pThis->WorkerThread();
}

DWORD TimerManager::WorkerThread()
{
    const DWORD checkInterval = TIMER_CHECK_INTERVAL;  // 每500毫秒检查一次，减少CPU占用
    DWORD lastTriggeredMinute = 0;    // 记录上次触发的分钟数，避免重复触发
    
    while (true)
    {
        // 检查是否应该停止
        if (WaitForSingleObject(m_hStopEvent, checkInterval) == WAIT_OBJECT_0)
        {
            break;
        }
        
        // 检查是否需要重置
        if (WaitForSingleObject(m_hResetEvent, 0) == WAIT_OBJECT_0)
        {
            EnterCriticalSection(&m_cs);
            if (m_isRunning.load())
            {
                m_startTime = std::chrono::steady_clock::now();
            }
            ResetEvent(m_hResetEvent);
            LeaveCriticalSection(&m_cs);
            lastTriggeredMinute = 0;  // 重置触发标记
            continue;
        }
        
        // 检查是否到达间隔时间
        if (!m_isRunning.load() || !m_hwnd)
        {
            continue;
        }
        
        DWORD intervalMinutes = m_intervalMinutes.load();
        DWORD intervalMs = intervalMinutes * 60 * 1000;
        
        EnterCriticalSection(&m_cs);
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_startTime).count();
        DWORD currentMinute = static_cast<DWORD>(elapsed / 60000);
        LeaveCriticalSection(&m_cs);
        
        // 检查是否到达间隔时间，并且避免在同一分钟内重复触发
        if (elapsed >= intervalMs && currentMinute != lastTriggeredMinute)
        {
            // 发送消息给主线程，通知需要提醒
            PostMessage(m_hwnd, WM_TIMER_ELAPSED, 0, 0);
            lastTriggeredMinute = currentMinute;
            
            // 自动重置计时器
            EnterCriticalSection(&m_cs);
            if (m_isRunning.load())
            {
                m_startTime = std::chrono::steady_clock::now();
            }
            LeaveCriticalSection(&m_cs);
        }
    }
    
    return 0;
}
