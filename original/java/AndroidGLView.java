//
// Decompiled by Jadx - 1040ms
//
package com.namcobandaigames.dragonballtap.apk;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.opengl.GLSurfaceView;
import android.view.MotionEvent;

public class AndroidGLView extends GLSurfaceView {
    static final int REQUEST_BLUETOOTH_SETUP = 1;
    static final int REQUEST_SMAP_SETUP = 2;
    Context _context;
    private AndroidGLRender glRenderer;
    private GlobalWork gw;
    AndroidGLView self;

    public void setGlobalWork(GlobalWork globalWork) {
        this.gw = globalWork;
        this.gw.context = this._context;
        this.gw.sFilesPath = this._context.getFilesDir().getPath();
        this.gw.glview = this;
        if (this.glRenderer != null) {
            this.glRenderer.setGlobalWork(globalWork);
            setRenderer(this.glRenderer);
        }
    }

    public AndroidGLView(Context context) {
        super(context);
        this.self = null;
        this._context = null;
        this.glRenderer = null;
        this.gw = null;
        this.glRenderer = new AndroidGLRender();
        this._context = context;
        this.self = this;
    }

    /* JADX WARN: Can't fix incorrect switch cases order, some code will duplicate */
    @Override
    public boolean onTouchEvent(MotionEvent motionEvent) {
        try {
            int action = motionEvent.getAction();
            int pointerCount = motionEvent.getPointerCount();
            int actionIndex = motionEvent.getActionIndex();
            switch (action & 255) {
                case 0:
                    this.gw.keyData.Set(((int) (motionEvent.getX(actionIndex) * this.gw.fScreenScale)) - this.gw.iScreenOffsetX, ((int) (motionEvent.getY(actionIndex) * this.gw.fScreenScale)) - this.gw.iScreenOffsetY, REQUEST_BLUETOOTH_SETUP, motionEvent.getPointerId(0));
                    break;
                case REQUEST_BLUETOOTH_SETUP:
                    this.gw.keyData.Clear(motionEvent.getPointerId(0));
                    break;
                case REQUEST_SMAP_SETUP:
                    for (int i = 0; i < pointerCount; i += REQUEST_BLUETOOTH_SETUP) {
                        this.gw.keyData.Set(((int) (motionEvent.getX(i) * this.gw.fScreenScale)) - this.gw.iScreenOffsetX, ((int) (motionEvent.getY(i) * this.gw.fScreenScale)) - this.gw.iScreenOffsetY, 0, motionEvent.getPointerId(i));
                    }
                    break;
                case 5:
                    if (actionIndex >= 0) {
                        this.gw.keyData.Set(((int) (motionEvent.getX(actionIndex) * this.gw.fScreenScale)) - this.gw.iScreenOffsetX, ((int) (motionEvent.getY(actionIndex) * this.gw.fScreenScale)) - this.gw.iScreenOffsetY, REQUEST_BLUETOOTH_SETUP, motionEvent.getPointerId(actionIndex));
                        break;
                    }
                    break;
                case 6:
                    if (actionIndex >= 0) {
                        this.gw.keyData.Clear(motionEvent.getPointerId(actionIndex));
                        break;
                    }
                    break;
            }
        } catch (Exception e) {
        }
        return true;
    }

    @Override
    public void onResume() {
        if (this.gw != null) {
            this.gw.bResume = true;
        }
        super.onResume();
        SoundEffect.getInstance().stopBgm();
    }

    @Override
    public void onPause() {
        if (this.gw != null) {
            this.gw.bResume = false;
            this.gw.iPauseWait = 3;
            this.gw.bAppPause = true;
        }
        SoundEffect.getInstance().stopBgm();
    }

    public void onStop() {
        if (this.gw != null) {
            this.gw.bResume = false;
            this.gw.iPauseWait = 3;
            this.gw.bAppPause = true;
        }
        SoundEffect.getInstance().stopBgm();
    }

    public void LowMemory() {
    }

    public void Dispose() {
    }

    public void startBrowser(String str) {
        this.gw.bRenderStop = true;
        ((Activity) getContext()).startActivityForResult(new Intent("android.intent.action.VIEW", Uri.parse(str)), 0);
    }

    public void SmapStart() {
        this.gw.iSmapEnd = REQUEST_BLUETOOTH_SETUP;
    }

    public void SmapEnd() {
        this.gw.iSmapEnd = REQUEST_BLUETOOTH_SETUP;
        this.gw.bRenderStop = false;
    }

    public void BluetoothStart() {
        this.gw.iBluetoothOK = 0;
        Activity activity = (Activity) this._context;
        this.gw.bRenderStop = true;
        this.gw.bluetoothIntent = new Intent(this._context, (Class<?>) BtsearchActivity.class);
        activity.startActivityForResult(this.gw.bluetoothIntent, REQUEST_BLUETOOTH_SETUP);
    }

    public void BluetoothEnd() {
        BluetoothManajer.getInstance().dispose();
        BluetoothManajer.clearInstance();
    }

    protected void onActivityResult(int i, int i2, Intent intent) {
    }
}
