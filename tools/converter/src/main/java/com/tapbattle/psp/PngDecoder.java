package com.tapbattle.psp;

import java.io.ByteArrayOutputStream;
import java.util.zip.DataFormatException;
import java.util.zip.Inflater;

/**
 * Decodificador PNG -> RGBA 8 bits, com o mesmo resultado do stb_image (usado no runtime):
 * sem correcao de gamma/ICC (o ImageIO aplica conversoes de espaco de cor em PNG cinza ou com
 * gAMA/iCCP, o que mudaria pixels). Suporta todos os tipos de cor, profundidades 1-16, tRNS e
 * entrelacamento Adam7. 16 bits -> 8 bits pegando o byte alto, como o stb.
 */
public final class PngDecoder {
    private PngDecoder() {}

    public static final class Image {
        public final int w, h;
        /** R,G,B,A por pixel, linha a linha. */
        public final byte[] rgba;

        public Image(int w, int h, byte[] rgba) {
            this.w = w;
            this.h = h;
            this.rgba = rgba;
        }
    }

    private static final byte[] SIG = {(byte) 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};

    public static boolean isPng(byte[] b) {
        if (b == null || b.length < 8) return false;
        for (int i = 0; i < 8; i++) if (b[i] != SIG[i]) return false;
        return true;
    }

    public static Image decode(byte[] b) {
        if (!isPng(b)) throw new IllegalArgumentException("nao e PNG");
        int p = 8, w = 0, h = 0, depth = 0, ctype = 0, interlace = 0;
        byte[] plte = null, trns = null;
        ByteArrayOutputStream idat = new ByteArrayOutputStream();
        while (p + 8 <= b.length) {
            int len = be32(b, p);
            String type = new String(b, p + 4, 4, java.nio.charset.StandardCharsets.ISO_8859_1);
            int d = p + 8;
            if (len < 0 || d + len > b.length) throw new IllegalArgumentException("chunk truncado: " + type);
            switch (type) {
                case "IHDR":
                    w = be32(b, d); h = be32(b, d + 4);
                    depth = b[d + 8] & 0xFF; ctype = b[d + 9] & 0xFF; interlace = b[d + 12] & 0xFF;
                    break;
                case "PLTE": plte = slice(b, d, len); break;
                case "tRNS": trns = slice(b, d, len); break;
                case "IDAT": idat.write(b, d, len); break;
                default: break;
            }
            p = d + len + 4;
            if (type.equals("IEND")) break;
        }
        if (w <= 0 || h <= 0) throw new IllegalArgumentException("IHDR invalido");
        int channels;
        switch (ctype) {
            case 0: channels = 1; break;
            case 2: channels = 3; break;
            case 3: channels = 1; break;
            case 4: channels = 2; break;
            case 6: channels = 4; break;
            default: throw new IllegalArgumentException("tipo de cor PNG invalido: " + ctype);
        }
        byte[] raw = inflate(idat.toByteArray());
        byte[] out = new byte[w * h * 4];
        Ctx c = new Ctx(w, h, depth, ctype, channels, plte, trns, out);
        if (interlace == 0) {
            c.pass(raw, 0, 0, 0, 1, 1, w, h);
        } else {
            int[][] a7 = {{0, 0, 8, 8}, {4, 0, 8, 8}, {0, 4, 4, 8}, {2, 0, 4, 4}, {0, 2, 2, 4}, {1, 0, 2, 2}, {0, 1, 1, 2}};
            int off = 0;
            for (int[] s : a7) {
                int pw = (w - s[0] + s[2] - 1) / s[2], ph = (h - s[1] + s[3] - 1) / s[3];
                if (pw <= 0 || ph <= 0) continue;
                off = c.pass(raw, off, s[0], s[1], s[2], s[3], pw, ph);
            }
        }
        return new Image(w, h, out);
    }

    private static final class Ctx {
        final int w, h, depth, ctype, channels;
        final byte[] plte, trns, out;

        Ctx(int w, int h, int depth, int ctype, int channels, byte[] plte, byte[] trns, byte[] out) {
            this.w = w; this.h = h; this.depth = depth; this.ctype = ctype; this.channels = channels;
            this.plte = plte; this.trns = trns; this.out = out;
        }

        /** Decodifica uma imagem (ou passo Adam7) de pw x ph; retorna o offset seguinte em raw. */
        int pass(byte[] raw, int off, int x0, int y0, int dx, int dy, int pw, int ph) {
            int bpp = Math.max(1, channels * depth / 8);              // bytes por pixel para o filtro
            int stride = (pw * channels * depth + 7) / 8;
            byte[] prev = new byte[stride], cur = new byte[stride];
            for (int y = 0; y < ph; y++) {
                if (off + 1 + stride > raw.length) throw new IllegalArgumentException("dados PNG truncados");
                int f = raw[off++] & 0xFF;
                System.arraycopy(raw, off, cur, 0, stride);
                off += stride;
                unfilter(f, cur, prev, bpp);
                for (int x = 0; x < pw; x++) store(cur, x, (x0 + x * dx), (y0 + y * dy));
                byte[] t = prev; prev = cur; cur = t;
            }
            return off;
        }

