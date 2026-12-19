#include "WinWebView.h"

using Microsoft::WRL::Callback;


std::unique_ptr<IWebView> IWebView::createWebView(int height, int width)
{
    return std::make_unique<WinWebView>(height, width);
}

HRESULT WinWebView::onCreateEnvironmentCompleted(HRESULT result, ICoreWebView2Environment * environment)
{
    environment_ = environment;

    return environment_->CreateCoreWebView2Controller(
                hwnd_, Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                                this, &WinWebView::OnCreateCoreWebView2ControllerCompleted)
                                .Get());
}

WinWebView::WinWebView(int height, int width) : IWebView(height, width)
{

}

WinWebView::~WinWebView()
{
}

void WinWebView::navigate(std::string_view url)
{
}

std::string WinWebView::content_root() const
{
    return std::string();
}

HRESULT WinWebView::OnCreateCoreWebView2ControllerCompleted(HRESULT result, ICoreWebView2Controller* controller)
{
    controller_ = controller;

    controller_->get_CoreWebView2(&webView_);

    RECT bounds{0, 0, width_, height_};

    controller_->put_Bounds(bounds);
    controller_->put_IsVisible(TRUE);

    return webView_->Navigate(
        L"http://192.168.122.1:5173/"
    );
}


void WinWebView::attach(void *parentWindow)
{
    hwnd_ = static_cast<HWND>(parentWindow);

    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr, nullptr, nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            this, &WinWebView::onCreateEnvironmentCompleted)
            .Get());
}
