#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "IWebView.h"

#include <wrl.h>
#include <WebView2.h>

class WinWebView : public IWebView {
public:
    WinWebView(int height, int width, IWebViewDelegate& delegate);
    ~WinWebView() override;

    void navigate(std::string_view url) override;
    std::string content_root() const override;

    void attach(void* parentWindow) override;

private:
    HWND hwnd_{nullptr};
    HRESULT onCreateEnvironmentCompleted(HRESULT result, ICoreWebView2Environment * environment);
    HRESULT OnCreateCoreWebView2ControllerCompleted(HRESULT result, ICoreWebView2Controller* controller);
    HRESULT OnWebMessageReceived(ICoreWebView2 *sender, ICoreWebView2WebMessageReceivedEventArgs *args);
    Microsoft::WRL::ComPtr<ICoreWebView2Environment> environment_;
    Microsoft::WRL::ComPtr<ICoreWebView2Controller> controller_;
    Microsoft::WRL::ComPtr<ICoreWebView2> webView_;
    Microsoft::WRL::ComPtr<ICoreWebView2WebMessageReceivedEventHandler> message_received_handler_;
};