#ifndef _SYSTEM_TRAY_H_
#define _SYSTEM_TRAY_H_
#include <Windows.h>

class SystemTray
{
public:
    SystemTray(HINSTANCE hInstance);
    ~SystemTray();
    
    bool Create(HWND hwnd, UINT uCallbackMessage);
    void UpdateIcon(HICON hIcon);
    void UpdateTooltip(const wchar_t* tooltip);
    void Remove();
    
    bool IsCreated() const { return m_created; }

private:
    NOTIFYICONDATAW m_nid;
    HINSTANCE m_hInstance;
    bool m_created;
};

#endif

