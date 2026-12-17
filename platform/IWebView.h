#pragma once

#include <memory>

class IWebView {
    public:
    static std::unique_ptr<IWebView> createWebView(int height, int width);
    static std::unique_ptr<IWebView> createWebView(int height, int width, void* parentWindow);

    virtual void loadUri(std::string_view url) = 0;

    virtual ~IWebView() = default;

#if defined(__linux__)
    virtual int getFileDescriptor() const = 0;
    virtual void attach(void* parentWindow) = 0;
#endif

    IWebView(int height, int width) : height_(height), width_(width)
    {}

    IWebView(int height, int width, void* parentWindow) : height_(height), width_(width)
    {}

protected:
    int height_;
    int width_;
    std::string uri_;
};

