#include "system_tray.h"
#include "resource.h"

SystemTray::SystemTray(HINSTANCE hInstance)
    : m_hInstance(hInstance)
    , m_created(false)
{
    ZeroMemory(&m_nid, sizeof(m_nid));
}

SystemTray::~SystemTray()
{
    Remove();
}

bool SystemTray::Create(HWND hwnd, UINT uCallbackMessage)
{
    if (m_created)
    {
        Remove();
    }
    
    m_nid.cbSize = sizeof(NOTIFYICONDATAW);
    m_nid.hWnd = hwnd;
    m_nid.uID = 1;
    m_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_SHOWTIP;
    m_nid.uCallbackMessage = uCallbackMessage;
    
    // 使用默认图标（如果没有自定义图标）
    m_nid.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    
    wcscpy_s(m_nid.szTip, L"20-20-20 护眼助手");
    
    m_created = Shell_NotifyIconW(NIM_ADD, &m_nid);
    return m_created;
}

void SystemTray::UpdateIcon(HICON hIcon)
{
    if (m_created && hIcon)
    {
        m_nid.hIcon = hIcon;
        m_nid.uFlags = NIF_ICON;
        Shell_NotifyIconW(NIM_MODIFY, &m_nid);
    }
}

void SystemTray::UpdateTooltip(const wchar_t* tooltip)
{
    if (m_created && tooltip)
    {
        // 限制tooltip长度（Windows限制为128字符）
        wcsncpy_s(m_nid.szTip, tooltip, _TRUNCATE);
        m_nid.uFlags = NIF_TIP | NIF_SHOWTIP;
        Shell_NotifyIconW(NIM_MODIFY, &m_nid);
    }
}

void SystemTray::Remove()
{
    if (m_created)
    {
        Shell_NotifyIconW(NIM_DELETE, &m_nid);
        m_created = false;
    }
}

