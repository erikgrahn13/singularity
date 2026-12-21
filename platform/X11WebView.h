#pragma once

#include "IWebView.h"

#include <gtk/gtkx.h>
#include <webkit2/webkit2.h>

class X11WebView : public IWebView {
public:
    X11WebView(int height, int width, IWebViewDelegate& delegate);
    ~X11WebView() override;

    void navigate(std::string_view url) override;
    std::string content_root() const override;

    int getFileDescriptor() const override;
    void attach(void* parentWindow) override;
    void notifyParameterChanged(std::string_view name, double value) override;

private:
    GtkWidget* plug_{nullptr};
    WebKitWebView* webView_{nullptr};
    GdkDisplay* display_{nullptr};
};
