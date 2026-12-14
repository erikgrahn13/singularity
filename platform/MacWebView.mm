#include "MacWebView.h"

#import <AppKit/AppKit.h>
#import <WebKit/WebKit.h>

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

struct MacWebView::Impl
{
    WKWebView* webView{nil};
};

std::unique_ptr<IWebView> IWebView::createWebView(int height, int width)
{
    return std::make_unique<MacWebView>(height, width);
}

std::unique_ptr<IWebView> IWebView::createWebView(int height, int width, void* parentWindow)
{
    return std::make_unique<MacWebView>(height, width, parentWindow);
}

MacWebView::MacWebView(int height, int width)
    : MacWebView(height, width, nullptr)
{
}

MacWebView::MacWebView(int height, int width, void* parentWindow)
    : IWebView(height, width), impl_(std::make_unique<Impl>())
{
    // On macOS, parentWindow must point to an NSView.
    NSView* parentView = (__bridge NSView*)parentWindow;

    WKWebViewConfiguration* configuration =
        [[WKWebViewConfiguration alloc] init];

    // TODO: THIS SHOULD ONLY BE ENABLED FOR DEBUG BUILDS
    [configuration.preferences setValue:@YES forKey:@"developerExtrasEnabled"];

    SingularityScriptMessageHandler* handler =
        [[SingularityScriptMessageHandler alloc] init];

    [configuration.userContentController
        addScriptMessageHandlerWithReply:handler
                        contentWorld:[WKContentWorld pageWorld]
                                name:@"singularity"];

    WKWebView* webView = [[WKWebView alloc]
        initWithFrame:NSMakeRect(0, 0, width, height)
        configuration:configuration];
    impl_->webView = webView;

    // Follow changes to the parent view's size.
    webView.autoresizingMask =
        NSViewWidthSizable | NSViewHeightSizable;

    [parentView addSubview:webView];

    NSURL* url = [NSURL URLWithString:@"http://localhost:5173"];
    NSURLRequest* request = [NSURLRequest requestWithURL:url];
    [webView loadRequest:request];
}

MacWebView::~MacWebView()
{
    [impl_->webView.configuration.userContentController
        removeScriptMessageHandlerForName:@"singularity"];
    [impl_->webView removeFromSuperview];
}
