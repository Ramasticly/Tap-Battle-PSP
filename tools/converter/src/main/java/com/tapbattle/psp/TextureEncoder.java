package com.tapbattle.psp;

import java.io.ByteArrayOutputStream;
import java.util.HashMap;
import java.util.Map;

/**
 * Converte uma imagem (PNG) no formato de textura PSP "PTX1", pronto para o GU.
 *
 * <pre>
 * off  tam  campo
 *   0   4   "PTX1"
 *   4   2   w   largura original (o jogo calcula UV com ela)
 *   6   2   h   altura original
 *   8   2   sw  largura armazenada (<= 512; menor que w se foi reduzida)
 *  10   2   sh  altura armazenada
 *  12   2   pw  largura do buffer (potencia de 2)
 *  14   2   ph  altura do buffer (potencia de 2)
 *  16   1   fmt 0 = ABGR8888, 1 = CLUT8, 2 = CLUT4 (paleta sempre ABGR8888)
 *  17   1   swizzle (1 = blocos de 16 bytes x 8 linhas, layout rapido do GU)
 *  18   2   reservado
 *  20   4   tamanho dos dados de pixel
 *  24   4   offset da paleta a partir do inicio do bloco (0 = sem paleta)
 *  28   4   numero de cores da paleta (256 ou 16)
 *  32   ..  pixels; depois a paleta, alinhada em 16 bytes
 * </pre>
 *
 * Regras:
 * - Reducao acima de 512 px por media de caixa, identica a gfx_common.c:fill_pixels.
 * - Paleta apenas quando a imagem tem <= 16 / <= 256 cores RGBA EXATAS (sem perda nenhuma).
 * - Areas de preenchimento (fora de sw x sh) ficam transparentes (pixel 0 / indice 0 = cor 0x00000000).
 */
public final class TextureEncoder {
    private TextureEncoder() {}

    public static final int MAX = 512;
    public static final int FMT_8888 = 0, FMT_CLUT8 = 1, FMT_CLUT4 = 2;
    public static final int HEADER = 32;

    public static final class Result {
        public final byte[] blob;
        public final int w, h, sw, sh, pw, ph, fmt, colors;

        Result(byte[] blob, int w, int h, int sw, int sh, int pw, int ph, int fmt, int colors) {
            this.blob = blob; this.w = w; this.h = h; this.sw = sw; this.sh = sh;
            this.pw = pw; this.ph = ph; this.fmt = fmt; this.colors = colors;
        }

        public String describe() {
            String f = fmt == FMT_8888 ? "8888" : fmt == FMT_CLUT8 ? "CLUT8" : "CLUT4";
            String s = w + "x" + h + " " + f + (colors > 0 ? " (" + colors + " cores)" : "");
            if (sw != w || sh != h) s += " reduzida para " + sw + "x" + sh;
            return s;
        }
    }

    public static Result encodePng(byte[] png) {
        PngDecoder.Image img = PngDecoder.decode(png);
        return encode(img.w, img.h, img.rgba);
    }

    /**
     * rgba: R,G,B,A por pixel, alfa "reto" (como sai do PNG). A textura gerada e PREMULTIPLICADA,
     * como no Android (BitmapFactory -> Bitmap premultiplicado -> GLUtils.texImage2D): o jogo
     * depende disso (drawMode 3 = GL_ONE, GL_ONE_MINUS_SRC_ALPHA).
     */
    public static Result encode(int w, int h, byte[] rgba) {
        int sw = Math.min(w, MAX), sh = Math.min(h, MAX);
        int[] abgr = downscale(w, h, premultiply(rgba), sw, sh);

        // Paleta exata?
        Map<Integer, Integer> pal = new HashMap<>();
        boolean fits = true;
        for (int c : abgr) {
            if (!pal.containsKey(c)) {
                if (pal.size() >= 256) { fits = false; break; }
                pal.put(c, pal.size());
            }
        }
        int fmt = !fits ? FMT_8888 : pal.size() <= 16 ? FMT_CLUT4 : FMT_CLUT8;

        // A cor 0x00000000 (transparente) precisa estar na paleta se houver preenchimento.
        int minW = fmt == FMT_8888 ? 4 : fmt == FMT_CLUT8 ? 16 : 32;   // linha >= 16 bytes (swizzle)
        int pw = pow2(Math.max(sw, minW)), ph = pow2(Math.max(sh, 8));
        boolean padded = pw != sw || ph != sh;
        if (fmt != FMT_8888 && padded && !pal.containsKey(0)) {
            if (pal.size() == 16 && fmt == FMT_CLUT4) {
                fmt = FMT_CLUT8;
                minW = 16;
                pw = pow2(Math.max(sw, minW));
            } else if (pal.size() == 256) {
                fmt = FMT_8888;
                minW = 4;
                pw = pow2(Math.max(sw, minW));
            }
            if (fmt != FMT_8888) pal.put(0, pal.size());
        }

        int bitsPerPixel = fmt == FMT_8888 ? 32 : fmt == FMT_CLUT8 ? 8 : 4;
        int rowBytes = pw * bitsPerPixel / 8;
        byte[] linear = new byte[rowBytes * ph];
        int padIndex = fmt == FMT_8888 ? 0 : pal.getOrDefault(0, 0);
        for (int y = 0; y < ph; y++) {
            for (int x = 0; x < pw; x++) {
                boolean in = x < sw && y < sh;
                int c = in ? abgr[y * sw + x] : 0;
                if (fmt == FMT_8888) {
                    int o = y * rowBytes + x * 4;
                    linear[o] = (byte) c;
                    linear[o + 1] = (byte) (c >> 8);
                    linear[o + 2] = (byte) (c >> 16);
                    linear[o + 3] = (byte) (c >>> 24);
                } else {
                    int idx = in ? pal.get(c) : padIndex;
                    if (fmt == FMT_CLUT8) {
                        linear[y * rowBytes + x] = (byte) idx;
                    } else {
                        int o = y * rowBytes + (x >> 1);
                        // PSP T4: o pixel da esquerda fica no nibble baixo
                        if ((x & 1) == 0) linear[o] = (byte) ((linear[o] & 0xF0) | idx);
                        else linear[o] = (byte) ((linear[o] & 0x0F) | (idx << 4));
                    }
                }
            }
        }
        byte[] pixels = swizzle(linear, rowBytes, ph);

        int colors = fmt == FMT_8888 ? 0 : (fmt == FMT_CLUT8 ? 256 : 16);
        ByteArrayOutputStream o = new ByteArrayOutputStream(HEADER + pixels.length + colors * 4 + 16);
        o.write('P'); o.write('T'); o.write('X'); o.write('1');
        PacCodec.le16(o, w); PacCodec.le16(o, h);
        PacCodec.le16(o, sw); PacCodec.le16(o, sh);
        PacCodec.le16(o, pw); PacCodec.le16(o, ph);
        o.write(fmt); o.write(1); PacCodec.le16(o, 0);
        PacCodec.le32(o, pixels.length);
        int clutOff = colors > 0 ? align16(HEADER + pixels.length) : 0;
        PacCodec.le32(o, clutOff);
        PacCodec.le32(o, colors);
        o.write(pixels, 0, pixels.length);
        if (colors > 0) {
            while (o.size() < clutOff) o.write(0);
            int[] table = new int[colors];
            for (Map.Entry<Integer, Integer> e : pal.entrySet()) table[e.getValue()] = e.getKey();
            for (int c : table) PacCodec.le32(o, c);
        }
        return new Result(o.toByteArray(), w, h, sw, sh, pw, ph, fmt, fmt == FMT_8888 ? 0 : pal.size());
    }

