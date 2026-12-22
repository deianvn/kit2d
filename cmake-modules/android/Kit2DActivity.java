package org.kit2d;

import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.View;
import android.view.HapticFeedbackConstants;
import java.nio.charset.StandardCharsets;
import java.util.Collections;
import java.util.HashMap;
import java.util.Map;
import org.libsdl.app.SDLActivity;

public class Kit2DActivity extends SDLActivity {
    @FunctionalInterface
    public interface GameEventListener {
        void onGameEvent(String name, Map<String, String> params);
    }

    // Values match kit2d::HapticEffect.
    private static final int HAPTIC_TAP = 0;
    private static final int HAPTIC_IMPACT = 1;
    private static final int HAPTIC_SUCCESS = 2;

    private final Handler uiHandler = new Handler(Looper.getMainLooper());
    private GameEventListener gameEventListener;
    private final RemoteDirectionInput directions = new RemoteDirectionInput();

    protected final View contentView() {
        return mLayout;
    }

    protected boolean handleBackAsEscape() { return false; }
    protected boolean coalesceRemoteDirections() { return false; }

    protected final boolean hasPhysicalKeyboard() {
        for (int id : InputDevice.getDeviceIds()) {
            InputDevice device = InputDevice.getDevice(id);
            if (device != null && !device.isVirtual() &&
                    device.getKeyboardType() == InputDevice.KEYBOARD_TYPE_ALPHABETIC) return true;
        }
        return false;
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        final int key = event.getKeyCode();
        if (coalesceRemoteDirections() &&
                (key == KeyEvent.KEYCODE_DPAD_LEFT || key == KeyEvent.KEYCODE_DPAD_RIGHT) &&
                (event.getAction() == KeyEvent.ACTION_DOWN || event.getAction() == KeyEvent.ACTION_UP)) {
            directions.accept(key == KeyEvent.KEYCODE_DPAD_LEFT ? -1 : 1,
                    event.getAction() == KeyEvent.ACTION_DOWN && !event.isCanceled(),
                    event.getRepeatCount() > 0, event.getEventTime(), SystemClock.uptimeMillis(),
                    (event.getSource() & InputDevice.SOURCE_HDMI) == InputDevice.SOURCE_HDMI);
            return true;
        }
        if (key == KeyEvent.KEYCODE_BACK && handleBackAsEscape()) {
            if (event.getAction() == KeyEvent.ACTION_UP && !event.isCanceled()) onBackPressed();
            return true;
        }
        return super.dispatchKeyEvent(event);
    }

    protected final long consumeRemoteDirections() {
        return directions.consume(SystemClock.uptimeMillis());
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        if (!hasFocus) directions.cancel();
        super.onWindowFocusChanged(hasFocus);
    }

    @Override
    protected void onPause() {
        directions.cancel();
        super.onPause();
    }

    @Override
    @SuppressWarnings("deprecation")
    public void onBackPressed() {
        if (!handleBackAsEscape()) {
            super.onBackPressed();
            return;
        }
        onNativeKeyDown(KeyEvent.KEYCODE_ESCAPE);
        onNativeKeyUp(KeyEvent.KEYCODE_ESCAPE);
    }

    // Call on the UI thread. Passing null removes the listener.
    public final void setGameEventListener(GameEventListener listener) {
        gameEventListener = listener;
    }

    // Called by JNI with the UTF-8 name followed by alternating keys and values.
    protected final boolean dispatchGameEvent(byte[][] payload) {
        return uiHandler.post(() -> {
            GameEventListener listener = gameEventListener;
            if (listener == null || isFinishing() || isDestroyed()) {
                return;
            }

            String name = new String(payload[0], StandardCharsets.UTF_8);
            Map<String, String> params = new HashMap<>();
            for (int i = 1; i < payload.length; i += 2) {
                String key = new String(payload[i], StandardCharsets.UTF_8);
                String value = new String(payload[i + 1], StandardCharsets.UTF_8);
                params.put(key, value);
            }
            listener.onGameEvent(name, Collections.unmodifiableMap(params));
        });
    }

    // Called by JNI from the game thread.
    protected final boolean dispatchHapticFeedback(int effect) {
        final int feedback;
        switch (effect) {
            case HAPTIC_TAP:
                feedback = HapticFeedbackConstants.VIRTUAL_KEY;
                break;
            case HAPTIC_IMPACT:
                feedback = Build.VERSION.SDK_INT >= Build.VERSION_CODES.M
                        ? HapticFeedbackConstants.CONTEXT_CLICK : HapticFeedbackConstants.VIRTUAL_KEY;
                break;
            case HAPTIC_SUCCESS:
                feedback = Build.VERSION.SDK_INT >= Build.VERSION_CODES.R
                        ? HapticFeedbackConstants.CONFIRM : HapticFeedbackConstants.LONG_PRESS;
                break;
            default:
                return false;
        }
        return uiHandler.post(() -> {
            if (!isFinishing() && !isDestroyed() && hasWindowFocus()) {
                getWindow().getDecorView().performHapticFeedback(feedback);
            }
        });
    }
}
