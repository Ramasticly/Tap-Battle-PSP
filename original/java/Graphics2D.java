//
// Decompiled by Jadx - 1128ms
//
package com.namcobandaigames.dragonballtap.apk;

import java.lang.reflect.Array;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.FloatBuffer;
import java.nio.ShortBuffer;
import javax.microedition.khronos.opengles.GL10;

public final class Graphics2D {
    public static final int DRAW_FLIP_H = 1;
    public static final int DRAW_FLIP_V = 2;
    public static final int DRAW_MODE_ADD = 1;
    public static final int DRAW_MODE_NORMAL = 0;
    public static final int DRAW_MODE_NORMAL_ADD = 3;
    public static final int DRAW_MODE_SUB = 2;
    private static Graphics2D Instance = null;
    private final int BUFFER_PLAN_MAX = 1;
    private final int BUFFER_SIZE_MAX = 127;
    private final float PI = 0.017453292f;
    private final int PRIMITIVE_TYPE_FILLRECT = 1;
    private final int PRIMITIVE_TYPE_RECT = 0;
    private final int PRIMITIVE_TYPE_TEXURE = 3;
    private final int PRIMITIVE_TYPE_TRIANGLE = 2;
    private boolean _Init = false;
    private float[][] _color = null;
    private FloatBuffer[] _colorBuffer = null;
    private float[][] _coord = null;
    private FloatBuffer[] _coordBuffer = null;
    private ByteBuffer _indexBuffer = null;
    private int _pushMatrix = 0;
    private int[] _scal = new int[3];
    private int[] _translate = new int[3];
    private short[][] _vertex = null;
    private ShortBuffer[] _vertexBuffer = null;
    private float[] _vertexWork = null;
    private byte[] _vertexindex = null;
    private int[] _viewport = new int[4];
    private int iAlpha = 0;
    private int iBindID = -1;
    private int iBlue = 0;
    private int iColorCount = 0;
    private int iCoordCount = 0;
    private int iDrawMode = -1;
    public int iFlashCount = 0;
    private int iGlAlpha = 0;
    private int iGlBlue = 0;
    private int iGlGreen = 0;
    private int iGlRed = 0;
    private int iGreen = 0;
    private int iIndexCount = 0;
    private int iIndexPos = 0;
    private int iPrimitiveType = -1;
    private int iRed = 0;
    private int iVertexCount = 0;

    public static Graphics2D getInstance() {
        if (Instance == null) {
            Instance = new Graphics2D();
        }
        Instance.Init();
        return Instance;
    }

    private void Graphics2D() {
        dispose();
        Init();
    }

    public void dispose() {
        for (int i = 0; i < 1; i++) {
            this._vertexBuffer[i] = null;
            this._coordBuffer[i] = null;
            this._colorBuffer[i] = null;
        }
        this._vertex = null;
        this._vertexBuffer = null;
        this._coord = null;
        this._coordBuffer = null;
        this._color = null;
        this._colorBuffer = null;
        this._vertexWork = null;
        this._scal = null;
        this._translate = null;
        this._viewport = null;
        Instance = null;
        this._Init = false;
    }

    public void Init() {
        if (!this._Init) {
            this.iBindID = -1;
            this.iRed = 0;
            this.iGreen = 0;
            this.iBlue = 0;
            this.iAlpha = 0;
            this.iGlRed = 0;
            this.iGlGreen = 0;
            this.iGlBlue = 0;
            this.iGlAlpha = 0;
            this.iIndexCount = 0;
            this.iIndexPos = 0;
            this._vertexindex = new byte[190];
            this._indexBuffer = ByteBuffer.allocateDirect(190);
            this._vertex = (short[][]) Array.newInstance((Class<?>) Short.TYPE, 1, 127);
            this._vertexBuffer = new ShortBuffer[1];
            this._coord = (float[][]) Array.newInstance((Class<?>) Float.TYPE, 1, 127);
            this._coordBuffer = new FloatBuffer[1];
            this._color = (float[][]) Array.newInstance((Class<?>) Float.TYPE, 1, 254);
            this._colorBuffer = new FloatBuffer[1];
            this._vertexWork = new float[8];
            this.iVertexCount = 0;
            this.iCoordCount = 0;
            this.iColorCount = 0;
            this.iPrimitiveType = -1;
            this.iDrawMode = -1;
            this._scal = new int[3];
            this._translate = new int[3];
            this._pushMatrix = 0;
            this._viewport = new int[4];
            this.iVertexCount = 0;
            for (int i = 0; i < 1; i++) {
                if (this._vertexBuffer[i] == null) {
                    ByteBuffer allocateDirect = ByteBuffer.allocateDirect(this._vertex[i].length * 2);
                    allocateDirect.order(ByteOrder.nativeOrder());
                    this._vertexBuffer[i] = allocateDirect.asShortBuffer();
                    this._vertexBuffer[i].position(0);
                }
                if (this._coordBuffer[i] == null) {
                    ByteBuffer allocateDirect2 = ByteBuffer.allocateDirect(this._coord[i].length * 4);
                    allocateDirect2.order(ByteOrder.nativeOrder());
                    this._coordBuffer[i] = allocateDirect2.asFloatBuffer();
                    this._coordBuffer[i].position(0);
                }
                if (this._colorBuffer[i] == null) {
                    ByteBuffer allocateDirect3 = ByteBuffer.allocateDirect(this._color[i].length * 4);
                    allocateDirect3.order(ByteOrder.nativeOrder());
                    this._colorBuffer[i] = allocateDirect3.asFloatBuffer();
                    this._colorBuffer[i].position(0);
                }
            }
            this._scal[0] = 100;
            this._scal[1] = 100;
            this._scal[2] = 100;
            this._translate[0] = 0;
            this._translate[1] = 0;
            this._translate[2] = 0;
            this._viewport[0] = 0;
            this._viewport[1] = 0;
            this._viewport[2] = 0;
            this._viewport[3] = 0;
            this._Init = true;
        }
    }

