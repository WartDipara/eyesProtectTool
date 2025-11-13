#include "main_window.h"
#include "resource.h"
#include "config_manager.h"
#include <sstream>

MainWindow::MainWindow(HINSTANCE hInstance)
    : m_hwnd(nullptr)
    , m_hInstance(hInstance)
    , m_btnToggle(nullptr)
    , m_btnTest(nullptr)
    , m_staticStatus(nullptr)
    , m_staticTimer(nullptr)
    , m_staticTitle(nullptr)
    , m_staticDescription(nullptr)
    , m_staticNextReminder(nullptr)
    , m_staticElapsedLabel(nullptr)
    , m_hTitleFont(nullptr)
    , m_hTimerFont(nullptr)
    , m_isEnabled(false)
    , m_elapsedSeconds(0)
    , m_nextReminderSeconds(0)
{
}

MainWindow::~MainWindow()
{
    // 清理字体资源
    if (m_hTitleFont)
    {
        DeleteObject(m_hTitleFont);
        m_hTitleFont = nullptr;
    }
    if (m_hTimerFont)
    {
        DeleteObject(m_hTimerFont);
        m_hTimerFont = nullptr;
    }
}

bool MainWindow::Create()
{
    const wchar_t* className = L"EyeProtectMainWindow";
    
    // 检查窗口类是否已注册
    WNDCLASSW wc = {};
    if (!GetClassInfoW(m_hInstance, className, &wc))
    {
        //注册窗口类
        wc.lpfnWndProc = WindowProc;
        wc.hInstance = m_hInstance;
        wc.lpszClassName = className;
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
        
        if (!RegisterClassW(&wc))
        {
            DWORD err = GetLastError();
            if (err != ERROR_CLASS_ALREADY_EXISTS)
            {
                return false;
            }
        }
    }
    
    m_hwnd = CreateWindowExW(
        0,
        className,
        L"20-20-20 护眼助手",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        500, 450,
        NULL, NULL, m_hInstance, this
    );
    
    if (!m_hwnd)
    {
        return false;
    }
    
    SetWindowLongPtr(m_hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    
    return true;
}

void MainWindow::Show()
{
    if (m_hwnd)
    {
        ShowWindow(m_hwnd, SW_SHOW);
        SetForegroundWindow(m_hwnd);
        // 确保窗口和所有子控件都刷新
        UpdateWindow(m_hwnd);
        RedrawWindow(m_hwnd, NULL, NULL, RDW_ALLCHILDREN | RDW_INVALIDATE | RDW_UPDATENOW);
    }
}

void MainWindow::Hide()
{
    if (m_hwnd)
    {
        ShowWindow(m_hwnd, SW_HIDE);
    }
}

bool MainWindow::IsVisible() const
{
    if (!m_hwnd)
    {
        return false;
    }
    return IsWindowVisible(m_hwnd) != FALSE;
}

void MainWindow::UpdateStatus(bool isEnabled)
{
    m_isEnabled = isEnabled;
    
    if (m_btnToggle)
    {
        SetWindowTextW(m_btnToggle, isEnabled ? L"关闭护眼模式" : L"开启护眼模式");
    }
    
    if (m_staticStatus)
    {
        SetWindowTextW(m_staticStatus, isEnabled ? L"状态: 运行中" : L"状态: 已关闭");
    }
    
    if (m_staticNextReminder)
    {
        if (!isEnabled)
        {
            SetWindowTextW(m_staticNextReminder, L"距离下次提醒: --");
        }
        else if (m_elapsedSeconds > 0)
        {
            const DWORD DEFAULT_INTERVAL_SECONDS = DEFAULT_INTERVAL_MINUTES * 60;
            DWORD nextReminder = DEFAULT_INTERVAL_SECONDS - (m_elapsedSeconds % DEFAULT_INTERVAL_SECONDS);
            UpdateNextReminder(nextReminder);
        }
    }
}

void MainWindow::UpdateTimerDisplay(DWORD seconds)
{
    m_elapsedSeconds = seconds;
    
    if (m_staticTimer)
    {
        DWORD hours = seconds / 3600;
        DWORD minutes = (seconds % 3600) / 60;
        DWORD secs = seconds % 60;
        
        std::wostringstream oss;
        if (hours > 0)
        {
            oss << hours << L" 小时 " << minutes << L" 分 " << secs << L" 秒";
        }
        else
        {
            oss << minutes << L" 分 " << secs << L" 秒";
        }
        SetWindowTextW(m_staticTimer, oss.str().c_str());
    }
    

    if (m_isEnabled && m_staticNextReminder)
    {
        const DWORD DEFAULT_INTERVAL_SECONDS = DEFAULT_INTERVAL_MINUTES * 60;
        DWORD nextReminder = DEFAULT_INTERVAL_SECONDS - (seconds % DEFAULT_INTERVAL_SECONDS);
        UpdateNextReminder(nextReminder);
    }
}

void MainWindow::UpdateNextReminder(DWORD seconds)
{
    m_nextReminderSeconds = seconds;
    
    if (m_staticNextReminder)
    {
        DWORD minutes = seconds / 60;
        DWORD secs = seconds % 60;
        
        std::wostringstream oss;
        oss << L"距离下次提醒: " << minutes << L" 分 " << secs << L" 秒";
        SetWindowTextW(m_staticNextReminder, oss.str().c_str());
    }
}

void MainWindow::OnCreate()
{
    if (!m_hwnd)
    {
        return;  // 确保窗口句柄有效
    }
    
    // 创建标题
    m_staticTitle = CreateWindowW(
        L"STATIC", L"护眼助手",
        WS_VISIBLE | WS_CHILD | SS_CENTER,
        20, 20, 440, 35,
        m_hwnd, NULL, m_hInstance, NULL
    );
    
    if (!m_staticTitle)
    {
        m_staticTitle = CreateWindowW(
            L"STATIC", L"20-20-20 Eye Protect",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 20, 440, 35,
            m_hwnd, NULL, m_hInstance, NULL
        );
    }
    
    // 设置标题字体
    m_hTitleFont = CreateFontW(
        24, 0, 0, 0, FW_BOLD,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        L"Microsoft YaHei UI"
    );
    if (m_hTitleFont && m_staticTitle)
    {
        SendMessage(m_staticTitle, WM_SETFONT, (WPARAM)m_hTitleFont, TRUE);
    }
    
    // 创建说明文字
    m_staticDescription = CreateWindowW(
        L"STATIC", L"每20分钟提醒您休息，看向20英尺外的远处物体，保持20-20-20护眼法则",
        WS_VISIBLE | WS_CHILD | SS_CENTER,
        20, 60, 440, 20,
        m_hwnd, NULL, m_hInstance, NULL
    );
    
    // 创建分隔线区域（用静态控件模拟）
    CreateWindowW(
        L"STATIC", L"",
        WS_VISIBLE | WS_CHILD | SS_ETCHEDHORZ,
        20, 95, 440, 2,
        m_hwnd, NULL, m_hInstance, NULL
    );
    
    // 创建"已用时间"标签
    m_staticElapsedLabel = CreateWindowW(
        L"STATIC", L"连续用眼时间:",
        WS_VISIBLE | WS_CHILD | SS_LEFT,
        20, 115, 200, 25,
        m_hwnd, NULL, m_hInstance, NULL
    );
    
    // 创建计时器显示标签（大字体）
    m_staticTimer = CreateWindowW(
        L"STATIC", L"0 分 0 秒",
        WS_VISIBLE | WS_CHILD | SS_LEFT,
        20, 145, 440, 40,
        m_hwnd, (HMENU)IDC_STATIC_TIMER, m_hInstance, NULL
    );
    
    // 设置计时器字体（大字体）
    m_hTimerFont = CreateFontW(
        28, 0, 0, 0, FW_NORMAL,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        L"Consolas"
    );
    if (m_hTimerFont && m_staticTimer)
    {
        SendMessage(m_staticTimer, WM_SETFONT, (WPARAM)m_hTimerFont, TRUE);
    }
    
    // 创建状态标签
    m_staticStatus = CreateWindowW(
        L"STATIC", L"状态: 已关闭",
        WS_VISIBLE | WS_CHILD | SS_LEFT,
        20, 200, 440, 25,
        m_hwnd, (HMENU)IDC_STATIC_STATUS, m_hInstance, NULL
    );
    
    // 创建下次提醒倒计时
    m_staticNextReminder = CreateWindowW(
        L"STATIC", L"距离下次提醒: --",
        WS_VISIBLE | WS_CHILD | SS_LEFT,
        20, 230, 440, 25,
        m_hwnd, NULL, m_hInstance, NULL
    );
    
    // 创建分隔线
    CreateWindowW(
        L"STATIC", L"",
        WS_VISIBLE | WS_CHILD | SS_ETCHEDHORZ,
        20, 265, 440, 2,
        m_hwnd, NULL, m_hInstance, NULL
    );
    
    // 创建切换按钮
    m_btnToggle = CreateWindowW(
        L"BUTTON", L"▶ 开启护眼模式",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        20, 285, 220, 40,
        m_hwnd, (HMENU)IDC_BTN_TOGGLE, m_hInstance, NULL
    );
    
    // 创建测试按钮
    m_btnTest = CreateWindowW(
        L"BUTTON", L"🔔 测试通知",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        260, 285, 200, 40,
        m_hwnd, (HMENU)IDC_BTN_TEST, m_hInstance, NULL
    );
    
    // 创建底部说明
    CreateWindowW(
        L"STATIC", L"提示: 双击系统托盘图标可快速打开此窗口",
        WS_VISIBLE | WS_CHILD | SS_CENTER,
        20, 340, 440, 20,
        m_hwnd, NULL, m_hInstance, NULL
    );
    
    // 确保所有控件都显示
    UpdateWindow(m_hwnd);
    InvalidateRect(m_hwnd, NULL, TRUE);
}


void MainWindow::OnClose()
{
    Hide();
}

void MainWindow::OnDestroy()
{
    // 清理资源
    delete m_hTitleFont;
    m_hTitleFont = nullptr;
    delete m_hTimerFont;
    m_hTimerFont = nullptr;
    delete m_staticTitle;
    m_staticTitle = nullptr;
    delete m_staticDescription;
    m_staticDescription = nullptr;
    delete m_staticElapsedLabel;
    m_staticElapsedLabel = nullptr;
    delete m_staticTimer;
    m_staticTimer = nullptr;
}

void MainWindow::OnPaint()
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(m_hwnd, &ps);
    
    
    EndPaint(m_hwnd, &ps);
}