    /** c * a / 255 arredondado, igual ao SkMulDiv255Round do Skia (Bitmap premultiplicado). */
    static int mulDiv255Round(int c, int a) {
        int t = c * a + 128;
        return (t + (t >> 8)) >> 8;
    }

    /** Copia premultiplicada de um buffer RGBA (mesma formula de texture.c:premultiply_rgba). */
    static byte[] premultiply(byte[] rgba) {
        byte[] o = rgba.clone();
        for (int i = 0; i + 3 < o.length; i += 4) {
            int a = o[i + 3] & 0xFF;
            if (a == 255) continue;
            for (int k = 0; k < 3; k++) o[i + k] = (byte) mulDiv255Round(o[i + k] & 0xFF, a);
        }
        return o;
    }

    /** Media de caixa com aritmetica inteira, igual a gfx_common.c:fill_pixels. Retorna ABGR. */
    static int[] downscale(int w, int h, byte[] rgba, int sw, int sh) {
        int[] out = new int[sw * sh];
        for (int y = 0; y < sh; y++) {
            int y0 = (int) ((long) y * h / sh), y1 = (int) ((long) (y + 1) * h / sh);
            if (y1 <= y0) y1 = y0 + 1;
            for (int x = 0; x < sw; x++) {
                int x0 = (int) ((long) x * w / sw), x1 = (int) ((long) (x + 1) * w / sw);
                if (x1 <= x0) x1 = x0 + 1;
                long r = 0, g = 0, b = 0, a = 0, n = 0;
                for (int yy = y0; yy < y1; yy++) {
                    for (int xx = x0; xx < x1; xx++) {
                        int p = (yy * w + xx) * 4;
                        r += rgba[p] & 0xFF; g += rgba[p + 1] & 0xFF; b += rgba[p + 2] & 0xFF; a += rgba[p + 3] & 0xFF;
                        n++;
                    }
                }
                out[y * sw + x] = (int) ((a / n) << 24 | (b / n) << 16 | (g / n) << 8 | (r / n));
            }
        }
        return out;
    }

    /** Swizzle do GU: blocos de 16 bytes x 8 linhas, gravados em sequencia. */
    static byte[] swizzle(byte[] in, int rowBytes, int height) {
        byte[] out = new byte[in.length];
        int blocksX = rowBytes / 16, o = 0;
        for (int by = 0; by < height / 8; by++)
            for (int bx = 0; bx < blocksX; bx++)
                for (int r = 0; r < 8; r++) {
                    System.arraycopy(in, (by * 8 + r) * rowBytes + bx * 16, out, o, 16);
                    o += 16;
                }
        return out;
    }

    /** Inverso de swizzle (usado nos testes). */
    static byte[] unswizzle(byte[] in, int rowBytes, int height) {
        byte[] out = new byte[in.length];
        int blocksX = rowBytes / 16, o = 0;
        for (int by = 0; by < height / 8; by++)
            for (int bx = 0; bx < blocksX; bx++)
                for (int r = 0; r < 8; r++) {
                    System.arraycopy(in, o, out, (by * 8 + r) * rowBytes + bx * 16, 16);
                    o += 16;
                }
        return out;
    }

    static int pow2(int v) { int p = 1; while (p < v) p <<= 1; return p; }

    static int align16(int v) { return (v + 15) & ~15; }
}
