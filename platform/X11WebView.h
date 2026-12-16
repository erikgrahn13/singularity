#pragma once

#include "IWebView.h"

// #include <X11/Xlib.h>
#include <gtk/gtkx.h>
#include <webkit2/webkit2.h>

class X11WebView : public IWebView {
public:
    X11WebView(int height, int width);
    X11WebView(int height, int width, void* parentWindow);
    ~X11WebView() override;

    int getFileDescriptor() const override;
    void attachToParent(void* parentWindow) override;

private:
    // Display* display_{nullptr};
    // Window window_{0};
    GtkWidget* plug_{nullptr};
    WebKitWebView* webView_{nullptr};
    GdkDisplay* display_{nullptr};
};