    public void viewport(GL10 gl10, int i, int i2, int i3, int i4) {
        if (this._viewport[0] != i || this._viewport[1] != i2 || this._viewport[2] != i3 || this._viewport[3] != i4) {
            flash(gl10);
            this._viewport[0] = i;
            this._viewport[1] = i2;
            this._viewport[2] = i3;
            this._viewport[3] = i4;
            gl10.glViewport(i, i2, i3, i4);
            gl10.glMatrixMode(5889);
            gl10.glLoadIdentity();
        }
    }

    public void clear(GL10 gl10) {
        gl10.glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        gl10.glClear(16640);
        this.iBindID = -1;
        this.iPrimitiveType = -1;
        this.iIndexCount = 0;
        this.iIndexPos = 0;
        this.iVertexCount = 0;
        this.iCoordCount = 0;
        this.iColorCount = 0;
    }

    public void clearMatrix(GL10 gl10) {
        if (this._pushMatrix > 0) {
            flash(gl10);
        }
        for (int i = 0; i < this._pushMatrix; i++) {
            gl10.glPopMatrix();
        }
        this._pushMatrix = 0;
        this._scal[0] = 100;
        this._scal[1] = 100;
        this._scal[2] = 100;
        this._translate[0] = 0;
        this._translate[1] = 0;
        this._translate[2] = 0;
    }

    public void setMatrix(GL10 gl10, int i, int i2, int i3, int i4, int i5, int i6) {
        if (this._scal[0] != i || this._scal[1] != i2 || this._scal[2] != i3 || this._translate[0] != i4 || this._translate[1] != i5 || this._translate[2] != i6) {
            flash(gl10);
            this._translate[0] = i4;
            this._translate[1] = i5;
            this._translate[2] = i6;
            this._scal[0] = i;
            this._scal[1] = i2;
            this._scal[2] = i3;
            gl10.glPushMatrix();
            this._pushMatrix++;
            gl10.glTranslatef(i4, i5, i6);
            gl10.glScalef(i / 100.0f, i2 / 100.0f, i3 / 100.0f);
        }
    }

    public void scal(GL10 gl10, int i, int i2, int i3) {
        if (this._scal[0] != i || this._scal[1] != i2 || this._scal[2] != i3) {
            flash(gl10);
            this._scal[0] = i;
            this._scal[1] = i2;
            this._scal[2] = i3;
            gl10.glPushMatrix();
            this._pushMatrix++;
            gl10.glScalef(i / 100.0f, i2 / 100.0f, i3 / 100.0f);
        }
    }

    public void translate(GL10 gl10, int i, int i2, int i3) {
        if (this._translate[0] != i || this._translate[1] != i2 || this._translate[2] != i3) {
            flash(gl10);
            this._translate[0] = i;
            this._translate[1] = i2;
            this._translate[2] = i3;
            gl10.glPushMatrix();
            this._pushMatrix++;
            gl10.glTranslatef(i, i2, i3);
        }
    }

