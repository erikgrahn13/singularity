#pragma once

#include <memory>
#include <string_view>
#include <string>

struct Parameter;

class IWebViewDelegate
{
public:
    virtual ~IWebViewDelegate() = default;

    virtual void beginGesture(std::string_view name) = 0;
    virtual void endGesture(std::string_view name) = 0;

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
    virtual void notifyParameterChanged(std::string_view name, double value) = 0;

    virtual ~IWebView() = default;

#if defined(__linux__)
    virtual int getFileDescriptor() const = 0;
#endif

    IWebView(int height, int width, IWebViewDelegate& delegate) : height_(height), width_(width), delegate_(delegate)
    {}

    static inline constexpr char JSParameterApi[] = R"JS(
        const parameterStates = new Map()
        const parameterUpdates = new Map()

        window.singularityParameterChanged = function(name, value) {
            parameterUpdates.get(name)?.(value)
        }

        window.getParameter = function(name) {
        if (parameterStates.has(name))
            return parameterStates.get(name)

        let value
        const listeners = new Set()

        function update(next) {
            value = next
            for (const listener of listeners)
            listener(value)
        }

        const state = {
            min: undefined,
            max: undefined,
            unit: undefined,

            getValue() {
            return value
            },

            setValue(next) {
            update(next)
            return window.singularityPostMessage({
                type: 'setParameter',
                id: name,
                value: next,
            })
            },

            subscribe(listener) {
            listeners.add(listener)
            listener(value)
            return () => listeners.delete(listener)
            },

            beginGesture() {
                return window.singularityPostMessage({
                    type: 'beginGesture',
                    id: name,
                })
            },

            endGesture() {
                return window.singularityPostMessage({
                    type: 'endGesture',
                    id: name,
                })
            },
        }

        parameterStates.set(name, state)
        parameterUpdates.set(name, update)

        window.singularityPostMessage({
            type: 'getParameter',
            id: name,
        }).then(info => {
            state.min = info.min
            state.max = info.max
            state.unit = info.unit
            update(info.value)
        }).catch(console.error)

        return state
        }
    )JS";

protected:
    int height_;
    int width_;
    std::string uri_;
    IWebViewDelegate& delegate_;
};

