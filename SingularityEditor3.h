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
// #include PLUGIN_CLASS_HEADER
// #include <type_traits>

class SingularityEditor : public IWebViewDelegate {
public:

    explicit SingularityEditor(std::span<const Parameter> parameters, const char* platform = nullptr);
    double getParameter(std::string_view name) override;
    void setParameter(std::string_view name, double value) override;
    const Parameter& getParameterInfo(std::string_view name) const override;
    virtual bool popUiAudioBlock(UiAudioBlock& block) = 0;

    void initializeView();
    void navigate(std::string_view uri);
    void attachView(void* parentWindow);
    void showWindow();
    void setData(std::string_view name, const ActionValue& value);
    void notifyParameterChanged(const std::string& name, double value);
    std::optional<unsigned int> hitTestHelper(int xPos, int yPos);

    protected:
#if defined(__linux__)
    int getViewFileDescriptor()
    {
        return webView_ ? webView_->getFileDescriptor() : -1;
    }
#endif
    virtual double getParameterById(unsigned int id) = 0;
    virtual void setParameterById(unsigned int id, double value) = 0;
    std::optional<unsigned int> findParameterId(std::string_view name);
    virtual void requestResize(int width, int height) = 0;
    virtual void dispatchAction(std::string_view name, const ActionValue& value) = 0;

private:
    std::unique_ptr<IWebView> webView_;
    std::vector<Parameter> parameterDefinitions_;
    // using ParameterDefinitions = std::remove_cvref_t<decltype(PLUGIN_CLASS::getParameters())>;
    // ParameterDefinitions parameterDefinitions_ = PLUGIN_CLASS::getParameters();
};