    public void bindTexture(GL10 gl10, int i) {
        if (this.iPrimitiveType != 3) {
            flash(gl10);
            gl10.glEnable(3553);
            gl10.glDisableClientState(32886);
            gl10.glEnableClientState(32888);
            gl10.glBindTexture(3553, i);
            this.iBindID = i;
            return;
        }
        if (this.iBindID != i) {
            flash(gl10);
            this.iBindID = i;
            gl10.glBindTexture(3553, i);
        }
    }

    public void flash(GL10 gl10) {
        if (this.iVertexCount <= 0) {
            this.iVertexCount = 0;
            return;
        }
        this.iFlashCount++;
        switch (this.iPrimitiveType) {
            case 1:
                this._vertexBuffer[0].put(this._vertex[0]);
                this._colorBuffer[0].put(this._color[0]);
                this._vertexBuffer[0].position(0);
                this._colorBuffer[0].position(0);
                gl10.glColorPointer(4, 5126, 0, this._colorBuffer[0]);
                gl10.glVertexPointer(2, 5122, 0, this._vertexBuffer[0]);
                this._indexBuffer.put(this._vertexindex);
                this._indexBuffer.position(0);
                gl10.glDrawElements(4, this.iIndexCount, 5121, this._indexBuffer);
                break;
            case DRAW_MODE_NORMAL_ADD:
                this._vertexBuffer[0].put(this._vertex[0]);
                this._coordBuffer[0].put(this._coord[0]);
                this._vertexBuffer[0].position(0);
                this._coordBuffer[0].position(0);
                gl10.glVertexPointer(2, 5122, 0, this._vertexBuffer[0]);
                gl10.glTexCoordPointer(2, 5126, 0, this._coordBuffer[0]);
                this._indexBuffer.put(this._vertexindex);
                this._indexBuffer.position(0);
                gl10.glDrawElements(4, this.iIndexCount, 5121, this._indexBuffer);
                break;
        }
        this.iIndexCount = 0;
        this.iIndexPos = 0;
        this.iVertexCount = 0;
        this.iCoordCount = 0;
        this.iColorCount = 0;
    }

    public void drawTexture(GL10 gl10, int i, int i2, int i3, int i4, int i5, float f, float f2, float f3, float f4) {
        if (this.iPrimitiveType != 3) {
            flash(gl10);
            gl10.glEnable(3553);
            gl10.glDisableClientState(32886);
            gl10.glEnableClientState(32888);
            gl10.glBindTexture(3553, i);
            this.iBindID = i;
        }
        if (this.iBindID != i) {
            flash(gl10);
            this.iBindID = i;
            gl10.glBindTexture(3553, i);
        } else if (this.iVertexCount > 115) {
            flash(gl10);
        }
        this.iPrimitiveType = 3;
        byte[] bArr = this._vertexindex;
        int i6 = this.iIndexCount;
        this.iIndexCount = i6 + 1;
        bArr[i6] = (byte) (this.iIndexPos + 0);
        byte[] bArr2 = this._vertexindex;
        int i7 = this.iIndexCount;
        this.iIndexCount = i7 + 1;
        bArr2[i7] = (byte) (this.iIndexPos + 1);
        byte[] bArr3 = this._vertexindex;
        int i8 = this.iIndexCount;
        this.iIndexCount = i8 + 1;
        bArr3[i8] = (byte) (this.iIndexPos + 2);
        byte[] bArr4 = this._vertexindex;
        int i9 = this.iIndexCount;
        this.iIndexCount = i9 + 1;
        bArr4[i9] = (byte) (this.iIndexPos + 0);
        byte[] bArr5 = this._vertexindex;
        int i10 = this.iIndexCount;
        this.iIndexCount = i10 + 1;
        bArr5[i10] = (byte) (this.iIndexPos + 3);
        byte[] bArr6 = this._vertexindex;
        int i11 = this.iIndexCount;
        this.iIndexCount = i11 + 1;
        bArr6[i11] = (byte) (this.iIndexPos + 2);
        this.iIndexPos += 4;
        short[] sArr = this._vertex[0];
        int i12 = this.iVertexCount;
        this.iVertexCount = i12 + 1;
        sArr[i12] = (short) i2;
        short[] sArr2 = this._vertex[0];
        int i13 = this.iVertexCount;
        this.iVertexCount = i13 + 1;
        sArr2[i13] = (short) (-i3);
        short[] sArr3 = this._vertex[0];
        int i14 = this.iVertexCount;
        this.iVertexCount = i14 + 1;
        sArr3[i14] = (short) i2;
        short[] sArr4 = this._vertex[0];
        int i15 = this.iVertexCount;
        this.iVertexCount = i15 + 1;
        sArr4[i15] = (short) (-(i3 + i5));
        short[] sArr5 = this._vertex[0];
        int i16 = this.iVertexCount;
        this.iVertexCount = i16 + 1;
        sArr5[i16] = (short) (i2 + i4);
        short[] sArr6 = this._vertex[0];
        int i17 = this.iVertexCount;
        this.iVertexCount = i17 + 1;
        sArr6[i17] = (short) (-(i3 + i5));
        short[] sArr7 = this._vertex[0];
        int i18 = this.iVertexCount;
        this.iVertexCount = i18 + 1;
        sArr7[i18] = (short) (i2 + i4);
        short[] sArr8 = this._vertex[0];
        int i19 = this.iVertexCount;
        this.iVertexCount = i19 + 1;
        sArr8[i19] = (short) (-i3);
        float[] fArr = this._coord[0];
        int i20 = this.iCoordCount;
        this.iCoordCount = i20 + 1;
        fArr[i20] = f;
        float[] fArr2 = this._coord[0];
        int i21 = this.iCoordCount;
        this.iCoordCount = i21 + 1;
        fArr2[i21] = f2;
        float[] fArr3 = this._coord[0];
        int i22 = this.iCoordCount;
        this.iCoordCount = i22 + 1;
        fArr3[i22] = f;
        float[] fArr4 = this._coord[0];
        int i23 = this.iCoordCount;
        this.iCoordCount = i23 + 1;
        fArr4[i23] = f2 + f4;
        float[] fArr5 = this._coord[0];
        int i24 = this.iCoordCount;
        this.iCoordCount = i24 + 1;
        fArr5[i24] = f + f3;
        float[] fArr6 = this._coord[0];
        int i25 = this.iCoordCount;
        this.iCoordCount = i25 + 1;
        fArr6[i25] = f2 + f4;
        float[] fArr7 = this._coord[0];
        int i26 = this.iCoordCount;
        this.iCoordCount = i26 + 1;
        fArr7[i26] = f + f3;
        float[] fArr8 = this._coord[0];
        int i27 = this.iCoordCount;
        this.iCoordCount = i27 + 1;
        fArr8[i27] = f2;
    }

