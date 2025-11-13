#include <e_check.h>
#include <wrl.h>
#include <windows.ui.notifications.h>
#include <windows.data.xml.dom.h>
#include <roapi.h>
#include <hstring.h>
#include <stdio.h>

#pragma comment(lib, "runtimeobject.lib")

using namespace Microsoft::WRL::Wrappers;
using namespace Microsoft::WRL;
using namespace ABI::Windows::UI::Notifications;
using namespace ABI::Windows::Data::Xml::Dom;

namespace
{
        bool g_init = false;
        Microsoft::WRL::ComPtr<IToastNotification> g_persistentNotification;
        Microsoft::WRL::ComPtr<IToastNotifier> g_notifier;
        Microsoft::WRL::ComPtr<IToastNotificationManagerStatics> g_toastManager;
        
        // 初始化ToastNotifier（复用，避免重复创建）
        bool EnsureNotifier()
        {
                if (g_notifier)
                {
                        return true;
                }
                
                if (!g_toastManager)
                {
                        HRESULT hr = Windows::Foundation::GetActivationFactory(
                            HStringReference(RuntimeClass_Windows_UI_Notifications_ToastNotificationManager).Get(),
                            &g_toastManager);
                        if (FAILED(hr))
                        {
                                return false;
                        }
                }
                
                HRESULT hr = g_toastManager->CreateToastNotifierWithId(
                    HStringReference(L"20-20-20").Get(), &g_notifier);
                return SUCCEEDED(hr);
        }
        
        // 创建Toast XML文档的辅助函数
        HRESULT CreateToastXml(const wchar_t* title, const wchar_t* msg, ComPtr<IXmlDocument>& toastXml)
        {
                if (!g_toastManager)
                {
                        HRESULT hr = Windows::Foundation::GetActivationFactory(
                            HStringReference(RuntimeClass_Windows_UI_Notifications_ToastNotificationManager).Get(),
                            &g_toastManager);
                        if (FAILED(hr))
                        {
                                return hr;
                        }
                }
                
                HRESULT hr = g_toastManager->GetTemplateContent(
                    ToastTemplateType::ToastTemplateType_ToastText02, &toastXml);
                if (FAILED(hr))
                {
                        return hr;
                }
                
                // 构建XML字符串
                wchar_t xmlBuffer[2048];
                swprintf_s(xmlBuffer, sizeof(xmlBuffer) / sizeof(wchar_t),
                          L"<?xml version=\"1.0\" encoding=\"utf-8\"?>"
                          L"<toast>"
                          L"<visual>"
                          L"<binding template=\"ToastText02\">"
                          L"<text id=\"1\">%s</text>"
                          L"<text id=\"2\">%s</text>"
                          L"</binding>"
                          L"</visual>"
                          L"</toast>",
                          title, msg);
                
                HString xmlString;
                hr = xmlString.Set(xmlBuffer);
                if (FAILED(hr))
                {
                        return hr;
                }
                
                ComPtr<IXmlDocumentIO> xmlDocIO;
                hr = toastXml.As(&xmlDocIO);
                if (SUCCEEDED(hr))
                {
                        hr = xmlDocIO->LoadXml(xmlString.Get());
                }
                
                return hr;
        }
}

bool ENotification::Init()
{
        if (g_init)
        {
                return true;
        }

        HRESULT hr = RoInitialize(RO_INIT_SINGLETHREADED);
        if (FAILED(hr))
        {
                printf("Failed to initialize Windows Runtime: 0x%08X\n", hr);
                return false;
        }
        g_init = true;
        return true;
}

void ENotification::Clean()
{
        // 清理持久通知
        if (g_notifier && g_persistentNotification)
        {
                g_notifier->Hide(g_persistentNotification.Get());
        }
        
        g_persistentNotification.Reset();
        g_notifier.Reset();
        g_toastManager.Reset();
        
        if (g_init)
        {
                RoUninitialize();
                g_init = false;
        }
}

