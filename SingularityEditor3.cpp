#include "SingularityEditor3.h"

SingularityEditor::SingularityEditor(const char* /*platform*/)
{
}

void SingularityEditor::initializeView()
{
    // The native web view is created in attachView once the host supplies a parent.
}

void SingularityEditor::attachView(void* parentWindow)
{
    webView_ = IWebView::createWebView(500, 500, parentWindow);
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