    public void drawTexture(GL10 gl, int textureId, int drawX, int drawY, int srcX, int srcY, int srcWidth, int srcHeight, float u, float v, float uSize, float vSize, int drawFlags, int rotate, float scaleX, float scaleY) {
    
    int rotatedAngle;

    // Se largura ou altura são zero, nem tenta desenhar
    if (srcWidth != 0 && srcHeight != 0) {

        // --- Preparação de textura / estado OpenGL -------------------------
        if (this.iPrimitiveType != 3) {
            flash(gl);
            gl.glEnable(3553);
            gl.glDisableClientState(32886);
            gl.glEnableClientState(32888);
            gl.glBindTexture(3553, textureId);
            this.iBindID = textureId;
        }

        if (this.iBindID != textureId) {
            flash(gl);
            this.iBindID = textureId;
            gl.glBindTexture(3553, textureId);
        } else if (this.iVertexCount > 115) {
            flash(gl);
        }

        this.iPrimitiveType = 3;

        // --- Cálculo dos quatro vértices antes do push no buffer ----------
        if ((drawFlags & 1) != 0 && (drawFlags & 2) != 0) {                 // flip H + V
            this._vertexWork[0] = srcX + (srcWidth * scaleX);
            this._vertexWork[1] = srcY + (srcHeight * scaleY);
            this._vertexWork[2] = srcX + (srcWidth * scaleX);
            this._vertexWork[3] = srcY;
            this._vertexWork[4] = srcX;
            this._vertexWork[5] = srcY;
            this._vertexWork[6] = srcX;
            this._vertexWork[7] = srcY + (srcHeight * scaleY);

        } else if ((drawFlags & 1) != 0) {                                  // flip H
            this._vertexWork[0] = srcX + (srcWidth * scaleX);
            this._vertexWork[1] = srcY;
            this._vertexWork[2] = srcX + (srcWidth * scaleX);
            this._vertexWork[3] = srcY + (srcHeight * scaleY);
            this._vertexWork[4] = srcX;
            this._vertexWork[5] = srcY + (srcHeight * scaleY);
            this._vertexWork[6] = srcX;
            this._vertexWork[7] = srcY;

        } else if ((drawFlags & 2) != 0) {                                  // flip V
            this._vertexWork[0] = srcX;
            this._vertexWork[1] = srcY + (srcHeight * scaleY);
            this._vertexWork[2] = srcX;
            this._vertexWork[3] = srcY;
            this._vertexWork[4] = srcX + (srcWidth * scaleX);
            this._vertexWork[5] = srcY;
            this._vertexWork[6] = srcX + (srcWidth * scaleX);
            this._vertexWork[7] = srcY + (srcHeight * scaleY);

        } else {                                                            // sem flip
            this._vertexWork[0] = srcX;
            this._vertexWork[1] = srcY;
            this._vertexWork[2] = srcX;
            this._vertexWork[3] = srcY + (srcHeight * scaleY);
            this._vertexWork[4] = srcX + (srcWidth * scaleX);
            this._vertexWork[5] = srcY + (srcHeight * scaleY);
            this._vertexWork[6] = srcX + (srcWidth * scaleX);
            this._vertexWork[7] = srcY;
        }

        // --- Rotação --------------------------------------------------------
        if (rotate != 0) {

            if ((drawFlags & 1) != 0)
                rotatedAngle = 360 - (rotate % 360);
            else
                rotatedAngle = rotate % 360;

            float rad = rotatedAngle * 0.017453292f;
            float sin = (float) Math.sin(rad);
            float cos = (float) Math.cos(rad);

            for (int idx = 0; idx < 4; idx++) {
                float px = this._vertexWork[idx << 1];
                float py = this._vertexWork[(idx << 1) + 1];

                if ((drawFlags & 1) != 0) px -= srcWidth * scaleX;
                if ((drawFlags & 2) != 0) py -= srcHeight * scaleY;

                this._vertexWork[idx << 1]     = (px * cos) - (py * sin);
                this._vertexWork[(idx << 1) + 1] = (py * cos) + (px * sin);

                if ((drawFlags & 1) != 0) this._vertexWork[idx << 1]     += srcWidth * scaleX;
                if ((drawFlags & 2) != 0) this._vertexWork[(idx << 1) + 1] += srcHeight * scaleY;
            }
        }

        // --- Índices de triângulo (2 triângulos = 6 índices) --------------
        byte[] idxBuf = this._vertexindex;
        idxBuf[this.iIndexCount++] = (byte) (this.iIndexPos + 0);
        idxBuf[this.iIndexCount++] = (byte) (this.iIndexPos + 1);
        idxBuf[this.iIndexCount++] = (byte) (this.iIndexPos + 2);
        idxBuf[this.iIndexCount++] = (byte) (this.iIndexPos + 0);
        idxBuf[this.iIndexCount++] = (byte) (this.iIndexPos + 3);
        idxBuf[this.iIndexCount++] = (byte) (this.iIndexPos + 2);

        this.iIndexPos += 4;

        // --- Envio de vértices --------------------------------------------
        short[] vert = this._vertex[0];
        vert[this.iVertexCount++] = (short) (drawX + this._vertexWork[0]);
        vert[this.iVertexCount++] = (short) (-(drawY + this._vertexWork[1]));
        vert[this.iVertexCount++] = (short) (drawX + this._vertexWork[2]);
        vert[this.iVertexCount++] = (short) (-(drawY + this._vertexWork[3]));
        vert[this.iVertexCount++] = (short) (drawX + this._vertexWork[4]);
        vert[this.iVertexCount++] = (short) (-(drawY + this._vertexWork[5]));
        vert[this.iVertexCount++] = (short) (drawX + this._vertexWork[6]);
        vert[this.iVertexCount++] = (short) (-(drawY + this._vertexWork[7]));

        // --- UV coordinates ------------------------------------------------
        float[] uvBuf = this._coord[0];
        uvBuf[this.iCoordCount++] = u;
        uvBuf[this.iCoordCount++] = v;
        uvBuf[this.iCoordCount++] = u;
        uvBuf[this.iCoordCount++] = v + vSize;
        uvBuf[this.iCoordCount++] = u + uSize;
        uvBuf[this.iCoordCount++] = v + vSize;
        uvBuf[this.iCoordCount++] = u + uSize;
        uvBuf[this.iCoordCount++] = v;
    }
}

