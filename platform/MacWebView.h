#pragma once

#include "IWebView.h"

#import <AppKit/AppKit.h>
#import <WebKit/WebKit.h>

class MacWebView : public IWebView {
public:
    MacWebView(int height, int width);
    ~MacWebView() override;

    void attach(void* parentWindow) override;
    std::string content_root() const override;
    void navigate(std::string_view uri) override;


private:
    WKWebView* webView{nil};
};
