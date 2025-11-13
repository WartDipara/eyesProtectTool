#include "config_manager.h"
#include "resource.h"
#include <fstream>
#include <shlobj.h>
#include <algorithm>

ConfigManager::ConfigManager()
    : m_enabled(true)
    , m_intervalMinutes(DEFAULT_INTERVAL_MINUTES)
    , m_dirty(false)
{
    InitializeCriticalSection(&m_cs);
}

ConfigManager::~ConfigManager()
{
    Save();  // 析构时自动保存配置
    DeleteCriticalSection(&m_cs);
}

ConfigManager& ConfigManager::GetInstance()
{
    static ConfigManager instance;
    return instance;
}

std::wstring ConfigManager::GetConfigPath() const
{
    wchar_t appDataPath[MAX_PATH];
    if (SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, SHGFP_TYPE_CURRENT, appDataPath) == S_OK)
    {
        std::wstring path = appDataPath;
        path += L"\\20-20-20";
        CreateDirectoryW(path.c_str(), NULL);
        path += L"\\config.txt";
        return path;
    }
    
    // 如果获取AppData失败，使用当前目录
    return L"config.txt";
}

bool ConfigManager::Load()
{
    EnterCriticalSection(&m_cs);
    
    std::wstring path = GetConfigPath();
    std::wifstream file(path);
    
    if (!file.is_open())
    {
        // 文件不存在，使用默认值
        LeaveCriticalSection(&m_cs);
        return true;
    }
    
    std::wstring line;
    while (std::getline(file, line))
    {
        // 移除前后空白字符
        line.erase(0, line.find_first_not_of(L" \t"));
        line.erase(line.find_last_not_of(L" \t") + 1);
        
        // 跳过空行和注释
        if (line.empty() || line[0] == L'#')
        {
            continue;
        }
        
        if (line.find(L"enabled=") == 0)
        {
            std::wstring value = line.substr(8);
            // 移除空白字符
            value.erase(0, value.find_first_not_of(L" \t"));
            value.erase(value.find_last_not_of(L" \t") + 1);
            // 转换为小写进行比较
            std::transform(value.begin(), value.end(), value.begin(), 
                          [](wchar_t c) { 
                              return (c >= L'A' && c <= L'Z') ? (c + 32) : c; 
                          });
            m_enabled.store(value == L"1" || value == L"true");
        }
        else if (line.find(L"interval=") == 0)
        {
            std::wstring value = line.substr(9);
            // 移除空白字符
            value.erase(0, value.find_first_not_of(L" \t"));
            value.erase(value.find_last_not_of(L" \t") + 1);
            DWORD interval = _wtoi(value.c_str());
            if (interval < MIN_INTERVAL_MINUTES || interval > MAX_INTERVAL_MINUTES)
            {
                interval = DEFAULT_INTERVAL_MINUTES;  // 默认值
            }
            m_intervalMinutes.store(interval);
        }
    }
    
    file.close();
    m_dirty.store(false);  // 加载后重置dirty标记
    LeaveCriticalSection(&m_cs);
    return true;
}

bool ConfigManager::Save()
{
    EnterCriticalSection(&m_cs);
    
    // 如果配置未修改，跳过保存
    if (!m_dirty.load())
    {
        LeaveCriticalSection(&m_cs);
        return true;
    }
    
    std::wstring path = GetConfigPath();
    std::wofstream file(path, std::ios::out | std::ios::trunc);
    
    if (!file.is_open())
    {
        LeaveCriticalSection(&m_cs);
        return false;
    }
    
    // 写入配置
    file << L"enabled=" << (m_enabled.load() ? L"1" : L"0") << std::endl;
    file << L"interval=" << m_intervalMinutes.load() << std::endl;
    
    file.close();
    m_dirty.store(false);  // 保存后重置dirty标记
    LeaveCriticalSection(&m_cs);
    return true;
}

void ConfigManager::SetEnabled(bool enabled)
{
    bool oldValue = m_enabled.load();
    m_enabled.store(enabled);
    if (oldValue != enabled)
    {
        SetDirty();
    }
}

void ConfigManager::SetIntervalMinutes(DWORD minutes)
{
    // 验证范围
    if (minutes < MIN_INTERVAL_MINUTES || minutes > MAX_INTERVAL_MINUTES)
    {
        minutes = DEFAULT_INTERVAL_MINUTES;  // 默认值
    }
    
    DWORD oldValue = m_intervalMinutes.load();
    m_intervalMinutes.store(minutes);
    if (oldValue != minutes)
    {
        SetDirty();
    }
}

