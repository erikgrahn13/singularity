#include "SingularityEditor3.h"

SingularityEditor::SingularityEditor()
{
}

void SingularityEditor::attachView(void* parentWindow)
{
    webView_ = IWebView::createWebView(500, 500, parentWindow);
}