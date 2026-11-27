package com.namcobandaigames.dragonballtap.apk;

import android.app.Activity;
import android.app.KeyguardManager;
import android.opengl.GLSurfaceView.Renderer;
import android.os.Build;
import android.os.Build.VERSION;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public class AndroidGLRender implements Renderer {

    // === Controle simples de frame (~60 FPS) ===
    private static final long FRAME_TIME_MS = 16;
    private long lastFrameTime = 0;
    private KeyguardManager _KeyguardManager;
    private boolean bInit = false;
    private GlobalWork gw = null;
    private long startTime = 0;
    private TCBManajer tm = new TCBManajer();

    public void setGlobalWork(GlobalWork gw) {
        this.gw = gw;
        if (!this.tm.Init(this.gw)) {
            gw.bThreadActive = false;
        }
        this._KeyguardManager = (KeyguardManager) gw.context.getSystemService("keyguard");
    }

    public void suspendBGM() {
        if (this.tm != null) {
            this.tm.suspendBGM();
        }
    }

    public void resumeBGM() {
        if (this.tm != null) {
            this.tm.resumeBGM(this.gw);
        }
    }

    public void onDrawFrame(GL10 gl) {

    long frameStart = android.os.SystemClock.uptimeMillis();

    if (this.bInit && this.gw != null && this.tm != null) {
        try {
            if (!this._KeyguardManager.inKeyguardRestrictedInputMode()) {

                this.gw.setTCBM(this.tm);
                this.gw.gl = gl;

                if (!this.gw.bThreadActive) {

                    if (this.tm != null && this.gw != null) {
                        this.tm.Dispose(this.gw);
                        this.gw.gl = null;
                    }
                    ((Activity) this.gw.context).finish();

                } else if (this.gw.bAppPause || this.gw.iPauseWait > 0) {

                    if (this.gw.iPauseWait == 3) {
                        this.gw.bAppPause = false;
                        this.gw.gl = null;

                        // reset do controle de frame após pause
                        lastFrameTime = 0;
                    }
                    this.gw.iPauseWait--;

                } else {

                    this.startTime = 0;

                    if (!this.gw.bRenderStop && !Logue.deuerro) {
                        this.tm.Run(this.gw);
                    }
                    this.gw.gl = null;
                }
            }
        } catch (Exception e) {
        }
    }

    // === Completa o frame até ~16ms (≈60 FPS) ===
    long frameTime = android.os.SystemClock.uptimeMillis() - frameStart;
    long sleepTime = FRAME_TIME_MS - frameTime;

    if (sleepTime > 0) {
        try {
            Thread.sleep(sleepTime);
        } catch (InterruptedException e) {
        }
    }

    lastFrameTime = android.os.SystemClock.uptimeMillis();
}

    public void onSurfaceChanged(GL10 gl, int width, int height) {
        InitScreen(gl, width, height);
    }

    public void onSurfaceCreated(GL10 gl, EGLConfig arg1) {
        if (this.gw.iScreenBaseWidth > 0) {
            InitScreen(gl, this.gw.iScreenBaseWidth, this.gw.iScreenBaseHeight);
        }
    }

    public void InitScreen(GL10 gl, int width, int height) {

    this.gw.iScreenBaseWidth = width;
    this.gw.iScreenBaseHeight = height;

    // Escala vertical fixa em 320
    this.gw.fScreenScale = 320.0f / ((float) height);

    // Largura lógica do jogo (depende da tela)
    this.gw.iScreenScalWidth = (int)(width * this.gw.fScreenScale);

    // Altura lógica fixa
    this.gw.iScreenScalHeight = 320;

    this.gw.iScreenScalWidthMax = 568;
    this.gw.iFrameScalWidth = 0;
    this.gw.iFrameScalHeight = 0;
    this.gw.build_model = Build.MODEL;

    try {
        String[] version = VERSION.RELEASE.split("\\.");
        int major = Integer.parseInt(version[0]);
        int sub   = Integer.parseInt(version[1]);
        for (int i = 0; i < version.length; i++) {
            this.gw.build_version[i] = Integer.parseInt(version[i]);
        }
    } catch (Exception e) {}

    this.gw.fScreenGameScale = ((float)this.gw.iScreenScalWidth) / 480.0f;

    gl.glViewport(0, 0, width, height);
    gl.glMatrixMode(5889);
    gl.glLoadIdentity();
    gl.glDisable(256);

    gl.glOrthof(
            -(this.gw.iScreenScalWidth / 2.0f),
             (this.gw.iScreenScalWidth / 2.0f),
            -(this.gw.iScreenScalHeight / 2.0f),
             (this.gw.iScreenScalHeight / 2.0f),
            -100.0f, 100.0f
    );

    this.gw.iScreenOffsetX = (this.gw.iScreenScalWidth - 480) / 2;
    this.gw.iScreenDrawOffsetX = -((this.gw.iScreenScalWidth / 2) - this.gw.iScreenOffsetX);
    this.gw.iScreenDrawOffsetY = -(this.gw.iScreenScalHeight / 2);

    gl.glMatrixMode(5888);
    gl.glEnableClientState(32884);
    gl.glDisableClientState(32888);
    gl.glDisable(3553);
    gl.glEnable(3042);
    gl.glBlendFunc(770, 771);
    gl.glShadeModel(7424);
    gl.glEnableClientState(32886);
    gl.glHint(3156, 4353);
    gl.glHint(3154, 4353);
    gl.glHint(3152, 4353);
    gl.glHint(3153, 4353);
    gl.glHint(3155, 4353);
    gl.glDisable(2912);
    gl.glDisable(2896);
    gl.glDisable(7425);
    gl.glDisable(2832);
    gl.glDisable(2848);

    this.bInit = true;
}
}