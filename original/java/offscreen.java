//
// Decompiled by Jadx - 773ms
//
package com.namcobandaigames.dragonballtap.apk;

import android.graphics.Bitmap;
import android.opengl.GLUtils;
import android.util.Log;
import java.nio.IntBuffer;
import javax.microedition.khronos.opengles.GL10;
import javax.microedition.khronos.opengles.GL11ExtensionPack;

public class offscreen {
    private static final String TAG = "offscreen";
    private int height;
    private int width;
    private final float[] __coord = new float[12];
    private final int[] __vertex = new int[12];
    private Bitmap _base = null;
    private final IntBuffer _frameBuffer = null;
    private boolean bFOB = true;
    private final int[] colorbuffers = new int[1];
    private final int[] depthbuffers = new int[1];
    private final int[] framebuffers = new int[1];
    private final int[] framebuffersOld = new int[1];
    private final int[] tex = new int[1];
    private final int texHeight = 512;
    private int texWidth = 1024;

    public offscreen() {
        this.framebuffers[0] = 0;
        this.colorbuffers[0] = 0;
        this.depthbuffers[0] = 0;
        this.tex[0] = 0;
        this.width = 0;
        this.height = 0;
    }

    private boolean checkIfContextSupportsExtension(GL10 gl10, String str) {
        return new StringBuilder(" ").append(gl10.glGetString(7939)).append(" ").toString().indexOf(new StringBuilder(" ").append(str).append(" ").toString()) >= 0;
    }

    public boolean Init(GL10 gl10, int i, int i2) {
        boolean z;
        if (i <= 512) {
            this.texWidth = 512;
        }
        Dispose(gl10);
        if (!checkIfContextSupportsExtension(gl10, "GL_OES_framebuffer_object")) {
            this.bFOB = false;
            return false;
        }
        if (!CreateBitmap(gl10, this.texWidth, 512)) {
            return false;
        }
        GL11ExtensionPack gL11ExtensionPack = (GL11ExtensionPack) gl10;
        try {
            this.width = i;
            this.height = i2;
            gL11ExtensionPack.glGenFramebuffersOES(1, this.framebuffers, 0);
            gL11ExtensionPack.glGenRenderbuffersOES(1, this.colorbuffers, 0);
            gL11ExtensionPack.glBindFramebufferOES(36160, this.framebuffers[0]);
            gL11ExtensionPack.glFramebufferTexture2DOES(36160, 36064, 3553, this.tex[0], 0);
            if (gL11ExtensionPack.glCheckFramebufferStatusOES(36160) != 36053) {
                Dispose(gl10);
                this.bFOB = false;
                z = false;
            } else {
                z = true;
            }
        } catch (Exception e) {
            Log.e(TAG, "109:" + e);
            this.bFOB = false;
            z = false;
        }
        gL11ExtensionPack.glBindFramebufferOES(36160, 0);
        return z;
    }

    public void bind(GL10 gl10) {
        if (this.bFOB) {
            ((GL11ExtensionPack) gl10).glBindFramebufferOES(36160, this.framebuffers[0]);
        }
    }

    public void bindClear(GL10 gl10) {
        if (this.bFOB) {
            ((GL11ExtensionPack) gl10).glBindFramebufferOES(36160, 0);
        }
    }

    public void draw(GL10 gl10, int i, int i2, int i3, int i4) {
        float f = this.width / this.texWidth;
        float f2 = this.height / 512.0f;
        this.__coord[0] = 0.0f;
        this.__coord[1] = 0.0f;
        this.__coord[2] = 0.0f;
        this.__coord[3] = 0.0f + f2;
        this.__coord[4] = 0.0f + f;
        this.__coord[5] = f2 + 0.0f;
        this.__coord[8] = f + 0.0f;
        this.__coord[9] = 0.0f;
        this.__vertex[0] = i;
        this.__vertex[1] = i2;
        this.__vertex[2] = i;
        this.__vertex[3] = i2 + i4;
        this.__vertex[4] = i + i3;
        this.__vertex[5] = i2 + i4;
        this.__vertex[8] = i + i3;
        this.__vertex[9] = i2;
        Graphics2D.getInstance().drawMode(gl10, 3);
        Graphics2D.getInstance().drawTexture(gl10, this.tex[0], this.__vertex, this.__coord);
        Graphics2D.getInstance().clearMatrix(gl10);
        Graphics2D.getInstance().drawMode(gl10, 0);
    }

    private boolean CreateBitmap(GL10 gl10, int i, int i2) {
        try {
            if (this._base != null) {
                this._base.recycle();
            }
            this._base = Bitmap.createBitmap(i, i2, Bitmap.Config.ARGB_8888);
            gl10.glEnable(3553);
            gl10.glGenTextures(1, this.tex, 0);
            Graphics2D.getInstance().bindTexture(gl10, this.tex[0]);
            GLUtils.texImage2D(3553, 0, this._base, 0);
            gl10.glTexParameterf(3553, 10241, 9729.0f);
            gl10.glTexParameterf(3553, 10240, 9729.0f);
            gl10.glTexEnvf(8960, 8704, 8448.0f);
            gl10.glTexParameterf(3553, 10242, 33071.0f);
            gl10.glTexParameterf(3553, 10243, 33071.0f);
            return true;
        } catch (Exception e) {
            Log.e(TAG, "233:" + e);
            return false;
        }
    }

    public void Dispose(GL10 gl10) {
        if (this.bFOB) {
            GL11ExtensionPack gL11ExtensionPack = (GL11ExtensionPack) gl10;
            try {
                if (this.framebuffers[0] != 0) {
                    gL11ExtensionPack.glDeleteFramebuffersOES(1, this.framebuffers, 0);
                    this.framebuffers[0] = 0;
                }
            } catch (Exception e) {
            }
            try {
                if (this.colorbuffers[0] != 0) {
                    gL11ExtensionPack.glDeleteRenderbuffersOES(1, this.colorbuffers, 0);
                    this.colorbuffers[0] = 0;
                }
            } catch (Exception e2) {
            }
            try {
                if (this.depthbuffers[0] != 0) {
                    gL11ExtensionPack.glDeleteRenderbuffersOES(1, this.depthbuffers, 0);
                    this.depthbuffers[0] = 0;
                }
            } catch (Exception e3) {
            }
        }
        try {
            if (this.tex[0] != 0) {
                gl10.glDeleteTextures(1, this.tex, 0);
            }
        } catch (Exception e4) {
        }
        this.tex[0] = 0;
        if (this._base != null) {
            this._base.recycle();
            this._base = null;
        }
    }
}
