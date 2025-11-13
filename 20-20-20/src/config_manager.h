#ifndef _CONFIG_MANAGER_H_
#define _CONFIG_MANAGER_H_
#include <Windows.h>
#include <string>
#include <atomic>

class ConfigManager
{
public:
    static ConfigManager& GetInstance();
    ~ConfigManager();
    
    bool Load();
    bool Save();
    
    bool IsEnabled() const { return m_enabled.load(); }
    void SetEnabled(bool enabled);
    
    DWORD GetIntervalMinutes() const { return m_intervalMinutes.load(); }
    void SetIntervalMinutes(DWORD minutes);

private:
    ConfigManager();
    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;
    
    std::wstring GetConfigPath() const;
    bool IsDirty() const { return m_dirty.load(); }
    void SetDirty(bool dirty = true) { m_dirty.store(dirty); }
    
    std::atomic<bool> m_enabled;
    std::atomic<DWORD> m_intervalMinutes;
    std::atomic<bool> m_dirty;  // 标记配置是否已修改，需要保存
    mutable CRITICAL_SECTION m_cs;  // 保护文件操作
};

#endif

