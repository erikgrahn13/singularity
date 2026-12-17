#pragma once

#include "IWebView.h"

#include <gtk/gtkx.h>
#include <webkit2/webkit2.h>

class X11WebView : public IWebView {
public:
    X11WebView(int height, int width);
    X11WebView(int height, int width, void* parentWindow);
    ~X11WebView() override;

    void loadUri(std::string_view url) override;

    int getFileDescriptor() const override;
    void attach(void* parentWindow) override;

private:
    GtkWidget* plug_{nullptr};
    WebKitWebView* webView_{nullptr};
    GdkDisplay* display_{nullptr};
};