    public void drawTexture(GL10 gl10, int i, int[] iArr, float[] fArr) {
        if (this.iPrimitiveType != 3) {
            flash(gl10);
            gl10.glEnable(3553);
            gl10.glDisableClientState(32886);
            gl10.glEnableClientState(32888);
            gl10.glBindTexture(3553, i);
            this.iBindID = i;
        }
        if (this.iBindID != i) {
            flash(gl10);
            this.iBindID = i;
            gl10.glBindTexture(3553, i);
        } else if (this.iVertexCount > 115) {
            flash(gl10);
        }
        this.iPrimitiveType = 3;
        byte[] bArr = this._vertexindex;
        int i2 = this.iIndexCount;
        this.iIndexCount = i2 + 1;
        bArr[i2] = (byte) (this.iIndexPos + 0);
        byte[] bArr2 = this._vertexindex;
        int i3 = this.iIndexCount;
        this.iIndexCount = i3 + 1;
        bArr2[i3] = (byte) (this.iIndexPos + 1);
        byte[] bArr3 = this._vertexindex;
        int i4 = this.iIndexCount;
        this.iIndexCount = i4 + 1;
        bArr3[i4] = (byte) (this.iIndexPos + 2);
        byte[] bArr4 = this._vertexindex;
        int i5 = this.iIndexCount;
        this.iIndexCount = i5 + 1;
        bArr4[i5] = (byte) (this.iIndexPos + 0);
        byte[] bArr5 = this._vertexindex;
        int i6 = this.iIndexCount;
        this.iIndexCount = i6 + 1;
        bArr5[i6] = (byte) (this.iIndexPos + 3);
        byte[] bArr6 = this._vertexindex;
        int i7 = this.iIndexCount;
        this.iIndexCount = i7 + 1;
        bArr6[i7] = (byte) (this.iIndexPos + 2);
        this.iIndexPos += 4;
        short[] sArr = this._vertex[0];
        int i8 = this.iVertexCount;
        this.iVertexCount = i8 + 1;
        sArr[i8] = (short) iArr[0];
        short[] sArr2 = this._vertex[0];
        int i9 = this.iVertexCount;
        this.iVertexCount = i9 + 1;
        sArr2[i9] = (short) iArr[1];
        short[] sArr3 = this._vertex[0];
        int i10 = this.iVertexCount;
        this.iVertexCount = i10 + 1;
        sArr3[i10] = (short) iArr[2];
        short[] sArr4 = this._vertex[0];
        int i11 = this.iVertexCount;
        this.iVertexCount = i11 + 1;
        sArr4[i11] = (short) iArr[3];
        short[] sArr5 = this._vertex[0];
        int i12 = this.iVertexCount;
        this.iVertexCount = i12 + 1;
        sArr5[i12] = (short) iArr[4];
        short[] sArr6 = this._vertex[0];
        int i13 = this.iVertexCount;
        this.iVertexCount = i13 + 1;
        sArr6[i13] = (short) iArr[5];
        short[] sArr7 = this._vertex[0];
        int i14 = this.iVertexCount;
        this.iVertexCount = i14 + 1;
        sArr7[i14] = (short) iArr[8];
        short[] sArr8 = this._vertex[0];
        int i15 = this.iVertexCount;
        this.iVertexCount = i15 + 1;
        sArr8[i15] = (short) iArr[9];
        float[] fArr2 = this._coord[0];
        int i16 = this.iCoordCount;
        this.iCoordCount = i16 + 1;
        fArr2[i16] = fArr[0];
        float[] fArr3 = this._coord[0];
        int i17 = this.iCoordCount;
        this.iCoordCount = i17 + 1;
        fArr3[i17] = fArr[1];
        float[] fArr4 = this._coord[0];
        int i18 = this.iCoordCount;
        this.iCoordCount = i18 + 1;
        fArr4[i18] = fArr[2];
        float[] fArr5 = this._coord[0];
        int i19 = this.iCoordCount;
        this.iCoordCount = i19 + 1;
        fArr5[i19] = fArr[3];
        float[] fArr6 = this._coord[0];
        int i20 = this.iCoordCount;
        this.iCoordCount = i20 + 1;
        fArr6[i20] = fArr[4];
        float[] fArr7 = this._coord[0];
        int i21 = this.iCoordCount;
        this.iCoordCount = i21 + 1;
        fArr7[i21] = fArr[5];
        float[] fArr8 = this._coord[0];
        int i22 = this.iCoordCount;
        this.iCoordCount = i22 + 1;
        fArr8[i22] = fArr[8];
        float[] fArr9 = this._coord[0];
        int i23 = this.iCoordCount;
        this.iCoordCount = i23 + 1;
        fArr9[i23] = fArr[9];
    }

