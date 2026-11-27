//
// Decompiled by Jadx - 835ms
//
package com.namcobandaigames.dragonballtap.apk;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.opengl.GLUtils;
import android.util.Log;
import javax.microedition.khronos.opengles.GL10;
import ext.a;

public class AndroidGLTexture {
    private static final String TAG = "AndroidGLTexture";
    int[] tex;
    int width = 0;
    int height = 0;

    public AndroidGLTexture() {
        this.tex = null;
        this.tex = new int[1];
        this.tex[0] = 0;
    }

    public int GetImage() {
        return this.tex[0];
    }

    public int GetWidth() {
        return this.width;
    }

    public int GetHeight() {
        return this.height;
    }

    public void Dispose(GL10 gl10) {
        try {
            if (this.tex[0] != 0) {
                gl10.glDeleteTextures(1, this.tex, 0);
            }
        } catch (Exception e) {
            Log.e(TAG, "53:" + e);
        }
        this.tex[0] = 0;
        this.width = 0;
        this.height = 0;
    }
    
    public boolean loadTexture(int i, int i2, int i3, int i4, boolean z) {
        this.tex[0] = a.l(DragonballtapActivity.privData.a, i, i2, -15, i3, i4, z);
        if (this.tex[0] != 0) {
            this.width = i3;
            this.height = i4;
            return true;
        }
        this.width = 0;
        this.height = 0;
        return false;
    }
    
    protected boolean loadTexture(GL10 gl10, byte[] bArr, int i, int i2, boolean z) {
        boolean z2 = false;
        Bitmap bitmap = null;
        this.tex[0] = 0;
        try {
            bitmap = BitmapFactory.decodeByteArray(bArr, i, i2);
            z2 = loadTexture(gl10, bitmap, z);
        } catch (Exception e) {
            this.tex[0] = 0;
        }
        if (bitmap != null) {
            bitmap.recycle();
        }
        return z2;
    }

    protected boolean loadTexture(GL10 gl10, byte[] bArr) {
        boolean z;
        Bitmap bitmap = null;
        this.tex[0] = 0;
        try {
            bitmap = BitmapFactory.decodeByteArray(bArr, 0, bArr.length);
            z = loadTexture(gl10, bitmap, true);
        } catch (Exception e) {
            Log.e(TAG, "93:" + e);
            this.tex[0] = 0;
            z = false;
        }
        if (bitmap != null) {
            bitmap.recycle();
        }
        return z;
    }

    protected boolean loadTexture(GL10 gl10, Bitmap bitmap, boolean z) {
        if (bitmap == null) {
            return false;
        }
        this.width = bitmap.getWidth();
        this.height = bitmap.getHeight();
        gl10.glGenTextures(1, this.tex, 0);
        gl10.glBindTexture(3553, this.tex[0]);
        if (z) {
            gl10.glTexParameterf(3553, 10241, 9729.0f);
            gl10.glTexParameterf(3553, 10240, 9729.0f);
        } else {
            gl10.glTexParameterf(3553, 10241, 9728.0f);
            gl10.glTexParameterf(3553, 10240, 9728.0f);
        }
        gl10.glTexEnvf(8960, 8704, 8448.0f);
        gl10.glTexParameterf(3553, 10242, 33071.0f);
        gl10.glTexParameterf(3553, 10243, 33071.0f);
        GLUtils.texImage2D(3553, 0, bitmap, 0);
        return true;
    }
}
