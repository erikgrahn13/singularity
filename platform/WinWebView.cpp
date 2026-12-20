#include "WinWebView.h"
#include <filesystem>
#include <WebView2EnvironmentOptions.h>

using Microsoft::WRL::Callback;


std::unique_ptr<IWebView> IWebView::createWebView(int height, int width, IWebViewDelegate& delegate)
{
    return std::make_unique<WinWebView>(height, width, delegate);
}

HRESULT WinWebView::onCreateEnvironmentCompleted(HRESULT result, ICoreWebView2Environment * environment)
{
    environment_ = environment;

    return environment_->CreateCoreWebView2Controller(
                hwnd_, Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                                this, &WinWebView::OnCreateCoreWebView2ControllerCompleted)
                                .Get());
}

WinWebView::WinWebView(int height, int width, IWebViewDelegate& delegate) : IWebView(height, width, delegate)
{

}

WinWebView::~WinWebView()
{
}

void WinWebView::navigate(std::string_view url)
{
    uri_ = url;
}

std::string WinWebView::content_root() const
{
    static int anchor;

    HMODULE hModule = NULL;
    GetModuleHandleExW(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&anchor),
        &hModule);
    wchar_t modulePath[MAX_PATH];
    GetModuleFileNameW(hModule, modulePath, MAX_PATH);
    std::filesystem::path dllPath(modulePath);

    std::filesystem::path resourcePath = dllPath.parent_path().parent_path() / "Resources";

    return resourcePath.string();
}

HRESULT WinWebView::OnCreateCoreWebView2ControllerCompleted(HRESULT result, ICoreWebView2Controller* controller)
{
    controller_ = controller;

    controller_->get_CoreWebView2(&webView_);

    RECT bounds{0, 0, width_, height_};

    controller_->put_Bounds(bounds);
    controller_->put_IsVisible(TRUE);

    std::wstring wurl = std::wstring(uri_.begin(), uri_.end());
    return webView_->Navigate(wurl.c_str());
}


void WinWebView::attach(void *parentWindow)
{
    hwnd_ = static_cast<HWND>(parentWindow);

    auto options = Microsoft::WRL::Make<CoreWebView2EnvironmentOptions>();
    options->put_AdditionalBrowserArguments(
        L"--allow-file-access-from-files"
    );

    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr, nullptr, options.Get(),
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            this, &WinWebView::onCreateEnvironmentCompleted)
            .Get());
}
