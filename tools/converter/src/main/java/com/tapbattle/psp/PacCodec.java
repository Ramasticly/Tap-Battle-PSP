package com.tapbattle.psp;

import java.io.ByteArrayOutputStream;
import java.util.ArrayList;
import java.util.List;

/**
 * Le e escreve o conteiner .pac (o mesmo formato do jogo e do RealPacBuilder):
 * <pre>
 *   u16 count
 *   count x { s32 offset; s32 size; char type[4]; u32 reservado }   (16 bytes, little-endian)
 *   dados; offset relativo ao fim da tabela (2 + count*16)
 * </pre>
 * A escrita reproduz exatamente o RealPacBuilder.assemble (que e privado): dados em sequencia,
 * sem alinhamento, reservado = 0.
 */
public final class PacCodec {
    private PacCodec() {}

    public static final int TYPE_PNG = 0x706E6700;
    public static final int TYPE_ACT = 0x61637400;
    public static final int TYPE_BIN = 0x62696E00;
    public static final int TYPE_CNV = 0x636E7600;
    public static final int TYPE_DAC = 0x64616300;
    public static final int TYPE_SPR = 0x73707200;
    public static final int TYPE_WAV = 0x77617600;
    public static final int TYPE_VID = 0x76696400;
    public static final int TYPE_WEB = 0x77656200;
    /** Textura pronta para o PSP (formato PTX1, ver TextureEncoder). */
    public static final int TYPE_PTX = 0x70747800;

    public static final class Entry {
        public final int type;
        public final byte[] data;
        public final int reserved;

        public Entry(int type, byte[] data) { this(type, data, 0); }

        public Entry(int type, byte[] data, int reserved) {
            this.type = type;
            this.data = data;
            this.reserved = reserved;
        }

        public String typeName() { return PacCodec.typeName(type); }
    }

    public static String typeName(int type) {
        StringBuilder sb = new StringBuilder();
        for (int s = 24; s >= 0; s -= 8) {
            int c = (type >> s) & 0xFF;
            if (c != 0) sb.append(c >= 32 && c < 127 ? (char) c : '?');
        }
        return sb.toString();
    }

    public static List<Entry> read(byte[] src) {
        if (src == null || src.length < 2) throw new IllegalArgumentException("pac vazio ou truncado");
        int count = u16(src, 0);
        int base = 2 + count * 16;
        if (base > src.length) throw new IllegalArgumentException("tabela do pac maior que o arquivo");
        List<Entry> out = new ArrayList<>(count);
        for (int i = 0; i < count; i++) {
            int p = 2 + i * 16;
            int off = s32(src, p), size = s32(src, p + 4);
            int type = (src[p + 8] & 0xFF) << 24 | (src[p + 9] & 0xFF) << 16 | (src[p + 10] & 0xFF) << 8 | (src[p + 11] & 0xFF);
            int reserved = s32(src, p + 12);
            long start = (long) base + off;
            if (off < 0 || size < 0 || start + size > src.length) {
                throw new IllegalArgumentException("entrada " + i + " (" + typeName(type) + ") fora do arquivo");
            }
            byte[] d = new byte[size];
            System.arraycopy(src, (int) start, d, 0, size);
            out.add(new Entry(type, d, reserved));
        }
        return out;
    }

    public static byte[] write(List<Entry> entries) {
        int count = entries.size();
        if (count > 0xFFFF) throw new IllegalArgumentException("pac com mais de 65535 entradas");
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        o.write(count & 0xFF);
        o.write((count >> 8) & 0xFF);
        int off = 0;
        for (Entry e : entries) {
            le32(o, off);
            le32(o, e.data.length);
            o.write((e.type >> 24) & 0xFF);
            o.write((e.type >> 16) & 0xFF);
            o.write((e.type >> 8) & 0xFF);
            o.write(e.type & 0xFF);
            le32(o, e.reserved);
            off += e.data.length;
        }
        for (Entry e : entries) o.write(e.data, 0, e.data.length);
        return o.toByteArray();
    }

    static int u16(byte[] b, int p) { return (b[p] & 0xFF) | (b[p + 1] & 0xFF) << 8; }

    static int s32(byte[] b, int p) {
        return (b[p] & 0xFF) | (b[p + 1] & 0xFF) << 8 | (b[p + 2] & 0xFF) << 16 | (b[p + 3] & 0xFF) << 24;
    }

    static void le32(ByteArrayOutputStream o, int v) {
        o.write(v & 0xFF);
        o.write((v >> 8) & 0xFF);
        o.write((v >> 16) & 0xFF);
        o.write((v >> 24) & 0xFF);
    }

    static void le16(ByteArrayOutputStream o, int v) {
        o.write(v & 0xFF);
        o.write((v >> 8) & 0xFF);
    }
}
