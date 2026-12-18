#pragma once
// #include <optional>
// #include <unordered_map>
// #include <type_traits>
// #include <utility>
// #include <iostream>

#include "SingularityPlugin.h"
#include "utilities/SingularityCommunication.h"
#include "platform/IWebView.h"

#include <memory>
#include <optional>

class SingularityEditor {
public:

    explicit SingularityEditor(const char* platform = nullptr);
    virtual double getParameter(unsigned int ) = 0;
    virtual void setParameter(unsigned int id, double value) = 0;
    virtual bool popUiAudioBlock(UiAudioBlock& block) = 0;

    void initializeView();
    void navigate(std::string_view uri);
    void attachView(void* parentWindow);
    void showWindow();
    void setData(std::string_view name, const ActionValue& value);
    void notifyParameterChanged(const std::string& name);
    std::optional<unsigned int> hitTestHelper(int xPos, int yPos);

    protected:
#if defined(__linux__)
    int getViewFileDescriptor()
    {
        return webView_ ? webView_->getFileDescriptor() : -1;
    }
#endif

    virtual void requestResize(int width, int height) = 0;
    virtual void dispatchAction(std::string_view name, const ActionValue& value) = 0;

private:
    std::unique_ptr<IWebView> webView_;
};
