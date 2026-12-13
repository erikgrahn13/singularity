#include "X11WebView.h"

std::unique_ptr<IWebView> IWebView::createWebView(int height, int width)
{
    return std::make_unique<X11WebView>(height, width);
}

std::unique_ptr<IWebView> IWebView::createWebView(int height, int width, void* parentWindow)
{
    return std::make_unique<X11WebView>(height, width, parentWindow);
}

X11WebView::X11WebView(int height, int width) : IWebView(height, width)
{

}

X11WebView::X11WebView(int height, int width, void* parentWindow) : IWebView(height, width)
{
    // Assumes GTK has been initialized with an X11 display.
    plug_ = gtk_plug_new(reinterpret_cast<Window>(parentWindow));

    gtk_window_set_default_size(
        GTK_WINDOW(plug_), width, height);

    webView_ = WEBKIT_WEB_VIEW(webkit_web_view_new());

    gtk_container_add(
        GTK_CONTAINER(plug_),
        GTK_WIDGET(webView_));

    gtk_widget_show_all(plug_);
}