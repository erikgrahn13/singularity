#include "WinWebView.h"
#include "SingularityParameter.h"

#include <filesystem>
#include <variant>
#include <WebView2EnvironmentOptions.h>
#include <nlohmann/json.hpp>

using Microsoft::WRL::Callback;


std::unique_ptr<IWebView> IWebView::createWebView(int height, int width, IWebViewDelegate& delegate)
{
    return std::make_unique<WinWebView>(height, width, delegate);
}

HRESULT WinWebView::onCreateEnvironmentCompleted(HRESULT result, ICoreWebView2Environment * environment)
{
    environment_ = environment;

    return environment_->CreateCoreWebView2Controller(
                hwnd_, Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                                this, &WinWebView::OnCreateCoreWebView2ControllerCompleted)
                                .Get());
}

HRESULT WinWebView::OnWebMessageReceived(ICoreWebView2 *sender, ICoreWebView2WebMessageReceivedEventArgs *args)
{
    LPWSTR rawJson;
    args->get_WebMessageAsJson(&rawJson);
    
    std::wstring json(rawJson);
    CoTaskMemFree(rawJson);

    const auto message = nlohmann::json::parse(json);

    const auto type = message.at("type").get<std::string>();
    const auto id = message.at("id").get<std::string>();

    if(type == "setParameter")
    {
        const double value = message.at("value").get<double>();
        delegate_.setParameter(id, value);
    }
    else if(type == "getParameter")
    {
        const auto& info = delegate_.getParameterInfo(id);
        const auto value = delegate_.getParameter(id);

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

        nlohmann::json response = {
            {"id", id},
            {"result", {
                {"value", value},
                {"min", range.min},
                {"max", range.max},
                {"unit", info.unit}
            }}
        };

        const std::string script =
            "window.singularityReply(" +
            response.dump(-1, ' ', true) +
            ");";

        const std::wstring wideScript(script.begin(), script.end());

        return sender->ExecuteScript(wideScript.c_str(), nullptr);
    }

    return S_OK;
}


WinWebView::WinWebView(int height, int width, IWebViewDelegate& delegate) : IWebView(height, width, delegate)
{
    message_received_handler_ = Callback<ICoreWebView2WebMessageReceivedEventHandler>(
          this, &WinWebView::OnWebMessageReceived);
}

WinWebView::~WinWebView()
{
}

void WinWebView::navigate(std::string_view url)
{
    uri_ = url;
}

std::string WinWebView::content_root() const
{
    static int anchor;

    HMODULE hModule = NULL;
    GetModuleHandleExW(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&anchor),
        &hModule);
    wchar_t modulePath[MAX_PATH];
    GetModuleFileNameW(hModule, modulePath, MAX_PATH);
    std::filesystem::path dllPath(modulePath);

    std::filesystem::path resourcePath = dllPath.parent_path().parent_path() / "Resources";

    return resourcePath.string();
}

HRESULT WinWebView::OnCreateCoreWebView2ControllerCompleted(HRESULT result, ICoreWebView2Controller* controller)
{
    controller_ = controller;

    controller_->get_CoreWebView2(&webView_);

    RECT bounds{0, 0, width_, height_};

    controller_->put_Bounds(bounds);
    controller_->put_IsVisible(TRUE);

    ::EventRegistrationToken token;
    webView_->add_WebMessageReceived(message_received_handler_.Get(), &token);


    std::wstring transportApi = LR"JS(
        (() => {
            const pending = new Map();

            window.singularityReply = ({ id, result }) => {
                pending.get(id)?.(result);
                pending.delete(id);
            };

            window.singularityPostMessage = message => {
                const reply = message.type === "getParameter"
                    ? new Promise(resolve => pending.set(message.id, resolve))
                    : undefined;

                window.chrome.webview.postMessage(message);
                return reply;
            };
        })();
    )JS";

    webView_->AddScriptToExecuteOnDocumentCreated(transportApi.c_str(), nullptr);

    const std::string_view script{JSParameterApi};
    const std::wstring wideScript(script.begin(), script.end());

    webView_->AddScriptToExecuteOnDocumentCreated(wideScript.c_str(), nullptr);

    std::wstring wurl = std::wstring(uri_.begin(), uri_.end());
    return webView_->Navigate(wurl.c_str());
}


void WinWebView::attach(void *parentWindow)
{
    hwnd_ = static_cast<HWND>(parentWindow);

    auto options = Microsoft::WRL::Make<CoreWebView2EnvironmentOptions>();
    options->put_AdditionalBrowserArguments(
        L"--allow-file-access-from-files"
    );

    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr, nullptr, options.Get(),
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            this, &WinWebView::onCreateEnvironmentCompleted)
            .Get());
}
