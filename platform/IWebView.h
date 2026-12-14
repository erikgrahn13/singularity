#pragma once

#include <memory>

class IWebView {
    public:
    static std::unique_ptr<IWebView> createWebView(int height, int width);
    static std::unique_ptr<IWebView> createWebView(int height, int width, void* parentWindow);

    virtual ~IWebView() = default;

    IWebView(int height, int width) : height_(height), width_(width)
    {}

    IWebView(int height, int width, void* parentWindow) : height_(height), width_(width)
    {}

protected:
    int height_;
    int width_;
};

