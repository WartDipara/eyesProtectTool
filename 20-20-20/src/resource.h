#ifndef _RESOURCE_H_
#define _RESOURCE_H_

// 菜单ID
#define IDM_TOGGLE          2001
#define IDM_TEST             2002
#define IDM_EXIT             2003

// 窗口消息
#define WM_TRAYICON         (WM_USER + 1)
#define WM_TIMER_ELAPSED    (WM_USER + 2)  // 定时器到达间隔时间
#define WM_TIMER_RESET      (WM_USER + 3)  // 重置定时器

// 图标ID
#define IDI_MAIN            3001

// 常量定义
#define DEFAULT_INTERVAL_MINUTES    20      // 默认间隔时间（mins）
#define MAX_INTERVAL_MINUTES        1440    // 最大间隔时间（mins）
#define MIN_INTERVAL_MINUTES        1       // 最小间隔时间（mins）
#define TRAY_TOOLTIP_UPDATE_INTERVAL 1000   // tooltip更新间隔（ms）
#define TIMER_CHECK_INTERVAL        500     // 定时器检查间隔（ms）

// 控件ID
#define IDC_BTN_TOGGLE      1001
#define IDC_BTN_TEST        1002
#define IDC_STATIC_STATUS   1003
#define IDC_STATIC_TIMER    1004

#endif

