# The native bridge looks up these methods by name on the activity.
-keepclassmembers class org.kit2d.Kit2DActivity {
    boolean dispatchGameEvent(byte[][]);
    boolean dispatchHapticFeedback(int);
    boolean hasPhysicalKeyboard();
    long consumeRemoteDirections();
}