    public void drawFillRect(GL10 gl10, int i, int i2, int i3, int i4) {
        if (this.iPrimitiveType != 1) {
            flash(gl10);
            if (this.iPrimitiveType == 3) {
                gl10.glDisableClientState(32888);
                gl10.glDisable(3553);
                gl10.glEnableClientState(32886);
            }
            this.iBindID = -1;
        } else if (this.iVertexCount > 109) {
            flash(gl10);
        }
        this.iPrimitiveType = 1;
        byte[] bArr = this._vertexindex;
        int i5 = this.iIndexCount;
        this.iIndexCount = i5 + 1;
        bArr[i5] = (byte) (this.iIndexPos + 0);
        byte[] bArr2 = this._vertexindex;
        int i6 = this.iIndexCount;
        this.iIndexCount = i6 + 1;
        bArr2[i6] = (byte) (this.iIndexPos + 1);
        byte[] bArr3 = this._vertexindex;
        int i7 = this.iIndexCount;
        this.iIndexCount = i7 + 1;
        bArr3[i7] = (byte) (this.iIndexPos + 2);
        byte[] bArr4 = this._vertexindex;
        int i8 = this.iIndexCount;
        this.iIndexCount = i8 + 1;
        bArr4[i8] = (byte) (this.iIndexPos + 0);
        byte[] bArr5 = this._vertexindex;
        int i9 = this.iIndexCount;
        this.iIndexCount = i9 + 1;
        bArr5[i9] = (byte) (this.iIndexPos + 3);
        byte[] bArr6 = this._vertexindex;
        int i10 = this.iIndexCount;
        this.iIndexCount = i10 + 1;
        bArr6[i10] = (byte) (this.iIndexPos + 2);
        this.iIndexPos += 4;
        short[] sArr = this._vertex[0];
        int i11 = this.iVertexCount;
        this.iVertexCount = i11 + 1;
        sArr[i11] = (short) i;
        short[] sArr2 = this._vertex[0];
        int i12 = this.iVertexCount;
        this.iVertexCount = i12 + 1;
        sArr2[i12] = (short) (-i2);
        short[] sArr3 = this._vertex[0];
        int i13 = this.iVertexCount;
        this.iVertexCount = i13 + 1;
        sArr3[i13] = (short) i;
        short[] sArr4 = this._vertex[0];
        int i14 = this.iVertexCount;
        this.iVertexCount = i14 + 1;
        sArr4[i14] = (short) (-(i2 + i4));
        short[] sArr5 = this._vertex[0];
        int i15 = this.iVertexCount;
        this.iVertexCount = i15 + 1;
        sArr5[i15] = (short) (i + i3);
        short[] sArr6 = this._vertex[0];
        int i16 = this.iVertexCount;
        this.iVertexCount = i16 + 1;
        sArr6[i16] = (short) (-(i2 + i4));
        short[] sArr7 = this._vertex[0];
        int i17 = this.iVertexCount;
        this.iVertexCount = i17 + 1;
        sArr7[i17] = (short) (i + i3);
        short[] sArr8 = this._vertex[0];
        int i18 = this.iVertexCount;
        this.iVertexCount = i18 + 1;
        sArr8[i18] = (short) (-i2);
        float f = this.iRed / 255.0f;
        float f2 = this.iGreen / 255.0f;
        float f3 = this.iBlue / 255.0f;
        float f4 = this.iAlpha / 255.0f;
        for (int i19 = 0; i19 < 4; i19++) {
            float[] fArr = this._color[0];
            int i20 = this.iColorCount;
            this.iColorCount = i20 + 1;
            fArr[i20] = f;
            float[] fArr2 = this._color[0];
            int i21 = this.iColorCount;
            this.iColorCount = i21 + 1;
            fArr2[i21] = f2;
            float[] fArr3 = this._color[0];
            int i22 = this.iColorCount;
            this.iColorCount = i22 + 1;
            fArr3[i22] = f3;
            float[] fArr4 = this._color[0];
            int i23 = this.iColorCount;
            this.iColorCount = i23 + 1;
            fArr4[i23] = f4;
        }
    }

