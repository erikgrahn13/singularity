#include "MacWebView.h"
#include <dlfcn.h>
#include <filesystem>

@interface SingularityScriptMessageHandler : NSObject <WKScriptMessageHandlerWithReply>
@end

@implementation SingularityScriptMessageHandler

- (void)userContentController:(WKUserContentController*)controller
     didReceiveScriptMessage:(WKScriptMessage*)message
                replyHandler:(void (^)(id, NSString*))replyHandler
{
    NSLog(@"Requested parameter: %@", message.body);

    replyHandler(@99, nil);
}

@end

std::unique_ptr<IWebView> IWebView::createWebView(int height, int width)
{
    return std::make_unique<MacWebView>(height, width);
}

MacWebView::MacWebView(int height, int width)
    : IWebView(height, width)
{
}

MacWebView::~MacWebView()
{
    [webView.configuration.userContentController
        removeScriptMessageHandlerForName:@"singularity"];
    [webView removeFromSuperview];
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

    [configuration.userContentController
        addScriptMessageHandlerWithReply:handler
                        contentWorld:[WKContentWorld pageWorld]
                                name:@"singularity"];

    WKWebView* webView = [[WKWebView alloc]
        initWithFrame:NSMakeRect(0, 0, width_, height_)
        configuration:configuration];
    webView = webView;

    // Follow changes to the parent view's size.
    webView.autoresizingMask =
        NSViewWidthSizable | NSViewHeightSizable;

    [parentView addSubview:webView];

    NSString* uri = [NSString stringWithUTF8String:uri_.c_str()];

    if ([uri hasPrefix:@"http://"] || [uri hasPrefix:@"https://"])
    {
        NSURL* url = [NSURL URLWithString:uri];
        [webView loadRequest:[NSURLRequest requestWithURL:url]];
    }
    else
    {
        NSURL* fileURL = [NSURL fileURLWithPath:uri];

        [webView loadFileURL:fileURL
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


