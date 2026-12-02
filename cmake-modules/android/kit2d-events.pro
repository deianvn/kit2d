# The native event bridge looks up this method by name on the activity.
-keepclassmembers class org.kit2d.Kit2DActivity {
    boolean dispatchGameEvent(byte[][]);
}
