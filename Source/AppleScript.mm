// macOS: run AppleScript inside the app (NSAppleScript), so the Automation permission prompt
// belongs to Kolektyw Ear Trainer itself and errors come back as text.
#import <Cocoa/Cocoa.h>
#include <juce_core/juce_core.h>

namespace sl
{
static NSString* toNS (const juce::String& s) { return [NSString stringWithUTF8String: s.toRawUTF8()]; }
static juce::String fromNS (NSString* s) { return s != nil ? juce::String::fromUTF8 ([s UTF8String]) : juce::String(); }

bool appIsRunning (const juce::String& bundleId)
{
    NSArray* apps = [NSRunningApplication runningApplicationsWithBundleIdentifier: toNS (bundleId)];
    return apps != nil && [apps count] > 0;
}

bool currentKeyIsRepeat()
{
    NSEvent* e = [NSApp currentEvent];
    return e != nil && [e type] == NSEventTypeKeyDown && [e isARepeat];
}

juce::String runAppleScript (const juce::String& source, int& errorCode, juce::String& errorText)
{
    errorCode = 0; errorText = {};
    @autoreleasepool
    {
        NSAppleScript* s = [[NSAppleScript alloc] initWithSource: toNS (source)];
        NSDictionary* err = nil;
        NSAppleEventDescriptor* res = [s executeAndReturnError: &err];
        juce::String out;
        if (res == nil)
        {
            if (err != nil)
            {
                errorCode = [[err objectForKey: NSAppleScriptErrorNumber] intValue];
                NSString* m = [err objectForKey: NSAppleScriptErrorMessage];
                if (m != nil) errorText = fromNS (m);
            }
            if (errorCode == 0) errorCode = -1;
        }
        else if ([res stringValue] != nil)
            out = fromNS ([res stringValue]);
        [s release];
        return out;
    }
}
}
