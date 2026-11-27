//
// Decompiled by FernFlower - 2301ms
//
package com.namcobandaigames.dragonballtap.apk;

import ext.a;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.io.*;

public class PrivGameData extends GameData {
    public static final ByteBuffer temporalFile;
    public static final int temporalFile_size = 7000000;

    static {
        ByteBuffer var0 = ByteBuffer.allocateDirect(7000000);
        temporalFile = var0;
        var0.order(ByteOrder.nativeOrder());
    }
    
    public boolean Init(GlobalWork var1, String var2, int var3, int var4) {
        this.NAME = var2;
        boolean var6 = false;
        this.Dispose(var1);
        boolean var5 = var6;
        if (var2 != null) {
            var5 = var6;
            if (var2.length() > 0) {
                label29: {
                    boolean var10001;
                    a var7;
                    try {
                        temporalFile.position(0);
                        var7 = DragonballtapActivity.privData;
                        StringBuilder var8 = new StringBuilder();
                        var2 = var8.append(var2).append(".pac").toString();
                    } catch (Exception var10) {
                        var10001 = false;
                        break label29;
                    }

                    var5 = var6;

                    try {
                        if (a.o(var7.a, var2)) {
                            var5 = this.Init(var1, temporalFile, var3, var4);
                        }

                        return var5;
                    } catch (Exception var9) {
                        var10001 = false;
                    }
                }

                var5 = var6;
            }
        }

        return var5;
    }

    private boolean Init(GlobalWork var1, ByteBuffer var2, int var3, int var4) {
        this.Dispose(var1);
        boolean var22;
        if (var2 == null) {
            var22 = false;
        } else {
            var2.position(0);
            int var6 = (var2.get() & 255 | (var2.get() & 255) << 8) ^ GlobalH.codec_Count;
            int var5 = 0;

            while(true) {
                if (var5 >= var6) {
                    var22 = true;
                    break;
                }

                var2.position((var5 << 4) + 2);
                byte var19 = var2.get();
                byte var18 = var2.get();
                byte var15 = var2.get();
                byte var16 = var2.get();
                int var9 = GlobalH.codec_Offset;
                byte var10 = var2.get();
                byte var14 = var2.get();
                byte var11 = var2.get();
                byte var21 = var2.get();
                int var8 = GlobalH.codec_Size;
                byte var20 = var2.get();
                byte var7 = var2.get();
                byte var12 = var2.get();
                byte var13 = var2.get();
                int var17 = GlobalH.codec_Type;
                var2.position((var6 << 4) + 2 + ((var19 & 255 | (var18 & 255) << 8 | (var15 & 255) << 16 | (var16 & 255) << 24) ^ var5 ^ var9));
                if (!this.decodeData(var1, var5, var2, (var10 & 255 | (var14 & 255) << 8 | (var11 & 255) << 16 | (var21 & 255) << 24) ^ var5 ^ var8, ((var20 & 255) << 24 | (var7 & 255) << 16 | (var12 & 255) << 8 | var13 & 255) ^ var5 ^ var17, var3, var4)) {
                    var22 = false;
                    break;
                }

                ++var5;
            }
        }

        return var22;
    }
    
