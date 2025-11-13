#ifndef _MAIN_WINDOW_H_
#define _MAIN_WINDOW_H_
#include <Windows.h>

class MainWindow
{
public:
    MainWindow(HINSTANCE hInstance);
    ~MainWindow();
    
    bool Create();
    void Show();
    void Hide();
    bool IsVisible() const;
    HWND GetHandle() const { return m_hwnd; }
    
    void UpdateStatus(bool isEnabled);
    void UpdateTimerDisplay(DWORD seconds);
    void UpdateNextReminder(DWORD seconds);

private:
    void OnPaint();
    void OnSize();
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    
    void OnCreate();
    void OnCommand(WPARAM wParam);
    void OnClose();
    void OnDestroy();
    
    HWND m_hwnd;
    HINSTANCE m_hInstance;
    HWND m_btnToggle;
    HWND m_btnTest;
    HWND m_staticStatus;
    HWND m_staticTimer;
    HWND m_staticTitle;
    HWND m_staticDescription;
    HWND m_staticNextReminder;
    HWND m_staticElapsedLabel;
    HFONT m_hTitleFont;      // 标题字体
    HFONT m_hTimerFont;      // 计时器字体
    bool m_isEnabled;
    DWORD m_elapsedSeconds;
    DWORD m_nextReminderSeconds;
};

#endif