void MainWindow::OnSize()
{
    // 窗口大小改变时的处理
    // 可以在这里调整控件位置以适应窗口大小
}

LRESULT CALLBACK MainWindow::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    MainWindow* pThis = reinterpret_cast<MainWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    
    switch (uMsg)
    {
    case WM_CREATE:
        {
            CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
            pThis = reinterpret_cast<MainWindow*>(cs->lpCreateParams);
            if (pThis)
            {
                SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
                pThis->m_hwnd = hwnd;  // 确保窗口句柄已设置
                pThis->OnCreate();
                // 强制刷新
                UpdateWindow(hwnd);
            }
        }
        return 0;
        
    case WM_SHOWWINDOW:
        // 窗口显示时，确保所有控件都刷新
        if (wParam == TRUE && pThis)
        {
            UpdateWindow(hwnd);
            RedrawWindow(hwnd, NULL, NULL, RDW_ALLCHILDREN | RDW_INVALIDATE | RDW_UPDATENOW);
        }
        break;
        
    case WM_PAINT:
        if (pThis)
        {
            pThis->OnPaint();
        }
        else
        {
            // 即使pThis为null，也要处理绘制，避免空白窗口
            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
            EndPaint(hwnd, &ps);
        }
        return 0;
        
    case WM_SIZE:
        if (pThis)
        {
            pThis->OnSize();
        }
        return 0;
        
    case WM_COMMAND:
        if (pThis)
        {
            pThis->OnCommand(wParam);
            // 转发给父窗口处理
            SendMessage(GetParent(hwnd) ? GetParent(hwnd) : hwnd, uMsg, wParam, lParam);
        }
        return 0;
        
    case WM_CLOSE:
        if (pThis)
        {
            pThis->OnClose();
        }
        return 0;
        
    case WM_DESTROY:
        if (pThis)
        {
            pThis->OnDestroy();
        }
        return 0;
    }
    
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