    private boolean decodeData(GlobalWork var1, int var2, ByteBuffer var3, int var4, int var5, int var6, int var7) {
        boolean var11;
        if (GlobalH.PNG_TYPE == var5) {
            if ((var7 & 1) == 0) {
                AndroidGLTexture var12 = new AndroidGLTexture();
                byte var8 = var3.get();
                byte var15 = var3.get();
                var6 = GlobalH.codec_W;
                byte var9 = var3.get();
                byte var10 = var3.get();
                var7 = GlobalH.codec_H;
                if (!var12.loadTexture(var3.position(), var4 - 4, ((var8 & 255) << 8 | var15 & 255) ^ var2 ^ var6, ((var9 & 255) << 8 | var10 & 255) ^ var2 ^ var7, true)) {
                    var11 = false;
                    return var11;
                }

                this.imageList.add(var12);
            }
        } else if (GlobalH.ACT_TYPE == var5) {
            if ((var7 & 2) == 0) {
                if (var6 != 1) {
                    this.data[1] = null;
                    this.data[1] = new byte[var4];
                    var3.get(this.data[1], 0, var4);
                } else if (!this.binCnv(1, var3, var4)) {
                    this.Dispose(var1);
                    var11 = false;
                    return var11;
                }
            }
        } else if (GlobalH.BIN_TYPE == var5) {
            if ((var7 & 4) == 0) {
                if (var6 != 2) {
                    this.data[2] = null;
                    this.data[2] = new byte[var4];
                    var3.get(this.data[2], 0, var4);
                } else if (!this.binCnv(2, var3, var4)) {
                    this.Dispose(var1);
                    var11 = false;
                    return var11;
                }
            }
        } else if (GlobalH.CNV_TYPE == var5) {
            if ((var7 & 8) == 0) {
                if (var6 != 0) {
                    this.data[0] = null;
                    this.data[0] = new byte[var4];
                    var3.get(this.data[0], 0, var4);
                } else if (!this.binCnv(3, var3, var4)) {
                    this.Dispose(var1);
                    var11 = false;
                    return var11;
                }
            }
        } else if (GlobalH.DAC_TYPE == var5) {
            if ((var7 & 16) == 0) {
                if (var6 != 3) {
                    this.data[3] = null;
                    this.data[3] = new byte[var4];
                    var3.get(this.data[3], 0, var4);
                } else if (!this.binCnv(4, var3, var4)) {
                    this.Dispose(var1);
                    var11 = false;
                    return var11;
                }
            }
        } else if (GlobalH.SPR_TYPE == var5) {
            if ((var7 & 32) == 0) {
                if (this.sprite != null) {
                    this.sprite.Dispose(var1);
                    this.sprite = null;
                }

                if (var4 > 0) {
                    this.sprite = new PrivSpriteData();
                    this.sprite.Init(var1, var3.position(), var3);
                }
            }
        } else if (GlobalH.WAV_TYPE == var5) {
            this.sound[this.iSoundCount] = null;
            this.sound[this.iSoundCount] = new byte[(var3.get() & 255 | (var3.get() & 255) << 8 | (var3.get() & 255) << 16 | (var3.get() & 255) << 24) ^ var2 ^ GlobalH.codec_Count];
            if (this.sound[this.iSoundCount] != null) {
                if (var3.get() == 0) {
                    var3.get(this.sound[this.iSoundCount], 0, var4 - 5);
                } else {
                    a var13 = DragonballtapActivity.privData;
                    var2 = var3.position();
                    byte[] var14 = this.sound[this.iSoundCount];
                    a.w(var13.a, var2, var4 - 5, var14);
                }

                ++this.iSoundCount;
            }
        }

        var11 = true;
        return var11;
    }
    
    private boolean binCnv(int var1, ByteBuffer var2, int var3) {
        this.piGameData = null;
        this.piGameDataPos = null;
        this.piGameDataXSize = null;
        this.piGameDataYSize = null;

        boolean var5;
        label72: {
            boolean var10001;
            try {
                this.piGameData = new short[var3];
            } catch (Exception var11) {
                var10001 = false;
                break label72;
            }

            for(var1 = 0; var1 < var3; ++var1) {
                try {
                    this.piGameData[var1] = (short)(var2.get() & 255);
                } catch (Exception var10) {
                    var10001 = false;
                    break label72;
                }
            }

            try {
                var3 = (this.piGameData[1] << 8 | this.piGameData[0]) ^ GlobalH.codec_XYCount;
                this.piGameDataPos = new int[var3];
                this.piGameDataXSize = new int[var3];
                this.piGameDataYSize = new int[var3];
            } catch (Exception var9) {
                var10001 = false;
                break label72;
            }

            var1 = 0;

            while(true) {
                if (var1 >= var3) {
                    var5 = true;
                    return var5;
                }

                int var4 = var1 * 8 + 2;

                try {
                    this.piGameDataPos[var1] = (this.piGameData[var4 + 3] << 24 | this.piGameData[var4 + 2] << 16 | this.piGameData[var4 + 1] << 8 | this.piGameData[var4 + 0]) ^ var1 ^ GlobalH.codec_XYOffset;
                } catch (Exception var8) {
                    var10001 = false;
                    break;
                }

                var4 += 4;

                try {
                    this.piGameDataXSize[var1] = (this.piGameData[var4 + 1] << 8 | this.piGameData[var4 + 0]) ^ var1 ^ GlobalH.codec_X;
                } catch (Exception var7) {
                    var10001 = false;
                    break;
                }

                var4 += 2;

                try {
                    this.piGameDataYSize[var1] = (this.piGameData[var4 + 1] << 8 | this.piGameData[var4 + 0]) ^ var1 ^ GlobalH.codec_Y;
                } catch (Exception var6) {
                    var10001 = false;
                    break;
                }

                ++var1;
            }
        }

        var5 = false;
        return var5;
    }

