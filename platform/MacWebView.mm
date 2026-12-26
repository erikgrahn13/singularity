#include "MacWebView.h"
#include "SingularityParameter.h"
#include <dlfcn.h>
#include <filesystem>
#include <variant>

@interface SingularityScriptMessageHandler : NSObject <WKScriptMessageHandlerWithReply>
@property(nonatomic, assign) IWebViewDelegate* delegate;
@end

@implementation SingularityScriptMessageHandler

- (void)userContentController:(WKUserContentController*)controller
     didReceiveScriptMessage:(WKScriptMessage*)message
                replyHandler:(void (^)(id, NSString*))replyHandler
{
    NSLog(@"Requested parameter: %@", message.body);

    NSDictionary* body = message.body;
    NSString* type = body[@"type"];
    NSString* name = body[@"id"];

    if ([type isEqualToString:@"setParameter"])
    {
        NSNumber* number = body[@"value"];
        double value = [number doubleValue];

        NSLog(@"Set parameter %@ to %f", name, value);
        self.delegate->setParameter([name UTF8String], value);
        replyHandler(nil, nil);
    }
    else if([type isEqualToString:@"beginGesture"])
    {
        NSLog(@"beginGesture called: %@", name);
        self.delegate->beginGesture([name UTF8String]);
        replyHandler(nil, nil);
    }
    else if([type isEqualToString:@"endGesture"])
    {
        NSLog(@"endGesture called: %@", name);
        self.delegate->endGesture([name UTF8String]);
        replyHandler(nil, nil);
    }
    else if([type isEqualToString:@"getParameter"])
    {
        std::string id = std::string([name UTF8String]);
        const auto& info = self.delegate->getParameterInfo(id);
        const auto value = self.delegate->getParameter(id);

        struct ParameterRange {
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

        replyHandler(@{
            @"value": @(value),
            @"min": @(range.min),
            @"max": @(range.max),
            @"unit": [NSString stringWithUTF8String:info.unit.c_str()]
        }, nil);
    }
    return;
}

@end

std::unique_ptr<IWebView> IWebView::createWebView(int height, int width, IWebViewDelegate& delegate)
{
    return std::make_unique<MacWebView>(height, width, delegate);
}

MacWebView::MacWebView(int height, int width, IWebViewDelegate& delegate)
    : IWebView(height, width, delegate)
{
}

MacWebView::~MacWebView()
{
    [webView_.configuration.userContentController
        removeScriptMessageHandlerForName:@"singularity"];
    [webView_ removeFromSuperview];
}

void MacWebView::attach(void* parentWindow)
{
        // On macOS, parentWindow must point to an NSView.
    NSView* parentView = (__bridge NSView*)parentWindow;

    WKWebViewConfiguration* configuration =
        [[WKWebViewConfiguration alloc] init];

    // TODO: THIS SHOULD ONLY BE ENABLED FOR DEBUG BUILDS
    [configuration.preferences setValue:@YES forKey:@"developerExtrasEnabled"];
    [configuration.preferences setValue:@YES
                            forKey:@"allowFileAccessFromFileURLs"];

    SingularityScriptMessageHandler* handler =
        [[SingularityScriptMessageHandler alloc] init];
    handler.delegate = &delegate_;

    [configuration.userContentController
        addScriptMessageHandlerWithReply:handler
                        contentWorld:[WKContentWorld pageWorld]
                                name:@"singularity"];

    NSString* transportApi =
        @"window.singularityPostMessage = function(message) {"
        "    return window.webkit.messageHandlers.singularity.postMessage(message);"
        "};";

    WKUserScript* transportApiScript = [[WKUserScript alloc]
        initWithSource:transportApi
        injectionTime:WKUserScriptInjectionTimeAtDocumentStart
        forMainFrameOnly:YES];
    [configuration.userContentController addUserScript:transportApiScript];

    NSString* apiScript = [NSString stringWithUTF8String:JSParameterApi];
    WKUserScript* parameterApiScript = [[WKUserScript alloc]
        initWithSource:apiScript
        injectionTime:WKUserScriptInjectionTimeAtDocumentStart
        forMainFrameOnly:YES];

    [configuration.userContentController addUserScript:parameterApiScript];

    webView_ = [[WKWebView alloc]
        initWithFrame:NSMakeRect(0, 0, width_, height_)
        configuration:configuration];

    // Follow changes to the parent view's size.
    webView_.autoresizingMask =
        NSViewWidthSizable | NSViewHeightSizable;

    [parentView addSubview:webView_];

    NSString* uri = [NSString stringWithUTF8String:uri_.c_str()];

    if ([uri hasPrefix:@"http://"] || [uri hasPrefix:@"https://"])
    {
        NSURL* url = [NSURL URLWithString:uri];
        [webView_ loadRequest:[NSURLRequest requestWithURL:url]];
    }
    else
    {
        NSURL* fileURL = [NSURL fileURLWithPath:uri];

        [webView_ loadFileURL:fileURL
            allowingReadAccessToURL:[fileURL URLByDeletingLastPathComponent]];
    }
}

void MacWebView::navigate(std::string_view uri)
{
    uri_ = uri;
}

std::string MacWebView::content_root() const
{
    static int anchor;
    Dl_info info;
    dladdr(&anchor, &info);

    std::filesystem::path dllPath(info.dli_fname);
    std::filesystem::path resourcePath = dllPath.parent_path().parent_path() / "Resources";

    return resourcePath.string();
}

void MacWebView::notifyParameterChanged(std::string_view name, double value)
{
    if (!webView_)
        return;

    NSString* parameterName = [[NSString alloc]
        initWithBytes:name.data()
        length:name.size()
        encoding:NSUTF8StringEncoding];

    if (!parameterName)
        return;

    [webView_
        callAsyncJavaScript:
            @"window.singularityParameterChanged(name, value);"
        arguments:@{
            @"name": parameterName,
            @"value": @(value)
        }
        inFrame:nil
        inContentWorld:[WKContentWorld pageWorld]
        completionHandler:nil];
}


