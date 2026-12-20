#pragma once

#include <memory>
#include <string_view>
#include <string>

struct Parameter;

class IWebViewDelegate
{
public:
    virtual ~IWebViewDelegate() = default;

    virtual double getParameter(std::string_view name) = 0;
    virtual void setParameter(std::string_view name, double value) = 0;
    virtual const Parameter& getParameterInfo(std::string_view name) const = 0;
};

class IWebView {
    public:
    static std::unique_ptr<IWebView> createWebView(int height, int width, IWebViewDelegate& delegate);

    virtual void navigate(std::string_view url) = 0;
    virtual std::string content_root() const = 0;
    virtual void attach(void* parentWindow) = 0;

    virtual ~IWebView() = default;

#if defined(__linux__)
    virtual int getFileDescriptor() const = 0;
#endif

    IWebView(int height, int width, IWebViewDelegate& delegate) : height_(height), width_(width), delegate_(delegate)
    {}

protected:
    int height_;
    int width_;
    std::string uri_;
    IWebViewDelegate& delegate_;
};

