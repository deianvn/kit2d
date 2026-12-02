#include "kit2d/core/GameEvents.hpp"
#import "kit2d/platform/ios/Kit2DGameEvents.h"

#import <dispatch/dispatch.h>

NSNotificationName const Kit2DGameEventNotification = @"org.kit2d.game-event";
NSString *const Kit2DGameEventNameKey = @"name";
NSString *const Kit2DGameEventParamsKey = @"params";

namespace kit2d {
    namespace {

        NSString* toNSString(std::string_view text) {
            if (text.empty())
                return @"";
            return [[NSString alloc] initWithBytes:text.data()
                length:text.size() encoding:NSUTF8StringEncoding];
        }

    }

    bool sendGameEvent(std::string_view name, const GameEventParams& params) {
        if (name.empty())
            return false;

        @autoreleasepool {
            NSString* eventName = toNSString(name);
            if (!eventName)
                return false;

            auto* eventParams = [NSMutableDictionary<NSString*, NSString*> dictionaryWithCapacity:params.size()];
            for (const auto& [key, value] : params) {
                NSString* eventKey = toNSString(key);
                NSString* eventValue = toNSString(value);
                if (!eventKey || !eventValue)
                    return false;
                eventParams[eventKey] = eventValue;
            }

            NSDictionary* userInfo = @{
                Kit2DGameEventNameKey: eventName,
                Kit2DGameEventParamsKey: [eventParams copy]
            };
            dispatch_async(dispatch_get_main_queue(), ^{
                [NSNotificationCenter.defaultCenter postNotificationName:Kit2DGameEventNotification
                    object:nil userInfo:userInfo];
            });
        }
        return true;
    }

}
