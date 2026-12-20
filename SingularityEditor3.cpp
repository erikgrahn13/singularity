#include "SingularityEditor3.h"

SingularityEditor::SingularityEditor(std::span<const Parameter> parameters, const char* /*platform*/)
 : parameterDefinitions_(parameters.begin(), parameters.end())
{
    webView_ = IWebView::createWebView(800, 800, *this);
}

void SingularityEditor::attachView(void* parentWindow)
{
    webView_->attach(parentWindow);
}

void SingularityEditor::showWindow()
{
    // The host controls the visibility of the embedded web view.
}

void SingularityEditor::setData(std::string_view /*name*/, const ActionValue& /*value*/)
{
    // TODO: Forward action results when the JavaScript bridge is implemented.
}

void SingularityEditor::notifyParameterChanged(const std::string& /*name*/)
{
    // TODO: Forward parameter changes when the JavaScript bridge is implemented.
}

std::optional<unsigned int> SingularityEditor::hitTestHelper(int /*xPos*/, int /*yPos*/)
{
    // The web view does not yet expose parameter hit testing.
    return std::nullopt;
}

void SingularityEditor::navigate(std::string_view uri)
{
    if (uri.starts_with("http://") || uri.starts_with("https://"))
    {
        webView_->navigate(uri);
    }
    else
    {
        webView_->navigate(
            webView_->content_root() + "/" + std::string(uri));
    }
}

std::optional<unsigned int> SingularityEditor::findParameterId(std::string_view name)
{
    for (const auto& parameter : parameterDefinitions_)
    {
        if (parameter.name == name)
            return parameter.id;
    }

    return std::nullopt;
}

double SingularityEditor::getParameter(std::string_view name)
{
    const auto id = findParameterId(name);

    return getParameterById(*id);
}

void SingularityEditor::setParameter(
    std::string_view name, double value)
{
    const auto id = findParameterId(name);

    setParameterById(*id, value);
}

const Parameter &SingularityEditor::getParameterInfo(std::string_view name) const
{
    for (const auto& parameter : parameterDefinitions_)
    {
        if (parameter.name == name)
            return parameter;
    }
}