bool ENotification::Send(const wchar_t *msg)
{
        return Send(L"通知", msg);
}

bool ENotification::Send(const wchar_t *title, const wchar_t *msg)
{
        if (!g_init)
        {
                if (!Init())
                {
                        return false;
                }
        }

        // 确保Notifier已初始化（复用）
        if (!EnsureNotifier())
        {
                return false;
        }

        // 创建XML文档
        ComPtr<IXmlDocument> toastXml;
        HRESULT hr = CreateToastXml(title, msg, toastXml);
        if (FAILED(hr))
        {
                return false;
        }

        // 创建通知对象
        ComPtr<IToastNotificationFactory> factory;
        hr = Windows::Foundation::GetActivationFactory(
            HStringReference(RuntimeClass_Windows_UI_Notifications_ToastNotification).Get(),
            &factory);

        if (FAILED(hr))
        {
                return false;
        }

        ComPtr<IToastNotification> notification;
        hr = factory->CreateToastNotification(toastXml.Get(), &notification);

        if (FAILED(hr))
        {
                return false;
        }

        // 显示通知（使用复用的notifier）
        hr = g_notifier->Show(notification.Get());
        return SUCCEEDED(hr);
}

bool ENotification::ShowPersistent(const wchar_t *title, const wchar_t *msg)
{
        if (!g_init)
        {
                if (!Init())
                {
                        return false;
                }
        }

        // 确保Notifier已初始化（复用）
        if (!EnsureNotifier())
        {
                return false;
        }

        // 创建XML文档（使用reminder场景）
        if (!g_toastManager)
        {
                HRESULT hr = Windows::Foundation::GetActivationFactory(
                    HStringReference(RuntimeClass_Windows_UI_Notifications_ToastNotificationManager).Get(),
                    &g_toastManager);
                if (FAILED(hr))
                {
                        return false;
                }
        }
        
        ComPtr<IXmlDocument> toastXml;
        HRESULT hr = g_toastManager->GetTemplateContent(
            ToastTemplateType::ToastTemplateType_ToastText02, &toastXml);
        if (FAILED(hr))
        {
                return false;
        }

        // 构建XML字符串（添加reminder场景）
        wchar_t xmlBuffer[2048];
        swprintf_s(xmlBuffer, sizeof(xmlBuffer) / sizeof(wchar_t),
                   L"<?xml version=\"1.0\" encoding=\"utf-8\"?>"
                   L"<toast scenario=\"reminder\" displayTimestamp=\"2024-01-01T00:00:00Z\">"
                   L"<visual>"
                   L"<binding template=\"ToastText02\">"
                   L"<text id=\"1\">%s</text>"
                   L"<text id=\"2\">%s</text>"
                   L"</binding>"
                   L"</visual>"
                   L"</toast>",
                   title, msg);
        
        HString xmlString;
        hr = xmlString.Set(xmlBuffer);
        if (FAILED(hr))
        {
                return false;
        }

        ComPtr<IXmlDocumentIO> xmlDocIO;
        hr = toastXml.As(&xmlDocIO);
        if (SUCCEEDED(hr))
        {
                hr = xmlDocIO->LoadXml(xmlString.Get());
        }

        if (FAILED(hr))
        {
                return false;
        }

        // 创建通知对象
        ComPtr<IToastNotificationFactory> factory;
        hr = Windows::Foundation::GetActivationFactory(
            HStringReference(RuntimeClass_Windows_UI_Notifications_ToastNotification).Get(),
            &factory);

        if (FAILED(hr))
        {
                return false;
        }

        hr = factory->CreateToastNotification(toastXml.Get(), &g_persistentNotification);
        if (FAILED(hr))
        {
                return false;
        }

        // 设置通知为持久（不自动消失）
        ComPtr<IToastNotification2> notification2;
        hr = g_persistentNotification.As(&notification2);
        if (SUCCEEDED(hr))
        {
                // 设置Tag以便后续更新
                HString tag;
                tag.Set(L"EyeProtectTimer");
                notification2->put_Tag(tag.Get());
                
                // 设置Group以便管理
                HString group;
                group.Set(L"EyeProtect");
                notification2->put_Group(group.Get());
        }

        // 显示通知（使用复用的notifier）
        hr = g_notifier->Show(g_persistentNotification.Get());
        return SUCCEEDED(hr);
}

