#include "SingularityEditor3.h"

SingularityEditor::SingularityEditor(const char* /*platform*/)
{
    webView_ = IWebView::createWebView(800, 800);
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