    public void drawRect(GL10 gl10, int i, int i2, int i3, int i4) {
        if (this.iPrimitiveType != 0) {
            flash(gl10);
            if (this.iPrimitiveType == 3) {
                gl10.glDisableClientState(32888);
                gl10.glDisable(3553);
                gl10.glEnableClientState(32886);
            }
            this.iBindID = -1;
        } else if (this.iVertexCount > 109) {
            flash(gl10);
        }
        this.iPrimitiveType = 0;
        byte[] bArr = this._vertexindex;
        int i5 = this.iIndexCount;
        this.iIndexCount = i5 + 1;
        bArr[i5] = (byte) (this.iIndexPos + 0);
        byte[] bArr2 = this._vertexindex;
        int i6 = this.iIndexCount;
        this.iIndexCount = i6 + 1;
        bArr2[i6] = (byte) (this.iIndexPos + 1);
        byte[] bArr3 = this._vertexindex;
        int i7 = this.iIndexCount;
        this.iIndexCount = i7 + 1;
        bArr3[i7] = (byte) (this.iIndexPos + 2);
        byte[] bArr4 = this._vertexindex;
        int i8 = this.iIndexCount;
        this.iIndexCount = i8 + 1;
        bArr4[i8] = (byte) (this.iIndexPos + 0);
        byte[] bArr5 = this._vertexindex;
        int i9 = this.iIndexCount;
        this.iIndexCount = i9 + 1;
        bArr5[i9] = (byte) (this.iIndexPos + 3);
        byte[] bArr6 = this._vertexindex;
        int i10 = this.iIndexCount;
        this.iIndexCount = i10 + 1;
        bArr6[i10] = (byte) (this.iIndexPos + 2);
        this.iIndexPos += 4;
        short[] sArr = this._vertex[0];
        int i11 = this.iVertexCount;
        this.iVertexCount = i11 + 1;
        sArr[i11] = (short) i;
        short[] sArr2 = this._vertex[0];
        int i12 = this.iVertexCount;
        this.iVertexCount = i12 + 1;
        sArr2[i12] = (short) (-i2);
        short[] sArr3 = this._vertex[0];
        int i13 = this.iVertexCount;
        this.iVertexCount = i13 + 1;
        sArr3[i13] = (short) i;
        short[] sArr4 = this._vertex[0];
        int i14 = this.iVertexCount;
        this.iVertexCount = i14 + 1;
        sArr4[i14] = (short) (-(i2 + i4));
        short[] sArr5 = this._vertex[0];
        int i15 = this.iVertexCount;
        this.iVertexCount = i15 + 1;
        sArr5[i15] = (short) (i + i3);
        short[] sArr6 = this._vertex[0];
        int i16 = this.iVertexCount;
        this.iVertexCount = i16 + 1;
        sArr6[i16] = (short) (-(i2 + i4));
        short[] sArr7 = this._vertex[0];
        int i17 = this.iVertexCount;
        this.iVertexCount = i17 + 1;
        sArr7[i17] = (short) (i + i3);
        short[] sArr8 = this._vertex[0];
        int i18 = this.iVertexCount;
        this.iVertexCount = i18 + 1;
        sArr8[i18] = (short) (-i2);
        float f = this.iRed / 255.0f;
        float f2 = this.iGreen / 255.0f;
        float f3 = this.iBlue / 255.0f;
        float f4 = this.iAlpha / 255.0f;
        for (int i19 = 0; i19 < 4; i19++) {
            float[] fArr = this._color[0];
            int i20 = this.iColorCount;
            this.iColorCount = i20 + 1;
            fArr[i20] = f;
            float[] fArr2 = this._color[0];
            int i21 = this.iColorCount;
            this.iColorCount = i21 + 1;
            fArr2[i21] = f2;
            float[] fArr3 = this._color[0];
            int i22 = this.iColorCount;
            this.iColorCount = i22 + 1;
            fArr3[i22] = f3;
            float[] fArr4 = this._color[0];
            int i23 = this.iColorCount;
            this.iColorCount = i23 + 1;
            fArr4[i23] = f4;
        }
    }

