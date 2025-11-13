#ifndef _E_CHECK_H_
#define _E_CHECK_H_
#include <Windows.h>

class ENotification
{
public:
        static bool Init();
        // 清空资源
        static void Clean();
        // 简单消息
        static bool Send(const wchar_t *msg);
        // 带标题的消息
        static bool Send(const wchar_t *title, const wchar_t *msg);
        
        // 持久通知相关
        static bool ShowPersistent(const wchar_t *title, const wchar_t *msg);
        static bool UpdatePersistent(const wchar_t *title, const wchar_t *msg);
        static bool HidePersistent();
};
#endif