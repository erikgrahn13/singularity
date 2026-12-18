#include "X11WebView.h"
#include <dlfcn.h>
#include <iostream>
#include <filesystem>

std::unique_ptr<IWebView> IWebView::createWebView(int height, int width)
{
    return std::make_unique<X11WebView>(height, width);
}

X11WebView::X11WebView(int height, int width) : IWebView(height, width)
{
    // Use shared-memory buffers to avoid the GBM allocation failure.
    g_setenv("WEBKIT_DMABUF_RENDERER_FORCE_SHM", "1", TRUE);

    if (!gdk_display_get_default())
        gdk_set_allowed_backends("x11");

    // Let REAPER initialize GTK while preserving its own window event handler.
    using GetSwellFunction = void* (*)(const char*);
    using ExtendedSwellApi = void* (*)(const char*, void*);
    auto getFunction = reinterpret_cast<GetSwellFunction>(dlsym(RTLD_DEFAULT, "SWELLAPI_GetFunc"));
    if (getFunction)
    {
        auto extendedApi = reinterpret_cast<ExtendedSwellApi>(getFunction("SWELL_ExtendedAPI"));
        if (extendedApi)
            extendedApi("LOAD_GTK", nullptr);
    }

    if (!gtk_init_check(nullptr, nullptr))
    {
        std::cerr << "Failed to initialize GTK" << std::endl;
        return;
    }

    auto* display = gdk_display_get_default();
    if (!display || !GDK_IS_X11_DISPLAY(display))
    {
        std::cerr << "No GTK X11 display available" << std::endl;
        return;
    }

    display_ = gdk_display_open(gdk_display_get_name(display));
    if (!display_)
    {
        std::cerr << "Failed to open WebView display" << std::endl;
        return;
    }
}

X11WebView::~X11WebView()
{
    if (plug_)
        gtk_widget_destroy(plug_);
}

void X11WebView::navigate(std::string_view url)
{
    uri_ = url;
}

void X11WebView::attach(void* parentWindow)
{
    if (!display_ || !parentWindow)
        return;

    if (plug_)
    {
        gtk_widget_destroy(plug_);
        webView_ = nullptr;
    }

    plug_ = gtk_plug_new_for_display(
        display_, reinterpret_cast<Window>(parentWindow));

    g_signal_connect(plug_, "destroy", G_CALLBACK(+[](GtkWidget*, gpointer data)
    {
        auto* self = static_cast<X11WebView*>(data);
        self->plug_ = nullptr;
        self->webView_ = nullptr;
    }), this);

    gtk_window_set_screen(
        GTK_WINDOW(plug_),
        gdk_display_get_default_screen(display_));


    gtk_window_set_default_size(GTK_WINDOW(plug_), width_, height_);

    webView_ = WEBKIT_WEB_VIEW(webkit_web_view_new());

    auto* manager = webkit_web_view_get_user_content_manager(webView_);
    g_signal_connect(
        manager,
        "script-message-received::singularity",
        G_CALLBACK(+[](WebKitUserContentManager*,
                    WebKitJavascriptResult* result,
                    gpointer userData)
        {
            auto* self = static_cast<X11WebView*>(userData);
            JSCValue* message =
                webkit_javascript_result_get_js_value(result);

            // Parse and validate the parameter ID/value here,
            // then forward them to the editor through a callback.
            std::cerr << "hej erik" << std::endl;
        }),
        this);
    webkit_user_content_manager_register_script_message_handler(manager, "parameter");

    auto* settings = webkit_web_view_get_settings(webView_);
    webkit_settings_set_enable_write_console_messages_to_stdout(settings, TRUE);
    webkit_settings_set_enable_developer_extras(settings, TRUE);

    gtk_container_add(GTK_CONTAINER(plug_), GTK_WIDGET(webView_));

    if (uri_.starts_with("http://") || uri_.starts_with("https://"))
    {
        webkit_web_view_load_uri(webView_, uri_.c_str());
    }
    else
    {
        webkit_settings_set_allow_file_access_from_file_urls(settings, TRUE);
        GError* error = nullptr;
        gchar* uri = g_filename_to_uri(uri_.c_str(), nullptr, &error);

        webkit_web_view_load_uri(webView_, uri);
        g_free(uri);
    }


    gtk_widget_grab_focus(GTK_WIDGET(webView_));
    gtk_widget_show_all(plug_);
}

int X11WebView::getFileDescriptor() const
{
    return display_ ? ConnectionNumber(gdk_x11_display_get_xdisplay(display_)) : -1;
}

std::string X11WebView::content_root() const
{
    static int anchor;
    Dl_info info;
    dladdr(&anchor, &info);

    std::filesystem::path dllPath(info.dli_fname);
    std::filesystem::path resourcePath = dllPath.parent_path().parent_path() / "Resources";

    return resourcePath.string();
}
