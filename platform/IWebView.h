#pragma once

#include <memory>
#include <string_view>
#include <string>

class IWebView {
    public:
    static std::unique_ptr<IWebView> createWebView(int height, int width);

    virtual void navigate(std::string_view url) = 0;
    virtual std::string content_root() const = 0;
    virtual void attach(void* parentWindow) = 0;

    virtual ~IWebView() = default;

#if defined(__linux__)
    virtual int getFileDescriptor() const = 0;
#endif

    IWebView(int height, int width) : height_(height), width_(width)
    {}

protected:
    int height_;
    int width_;
    std::string uri_;
};