        int sample(byte[] row, int x, int ch) {
            int idx = x * channels + ch;
            switch (depth) {
                case 8: return row[idx] & 0xFF;
                case 16: return (row[idx * 2] & 0xFF) << 8 | (row[idx * 2 + 1] & 0xFF);
                default: {
                    int bit = idx * depth;
                    int v = (row[bit >> 3] & 0xFF) >> (8 - depth - (bit & 7));
                    return v & ((1 << depth) - 1);
                }
            }
        }

        /** Valor de 8 bits como o stb: escala profundidades baixas (exceto paleta) e corta 16 -> 8. */
        int to8(int v) {
            if (depth == 16) return v >> 8;
            if (depth == 8 || ctype == 3) return v;
            return v * (255 / ((1 << depth) - 1));
        }

        void store(byte[] row, int x, int ox, int oy) {
            int o = (oy * w + ox) * 4;
            int r, g, bl, a = 255;
            switch (ctype) {
                case 3: {
                    int i = sample(row, x, 0);
                    if (plte == null || i * 3 + 2 >= plte.length) { r = g = bl = 0; }
                    else { r = plte[i * 3] & 0xFF; g = plte[i * 3 + 1] & 0xFF; bl = plte[i * 3 + 2] & 0xFF; }
                    if (trns != null && i < trns.length) a = trns[i] & 0xFF;
                    break;
                }
                case 0: {
                    int v = sample(row, x, 0);
                    r = g = bl = to8(v);
                    if (trns != null && trns.length >= 2 && v == ((trns[0] & 0xFF) << 8 | (trns[1] & 0xFF))) a = 0;
                    break;
                }
                case 4:
                    r = g = bl = to8(sample(row, x, 0));
                    a = to8(sample(row, x, 1));
                    break;
                case 2: {
                    int vr = sample(row, x, 0), vg = sample(row, x, 1), vb = sample(row, x, 2);
                    r = to8(vr); g = to8(vg); bl = to8(vb);
                    if (trns != null && trns.length >= 6
                            && vr == ((trns[0] & 0xFF) << 8 | (trns[1] & 0xFF))
                            && vg == ((trns[2] & 0xFF) << 8 | (trns[3] & 0xFF))
                            && vb == ((trns[4] & 0xFF) << 8 | (trns[5] & 0xFF))) a = 0;
                    break;
                }
                default: // 6
                    r = to8(sample(row, x, 0)); g = to8(sample(row, x, 1));
                    bl = to8(sample(row, x, 2)); a = to8(sample(row, x, 3));
                    break;
            }
            out[o] = (byte) r; out[o + 1] = (byte) g; out[o + 2] = (byte) bl; out[o + 3] = (byte) a;
        }
    }

    private static void unfilter(int f, byte[] cur, byte[] prev, int bpp) {
        int n = cur.length;
        switch (f) {
            case 0: break;
            case 1: for (int i = bpp; i < n; i++) cur[i] += cur[i - bpp]; break;
            case 2: for (int i = 0; i < n; i++) cur[i] += prev[i]; break;
            case 3:
                for (int i = 0; i < n; i++) {
                    int left = i >= bpp ? cur[i - bpp] & 0xFF : 0;
                    cur[i] += (byte) ((left + (prev[i] & 0xFF)) >> 1);
                }
                break;
            case 4:
                for (int i = 0; i < n; i++) {
                    int a = i >= bpp ? cur[i - bpp] & 0xFF : 0, b = prev[i] & 0xFF, c = i >= bpp ? prev[i - bpp] & 0xFF : 0;
                    int pp = a + b - c, pa = Math.abs(pp - a), pb = Math.abs(pp - b), pc = Math.abs(pp - c);
                    cur[i] += (byte) (pa <= pb && pa <= pc ? a : pb <= pc ? b : c);
                }
                break;
            default: throw new IllegalArgumentException("filtro PNG invalido: " + f);
        }
    }

    private static byte[] inflate(byte[] z) {
        Inflater inf = new Inflater();
        inf.setInput(z);
        ByteArrayOutputStream o = new ByteArrayOutputStream(z.length * 4);
        byte[] buf = new byte[65536];
        try {
            while (!inf.finished()) {
                int n = inf.inflate(buf);
                if (n == 0 && (inf.needsInput() || inf.needsDictionary())) break;
                o.write(buf, 0, n);
            }
        } catch (DataFormatException e) {
            throw new IllegalArgumentException("zlib invalido no PNG: " + e.getMessage());
        } finally {
            inf.end();
        }
        return o.toByteArray();
    }

    private static int be32(byte[] b, int p) {
        return (b[p] & 0xFF) << 24 | (b[p + 1] & 0xFF) << 16 | (b[p + 2] & 0xFF) << 8 | (b[p + 3] & 0xFF);
    }

    private static byte[] slice(byte[] b, int p, int n) {
        byte[] r = new byte[n];
        System.arraycopy(b, p, r, 0, n);
        return r;
    }
}
