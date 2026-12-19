// macOS: put an NSVisualEffectView behind the JUCE view, so the desktop shows through blurred (the "launcher" look).
#import <Cocoa/Cocoa.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace sl
{
bool enableVibrancy (juce::Component& window)
{
    auto* peer = window.getPeer();
    if (peer == nullptr) return false;
    NSView* view = (NSView*) peer->getNativeHandle();
    NSWindow* win = [view window];
    if (win == nil || [win contentView] != view) return false;

    [win setOpaque: NO];
    [win setBackgroundColor: [NSColor clearColor]];
    [win setTitlebarAppearsTransparent: YES];

    NSVisualEffectView* fx = [[NSVisualEffectView alloc] initWithFrame: [view frame]];
    [fx setMaterial: NSVisualEffectMaterialUnderWindowBackground];
    [fx setBlendingMode: NSVisualEffectBlendingModeBehindWindow];
    [fx setState: NSVisualEffectStateActive];
    [fx setAppearance: [NSAppearance appearanceNamed: NSAppearanceNameDarkAqua]];
    [fx setAutoresizingMask: NSViewWidthSizable | NSViewHeightSizable];

    [view retain];
    [win setContentView: fx];
    [view setFrame: [fx bounds]];
    [view setAutoresizingMask: NSViewWidthSizable | NSViewHeightSizable];
    [fx addSubview: view];
    [view release];
    [fx release];
    [win makeFirstResponder: view];
    return true;
}
}