    public static final GameData newGameDataInstance() {
        Object var0;
        if (GlobalH.isPriv) {
            var0 = new PrivGameData();
        } else {
            var0 = new GameData();
        }

        return (GameData)var0;
    }

    public class PrivSpriteData extends GameData.SpriteData {
    public boolean Init(GlobalWork var1, int var2, ByteBuffer var3) {
        boolean var13;
        label73: {
            boolean var10001;
            try {
                this.Clear(var1);
            } catch (Exception var19) {
                var10001 = false;
                break label73;
            }

            if (var3 == null) {
                var13 = false;
                return var13;
            }

            int var5;
            try {
                var5 = (var3.get() & 255 | (var3.get() & 255) << 8) ^ GlobalH.codec_Count;
            } catch (Exception var18) {
                var10001 = false;
                break label73;
            }

            int var4 = 0;

            while(true) {
                if (var4 >= var5) {
                    var13 = true;
                    return var13;
                }

                label58: {
                    label57: {
                        AndroidGLTexture var20;
                        label75: {
                            int var6;
                            int var7;
                            try {
                                var3.position(var2 + (var4 << 4) + 2);
                                byte var10 = var3.get();
                                int var12 = var3.get();
                                byte var8 = var3.get();
                                int var11 = var3.get();
                                int var9 = GlobalH.codec_Offset;
                                var6 = (var3.get() & 255 | (var3.get() & 255) << 8 | (var3.get() & 255) << 16 | (var3.get() & 255) << 24) ^ var4 ^ GlobalH.codec_Size;
                                var7 = ((var3.get() & 255) << 24 | (var3.get() & 255) << 16 | (var3.get() & 255) << 8 | var3.get() & 255) ^ var4 ^ GlobalH.codec_Type;
                                var3.position(var2 + (var5 << 4) + 2 + ((var10 & 255 | (var12 & 255) << 8 | (var8 & 255) << 16 | (var11 & 255) << 24) ^ var4 ^ var9));
                                if (GlobalH.PNG_TYPE == var7) {
                                    var20 = new AndroidGLTexture();
                                    byte var21 = var3.get();
                                    var8 = var3.get();
                                    var12 = GlobalH.codec_W;
                                    byte var22 = var3.get();
                                    var10 = var3.get();
                                    var11 = GlobalH.codec_H;
                                    if (!var20.loadTexture(var3.position(), var6 - 4, ((var21 & 255) << 8 | var8 & 255) ^ var4 ^ var12, ((var22 & 255) << 8 | var10 & 255) ^ var4 ^ var11, true)) {
                                        break label58;
                                    }
                                    break label75;
                                }
                            } catch (Exception var17) {
                                var10001 = false;
                                break;
                            }

                            try {
                                if (GlobalH.BIN_TYPE != var7) {
                                    break label57;
                                }
                            } catch (Exception var16) {
                                var10001 = false;
                                break;
                            }

                            if (var6 <= 0) {
                                var13 = false;
                                return var13;
                            }

                            try {
                                this.pData[0] = null;
                                this.pData[0] = new byte[var6];
                                var3.get(this.pData[0], 0, var6);
                                break label57;
                            } catch (Exception var14) {
                                var10001 = false;
                                break;
                            }
                        }

                        try {
                            this._imageList.add(var20);
                        } catch (Exception var15) {
                            var10001 = false;
                            break;
                        }
                    }

                    ++var4;
                    continue;
                }

                var13 = false;
                return var13;
            }
        }

        var13 = false;
        return var13;
    }
    }

}

