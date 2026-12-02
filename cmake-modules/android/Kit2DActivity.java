package org.kit2d;

import android.os.Handler;
import android.os.Looper;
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

    private final Handler gameEventHandler = new Handler(Looper.getMainLooper());
    private GameEventListener gameEventListener;

    // Call on the UI thread. Passing null removes the listener.
    public final void setGameEventListener(GameEventListener listener) {
        gameEventListener = listener;
    }

    // Called by JNI with the UTF-8 name followed by alternating keys and values.
    protected final boolean dispatchGameEvent(byte[][] payload) {
        return gameEventHandler.post(() -> {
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
}
