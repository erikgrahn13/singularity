#include "X11WebView.h"
#include "SingularityParameter.h"
#include <dlfcn.h>
#include <iostream>
#include <filesystem>
#include <variant>
#include <type_traits>

std::unique_ptr<IWebView> IWebView::createWebView(int height, int width, IWebViewDelegate& delegate)
{
    return std::make_unique<X11WebView>(height, width, delegate);
}

X11WebView::X11WebView(int height, int width, IWebViewDelegate& delegate) : IWebView(height, width, delegate)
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
        "script-message-with-reply-received::singularity",
        G_CALLBACK(+[](WebKitUserContentManager*,
                       JSCValue* message,
                       WebKitScriptMessageReply* reply,
                       gpointer userData) -> gboolean
        {
            auto* self = static_cast<X11WebView*>(userData);

            JSCValue* typeProperty = jsc_value_object_get_property(message, "type");
            JSCValue* idProperty = jsc_value_object_get_property(message, "id");
            JSCValue* valueProperty = jsc_value_object_get_property(message, "value");

            gchar* type = jsc_value_to_string(typeProperty);

            if(g_strcmp0(type, "setParameter") == 0)
            {
                // const double id = jsc_value_to_double(idProperty);
                gchar* id = jsc_value_to_string(idProperty);
                const double value = jsc_value_to_double(valueProperty);

                self->delegate_.setParameter(id, value);
            }
            else if(g_strcmp0(type, "getParameter") == 0)
            {
                gchar* id = jsc_value_to_string(idProperty);

                const auto& info = self->delegate_.getParameterInfo(id);
                const auto value = self->delegate_.getParameter(id);

                struct ParameterRange
                {
                    double min;
                    double max;
                };

                const auto range = std::visit(
                    [](const auto& definition) -> ParameterRange
                    {
                        using T = std::decay_t<decltype(definition)>;

                        if constexpr (std::is_same_v<T, ContinuousParameter> ||
                                      std::is_same_v<T, SteppedParameter>)
                        {
                            return {static_cast<double>(definition.minValue),
                                    static_cast<double>(definition.maxValue)};
                        }
                        else if constexpr (std::is_same_v<T, BooleanParameter>)
                        {
                            return {0.0, 1.0};
                        }
                        else if constexpr (std::is_same_v<T, ChoiceParameter>)
                        {
                            return {0.0, definition.choices.empty()
                                ? 0.0
                                : static_cast<double>(definition.choices.size() - 1)};
                        }
                    },
                    info.definition);

                auto* context = jsc_value_get_context(message);
                auto* response = jsc_value_new_object(context, nullptr, nullptr);

                auto* property = jsc_value_new_number(context, value);
                jsc_value_object_set_property(response, "value", property);
                g_object_unref(property);

                property = jsc_value_new_number(context, range.min);
                jsc_value_object_set_property(response, "min", property);

                property = jsc_value_new_number(context, range.max);
                jsc_value_object_set_property(response, "max", property);

                g_object_unref(property);

                auto* unit = jsc_value_new_string(context, info.unit.c_str());
                jsc_value_object_set_property(response, "unit", unit);
                g_object_unref(unit);

                webkit_script_message_reply_return_value(reply, response);

                g_free(id);
                g_object_unref(response);
            }

            g_free(type);

            g_object_unref(typeProperty);
            g_object_unref(idProperty);
            g_object_unref(valueProperty);

            return TRUE;
        }),
        this);
    webkit_user_content_manager_register_script_message_handler_with_reply(manager, "singularity", nullptr);

    const char* api = R"JS(
        const parameterStates = new Map()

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
            ready: false,

            getValue() {
            return value
            },

            setValue(next) {
            update(next)
            return window.webkit.messageHandlers.singularity.postMessage({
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
        }

        parameterStates.set(name, state)

        window.webkit.messageHandlers.singularity.postMessage({
            type: 'getParameter',
            id: name,
        }).then(info => {
            state.min = info.min
            state.max = info.max
            state.unit = info.unit
            state.ready = true
            update(info.value)
        }).catch(console.error)

        return state
        }
    )JS";

    auto* script = webkit_user_script_new(
        api,
        WEBKIT_USER_CONTENT_INJECT_TOP_FRAME,
        WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START,
        nullptr,
        nullptr);

    webkit_user_content_manager_add_script(manager, script);
    webkit_user_script_unref(script);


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
