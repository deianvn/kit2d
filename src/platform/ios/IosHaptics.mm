#include "kit2d/core/Haptics.hpp"

#import <UIKit/UIKit.h>
#import <dispatch/dispatch.h>

namespace kit2d {

    bool playHapticFeedback(HapticEffect effect) noexcept {
        if (effect != HapticEffect::Tap && effect != HapticEffect::Impact && effect != HapticEffect::Success)
            return false;

        if (@available(iOS 10.0, *)) {
            dispatch_async(dispatch_get_main_queue(), ^{
                if (UIApplication.sharedApplication.applicationState != UIApplicationStateActive)
                    return;

                switch (effect) {
                    case HapticEffect::Tap: {
                        static UIImpactFeedbackGenerator* feedback =
                            [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleLight];
                        [feedback impactOccurred];
                        break;
                    }
                    case HapticEffect::Impact: {
                        static UIImpactFeedbackGenerator* feedback =
                            [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleMedium];
                        [feedback impactOccurred];
                        break;
                    }
                    case HapticEffect::Success: {
                        static UINotificationFeedbackGenerator* feedback = [[UINotificationFeedbackGenerator alloc] init];
                        [feedback notificationOccurred:UINotificationFeedbackTypeSuccess];
                        break;
                    }
                }
            });
            return true;
        }

        return false;
    }

}
