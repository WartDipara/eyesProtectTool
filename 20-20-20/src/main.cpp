#include "e_check.h"
#include "timer_manager.h"
#include "system_tray.h"
#include "config_manager.h"
#include "resource.h"
#include <Windows.h>

HINSTANCE g_hInstance = nullptr;
TimerManager* g_timerManager = nullptr;
SystemTray* g_systemTray = nullptr;


void UpdateTrayTooltip()
{
    if (!g_systemTray || !g_timerManager)
    {
        return;
    }
    
    ConfigManager& config = ConfigManager::GetInstance();
    DWORD elapsed = g_timerManager->GetElapsedSeconds();
    DWORD intervalMinutes = config.GetIntervalMinutes();
    DWORD intervalSeconds = intervalMinutes * 60;
    
    static wchar_t tooltip[256];
    
    if (config.IsEnabled())
    {
        DWORD hours = elapsed / 3600;
        DWORD minutes = (elapsed % 3600) / 60;
        DWORD secs = elapsed % 60;
        
        DWORD nextReminder = intervalSeconds - (elapsed % intervalSeconds);
        DWORD nextMin = nextReminder / 60;
        DWORD nextSec = nextReminder % 60;
        
        if (hours > 0)
        {
            swprintf_s(tooltip, sizeof(tooltip) / sizeof(wchar_t),
                      L"护眼助手 | %lu时%lu分 | 下次提醒: %lu分%lu秒",
                      hours, minutes, nextMin, nextSec);
        }
        else
        {
            swprintf_s(tooltip, sizeof(tooltip) / sizeof(wchar_t),
                      L"护眼助手 | %lu分%lu秒 | 下次提醒: %lu分%lu秒",
                      minutes, secs, nextMin, nextSec);
        }
    }
    else
    {
        wcscpy_s(tooltip, L"护眼助手 | 已关闭");
    }
    
    g_systemTray->UpdateTooltip(tooltip);
}

// 处理定时器到达20分钟的消息
void OnTimerElapsed()
{
    ConfigManager& config = ConfigManager::GetInstance();
    if (config.IsEnabled())
    {
        ENotification::Send(L"护眼提醒", 
                           L"您已经连续用眼20分钟了，请休息20秒，看向20英尺外的远处物体。");
        // 定时器已经在MonitorThread中重置，这里只需要更新tooltip
        UpdateTrayTooltip();
    }
}

// 主窗口过程（用于处理托盘消息）
LRESULT CALLBACK MainWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_CREATE:
        return 0;
        
    case WM_COMMAND:
        {
            WORD id = LOWORD(wParam);
            ConfigManager& config = ConfigManager::GetInstance();
            
            if (id == IDM_TOGGLE)
            {
                bool newState = !config.IsEnabled();
                config.SetEnabled(newState);
                config.Save();
                
                if (newState)
                {
                    g_timerManager->Start();
                }
                else
                {
                    g_timerManager->Stop();
                }
                
                UpdateTrayTooltip();
            }
            else if (id == IDM_TEST)
            {
                ENotification::Send(L"测试通知", L"这是一条测试消息，通知功能正常工作！");
            }
            else if (id == IDM_EXIT)
            {
                PostMessage(hwnd, WM_CLOSE, 0, 0);
            }
        }
        return 0;
        
    case WM_TRAYICON:
        {
            if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU)
            {
                // 显示右键菜单
                POINT pt;
                GetCursorPos(&pt);
                
                ConfigManager& config = ConfigManager::GetInstance();
                HMENU hMenu = CreatePopupMenu();
                AppendMenuW(hMenu, MF_STRING, IDM_TOGGLE, 
                           config.IsEnabled() ? L"关闭护眼模式" : L"开启护眼模式");
                AppendMenuW(hMenu, MF_STRING, IDM_TEST, L"测试通知功能");
                AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
                AppendMenuW(hMenu, MF_STRING, IDM_EXIT, L"退出");
                
                SetForegroundWindow(hwnd);
                TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
                DestroyMenu(hMenu);
            }
        }
        return 0;
        
    case WM_CLOSE:
        PostMessage(hwnd, WM_DESTROY, 0, 0);
        return 0;
        
    case WM_TIMER_ELAPSED:
        // 定时器到达20分钟，发送提醒
        OnTimerElapsed();
        return 0;
        
    case WM_TIMER_RESET:
        // 重置定时器（需要手动重置）
        if (g_timerManager)
        {
            g_timerManager->Reset();
        }
        return 0;
        
    case WM_TIMER:
        if (wParam == 1)  // 定时器ID为1
        {
            UpdateTrayTooltip();
        }
        return 0;
        
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    g_hInstance = hInstance;
    
    // 初始化通知系统
    if (!ENotification::Init())
    {
        MessageBoxW(NULL, L"初始化通知系统失败", L"错误", MB_OK | MB_ICONERROR);
        return 1;
    }
    
    // 加载配置
    ConfigManager& config = ConfigManager::GetInstance();
    config.Load();
    
    // 创建隐藏的主窗口（用于接收托盘消息）
    const wchar_t* mainClassName = L"EyeProtectMainClass";
    WNDCLASSW wc = {};
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = mainClassName;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    
    RegisterClassW(&wc);
    
    HWND hMainWnd = CreateWindowExW(
        0,
        mainClassName,
        L"20-20-20 护眼助手",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        100, 100,
        NULL, NULL, hInstance, NULL
    );
    
    if (!hMainWnd)
    {
        ENotification::Clean();
        return 1;
    }
    
    // 创建定时器（传入主窗口句柄用于发送消息）
    g_timerManager = new TimerManager(hMainWnd);
    g_timerManager->SetInterval(config.GetIntervalMinutes());
    
    if (config.IsEnabled())
    {
        g_timerManager->Start();
    }
    
    // 创建系统托盘
    g_systemTray = new SystemTray(hInstance);
    if (!g_systemTray->Create(hMainWnd, WM_TRAYICON))
    {
        delete g_systemTray;
        g_systemTray = nullptr;
    }
    
    // 初始化托盘tooltip
    UpdateTrayTooltip();
    
    // 创建Windows定时器，每1秒更新一次tooltip（平衡性能和实时性）
    SetTimer(hMainWnd, 1, TRAY_TOOLTIP_UPDATE_INTERVAL, NULL);
    
    // 消息循环
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        
        // 使用Windows定时器来确保实时更新（每100毫秒）
        // 这样更可靠，不依赖消息循环的频率
    }
    
    // 清理
    // 停止定时器
    KillTimer(hMainWnd, 1);
    
    if (g_timerManager)
    {
        g_timerManager->Stop();
        delete g_timerManager;
    }
    
    if (g_systemTray)
    {
        g_systemTray->Remove();
        delete g_systemTray;
    }
    
    ENotification::Clean();
    DestroyWindow(hMainWnd);
    
    return 0;
}
