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

class SingularityEditor {
public:

    SingularityEditor();
    explicit SingularityEditor(const char* platform = nullptr);
    virtual double getParameter(unsigned int ) = 0;
    virtual void setParameter(unsigned int id, double value) = 0;
    virtual bool popUiAudioBlock(UiAudioBlock& block) = 0;

    void initializeView();
    void attachView(void* parentWindow);
    void showWindow();
    void setData(std::string_view name, const ActionValue& value);
    void notifyParameterChanged(const std::string& name);
    std::optional<unsigned int> hitTestHelper(int xPos, int yPos);

    protected:
    virtual void requestResize(int width, int height) = 0;
    virtual void dispatchAction(std::string_view name, const ActionValue& value) = 0;

private:
    std::unique_ptr<IWebView> webView_;
};