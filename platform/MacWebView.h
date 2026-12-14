#pragma once

#include "IWebView.h"

class MacWebView : public IWebView {
public:
    MacWebView(int height, int width);
    MacWebView(int height, int width, void* parentWindow);
    ~MacWebView() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
