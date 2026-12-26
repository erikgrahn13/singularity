#pragma once

#include "IWebView.h"

#import <AppKit/AppKit.h>
#import <WebKit/WebKit.h>

class MacWebView : public IWebView {
public:
    MacWebView(int height, int width, IWebViewDelegate& delegate);
    ~MacWebView() override;

    void attach(void* parentWindow) override;
    std::string content_root() const override;
    void navigate(std::string_view uri) override;
    void notifyParameterChanged(std::string_view name, double value) override;

private:
    WKWebView* webView_{nil};
};
