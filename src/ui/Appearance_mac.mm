// macOS part of ui/Appearance: the title bar takes the window colour.
#import <AppKit/AppKit.h>

#include <QtGlobal>

/// `nsView` is a QWidget::winId() (an NSView*); `rgb` is 0xRRGGBB. The title bar is made
/// transparent, so it shows the window's background colour, which is set to `rgb`.
void su_tintTitleBar(quintptr nsView, unsigned int rgb)
{
    NSView* view = (__bridge NSView*)reinterpret_cast<void*>(nsView);
    NSWindow* window = view.window;
    if (!window) {
        return;
    }
    window.titlebarAppearsTransparent = YES;
    window.backgroundColor = [NSColor colorWithSRGBRed:((rgb >> 16) & 0xFF) / 255.0
                                                 green:((rgb >> 8) & 0xFF) / 255.0
                                                  blue:(rgb & 0xFF) / 255.0
                                                 alpha:1.0];
}