    public void drawMode(GL10 gl10, int i) {
        if (this.iDrawMode != i) {
            flash(gl10);
            if (this.iDrawMode == 2) {
                this.iDrawMode = i;
            } else {
                this.iDrawMode = i;
            }
            switch (i) {
                case DRAW_MODE_NORMAL:
                    gl10.glBlendFunc(770, 771);
                    return;
                case 1:
                    gl10.glBlendFunc(770, 1);
                    return;
                case 2:
                default:
                    return;
                case DRAW_MODE_NORMAL_ADD:
                    gl10.glBlendFunc(1, 771);
                    return;
            }
        }
    }

    public void setColorGl(GL10 gl10, int i, int i2, int i3, int i4) {
        if (this.iGlRed != i || this.iGlGreen != i2 || this.iGlBlue != i3 || this.iGlAlpha != i4) {
            flash(gl10);
            gl10.glColor4f(i / 255.0f, i2 / 255.0f, i3 / 255.0f, i4 / 255.0f);
            this.iGlRed = i;
            this.iGlGreen = i2;
            this.iGlBlue = i3;
            this.iGlAlpha = i4;
        }
    }

    public void setColor(GL10 gl10, int i, int i2, int i3, int i4) {
        this.iRed = i;
        this.iGreen = i2;
        this.iBlue = i3;
        this.iAlpha = i4;
    }
}
