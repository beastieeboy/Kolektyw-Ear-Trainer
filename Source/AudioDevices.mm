// macOS: does this output device (an aggregate / Multi-Output Device) contain BlackHole?
#import <Foundation/Foundation.h>
#import <CoreAudio/CoreAudio.h>
#import <AVFoundation/AVFoundation.h>
#include <juce_core/juce_core.h>

namespace sl
{
static juce::String stringProperty (AudioObjectID id, AudioObjectPropertySelector sel)
{
    AudioObjectPropertyAddress a { sel, kAudioObjectPropertyScopeGlobal, 0 };
    CFStringRef s = nullptr;
    UInt32 size = sizeof (s);
    if (AudioObjectGetPropertyData (id, &a, 0, nullptr, &size, &s) != noErr || s == nullptr) return {};
    const auto r = juce::String::fromCFString (s);
    CFRelease (s);
    return r;
}

// "Don't Allow" makes macOS deliver silence from every input, BlackHole included
bool microphoneDenied()
{
    if (@available (macOS 10.14, *))
    {
        const auto s = [AVCaptureDevice authorizationStatusForMediaType: AVMediaTypeAudio];
        return s == AVAuthorizationStatusDenied || s == AVAuthorizationStatusRestricted;
    }
    return false;
}

bool aggregateContainsBlackHole (const juce::String& deviceName)
{
    AudioObjectPropertyAddress a { kAudioHardwarePropertyDevices, kAudioObjectPropertyScopeGlobal, 0 };
    UInt32 size = 0;
    if (AudioObjectGetPropertyDataSize (kAudioObjectSystemObject, &a, 0, nullptr, &size) != noErr || size == 0) return false;
    std::vector<AudioObjectID> ids (size / sizeof (AudioObjectID));
    if (AudioObjectGetPropertyData (kAudioObjectSystemObject, &a, 0, nullptr, &size, ids.data()) != noErr) return false;
    ids.resize (size / sizeof (AudioObjectID));

    for (auto id : ids)
    {
        if (stringProperty (id, kAudioObjectPropertyName) != deviceName) continue;
        AudioObjectPropertyAddress sub { kAudioAggregateDevicePropertyFullSubDeviceList, kAudioObjectPropertyScopeGlobal, 0 };
        if (! AudioObjectHasProperty (id, &sub)) continue;
        CFArrayRef list = nullptr;
        size = sizeof (list);
        if (AudioObjectGetPropertyData (id, &sub, 0, nullptr, &size, &list) != noErr || list == nullptr) continue;
        bool found = false;
        for (CFIndex i = 0; i < CFArrayGetCount (list); ++i)
            found |= juce::String::fromCFString ((CFStringRef) CFArrayGetValueAtIndex (list, i)).containsIgnoreCase ("BlackHole");
        CFRelease (list);
        if (found) return true;
    }
    return false;
}
}