bool ENotification::UpdatePersistent(const wchar_t *title, const wchar_t *msg)
{
        if (!g_init)
        {
                if (!Init())
                {
                        return false;
                }
        }
        
        // 确保Notifier已初始化（复用）
        if (!EnsureNotifier())
        {
                return false;
        }

        // 创建新的XML（使用reminder场景）
        if (!g_toastManager)
        {
                HRESULT hr = Windows::Foundation::GetActivationFactory(
                    HStringReference(RuntimeClass_Windows_UI_Notifications_ToastNotificationManager).Get(),
                    &g_toastManager);
                if (FAILED(hr))
                {
                        return false;
                }
        }

        ComPtr<IXmlDocument> toastXml;
        HRESULT hr = g_toastManager->GetTemplateContent(
            ToastTemplateType::ToastTemplateType_ToastText02, &toastXml);
        if (FAILED(hr))
        {
                return false;
        }

        wchar_t xmlBuffer[2048];
        swprintf_s(xmlBuffer, sizeof(xmlBuffer) / sizeof(wchar_t),
                   L"<?xml version=\"1.0\" encoding=\"utf-8\"?>"
                   L"<toast scenario=\"reminder\" displayTimestamp=\"2024-01-01T00:00:00Z\">"
                   L"<visual>"
                   L"<binding template=\"ToastText02\">"
                   L"<text id=\"1\">%s</text>"
                   L"<text id=\"2\">%s</text>"
                   L"</binding>"
                   L"</visual>"
                   L"</toast>",
                   title, msg);
        
        HString xmlString;
        hr = xmlString.Set(xmlBuffer);
        if (FAILED(hr))
        {
                return false;
        }

        ComPtr<IXmlDocumentIO> xmlDocIO;
        hr = toastXml.As(&xmlDocIO);
        if (SUCCEEDED(hr))
        {
                hr = xmlDocIO->LoadXml(xmlString.Get());
        }
        if (FAILED(hr))
        {
                return false;
        }

        ComPtr<IToastNotificationFactory> factory;
        hr = Windows::Foundation::GetActivationFactory(
            HStringReference(RuntimeClass_Windows_UI_Notifications_ToastNotification).Get(),
            &factory);
        if (FAILED(hr))
        {
                return false;
        }

        // 创建新通知对象
        ComPtr<IToastNotification> newNotification;
        hr = factory->CreateToastNotification(toastXml.Get(), &newNotification);
        if (FAILED(hr))
        {
                return false;
        }

        // 设置相同的Tag和Group以便替换旧通知
        ComPtr<IToastNotification2> notification2;
        hr = newNotification.As(&notification2);
        if (SUCCEEDED(hr))
        {
                HString tag;
                tag.Set(L"EyeProtectTimer");
                notification2->put_Tag(tag.Get());
                
                HString group;
                group.Set(L"EyeProtect");
                notification2->put_Group(group.Get());
        }

        // 如果已有通知，先隐藏（使用Tag和Group替换）
        if (g_persistentNotification)
        {
                // 使用Tag和Group来替换通知，这样更平滑
                g_notifier->Hide(g_persistentNotification.Get());
        }

        // 显示新通知（会自动替换相同Tag和Group的通知）
        hr = g_notifier->Show(newNotification.Get());
        if (SUCCEEDED(hr))
        {
                // 更新全局通知对象
                g_persistentNotification = newNotification;
        }
        return SUCCEEDED(hr);
}

bool ENotification::HidePersistent()
{
        if (g_notifier && g_persistentNotification)
        {
                g_notifier->Hide(g_persistentNotification.Get());
                g_persistentNotification.Reset();
                return true;
        }
        return false;
}
