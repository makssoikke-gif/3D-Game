package com.pqg.game;

import android.app.Activity;
import android.os.Bundle;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.graphics.Color;
import android.widget.TextView;

public final class MainActivity extends Activity implements SurfaceHolder.Callback {
    static { System.loadLibrary("pqg_android"); }

    private TextView status;
    private boolean nativeReady;

    private native String nativeStart(Surface surface);
    private native void nativeStop();

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        SurfaceView view = new SurfaceView(this);
        view.getHolder().addCallback(this);
        status = new TextView(this);
        status.setText("PQG native engine starting…");
        status.setTextSize(18.0f);
        status.setTextColor(Color.WHITE);
        status.setBackgroundColor(0x99000000);
        status.setPadding(16, 12, 16, 12);
        setContentView(view);
        addContentView(status, new android.view.ViewGroup.LayoutParams(
                android.view.ViewGroup.LayoutParams.WRAP_CONTENT,
                android.view.ViewGroup.LayoutParams.WRAP_CONTENT));
    }

    @Override public void surfaceCreated(SurfaceHolder holder) {
        String result = nativeStart(holder.getSurface());
        nativeReady = result.startsWith("Vulkan Android surface ready");
        status.setText(result);
    }

    @Override public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        // Swapchain creation and resize handling are implemented in a later renderer milestone.
    }

    @Override public void surfaceDestroyed(SurfaceHolder holder) {
        if (nativeReady) nativeStop();
        nativeReady = false;
    }

    @Override protected void onDestroy() {
        if (nativeReady) nativeStop();
        super.onDestroy();
    }
}
