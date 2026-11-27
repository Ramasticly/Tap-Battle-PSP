import java.io.IOException;
import java.io.PrintWriter;
import java.nio.charset.Charset;
import java.nio.charset.StandardCharsets;
import java.util.Random;

/**
 * Gera a tabela Shift_JIS -> Unicode do runtime (src/game/sjis_table.c) a partir do charset
 * "Shift_JIS" do PROPRIO Java, que e o que o jogo original usa em new String(bytes, "Shift_JIS").
 * Tambem gera vetores de teste (tests/sjis_vectors.h): sequencias de bytes (validas e invalidas)
 * e o resultado UTF-8 que o Java produz, para Shift_JIS e UTF-8.
 *
 * Uso (na raiz do repositorio):  java tools/sjis/GenSjisTable.java src/game/sjis_table.c tests/sjis_vectors.h
 *
 * Modelo do decodificador (validado pelos vetores):
 *   - single[b]: resultado de decodificar o byte b sozinho.
 *   - para cada byte "lider" L (algum par L,T decodifica para 1 caractere): pair[L][T] =
 *       codigo Unicode  -> o par e consumido inteiro;
 *       NOPAIR (0xFFFF) -> L e decodificado sozinho (single[L]) e T e reprocessado.
 */
public final class GenSjisTable {
    static final Charset SJIS = Charset.forName("Shift_JIS");

    public static void main(String[] args) throws IOException {
        if (args.length != 2) {
            System.err.println("uso: java GenSjisTable.java <saida sjis_table.c> <saida sjis_vectors.h>");
            System.exit(2);
        }
        int[] single = new int[256];
        for (int b = 0; b < 256; b++) {
            String s = new String(new byte[]{(byte) b}, SJIS);
            if (s.length() != 1) throw new IllegalStateException("byte " + b + " -> " + s.length() + " chars");
            single[b] = s.charAt(0);
        }
        int[][] pair = new int[256][];
        int leads = 0;
        for (int l = 0; l < 256; l++) {
            int[] row = new int[256];
            boolean any = false;
            for (int t = 0; t < 256; t++) {
                String s = new String(new byte[]{(byte) l, (byte) t}, SJIS);
                if (s.length() == 1) { row[t] = s.charAt(0); any = true; }
                else if (s.length() == 2 && s.charAt(0) == single[l] && s.charAt(1) == single[t]) row[t] = 0xFFFF;
                else throw new IllegalStateException(String.format("par %02X %02X inesperado: %s", l, t, hex(s)));
            }
            if (any) { pair[l] = row; leads++; }
        }

        try (PrintWriter o = new PrintWriter(args[0], StandardCharsets.UTF_8)) {
            o.println("/* sjis_table.c - GERADO por tools/sjis/GenSjisTable.java a partir do charset Shift_JIS do Java");
            o.println(" * (" + System.getProperty("java.vendor") + " " + System.getProperty("java.version") + "). Nao edite a mao. */");
            o.println("#include <stdint.h>");
            o.println();
            o.println("const uint16_t g_sjis_single[256] = {");
            dump(o, single);
            o.println("};");
            o.println();
            o.println("/* indice da linha em g_sjis_pair para cada byte lider (0xFF = nao e lider) */");
            int[] idx = new int[256];
            int k = 0;
            for (int l = 0; l < 256; l++) idx[l] = pair[l] != null ? k++ : 0xFF;
            o.println("const uint8_t g_sjis_lead_index[256] = {");
            dump(o, idx);
            o.println("};");
            o.println();
            o.println("const int g_sjis_lead_count = " + leads + ";");
            o.println("/* 0xFFFF = o par nao existe: decodifica o lider sozinho e reprocessa o segundo byte */");
            o.println("const uint16_t g_sjis_pair[" + leads + "][256] = {");
            for (int l = 0; l < 256; l++) {
                if (pair[l] == null) continue;
                o.printf("  /* lider 0x%02X */ {%n", l);
                dump(o, pair[l]);
                o.println("  },");
            }
            o.println("};");
        }

        Random r = new Random(20261127);
        try (PrintWriter o = new PrintWriter(args[1], StandardCharsets.UTF_8)) {
            o.println("/* sjis_vectors.h - GERADO por tools/sjis/GenSjisTable.java: bytes de entrada e o UTF-8 que o");
            o.println(" * Java produz em new String(bytes, charset). Nao edite a mao. */");
            o.println("typedef struct { const char *charset; int len; const unsigned char *in; const char *utf8; } SjisVector;");
            StringBuilder list = new StringBuilder();
            int n = 0;
            byte[][] fixed = {
                    "TAP BATTLE 123 ~\\".getBytes(StandardCharsets.US_ASCII),
                    "ドラゴンボール 孫悟空 ｶﾀｶﾅ　！".getBytes(SJIS),
                    "初回データをダウンロードします。".getBytes(SJIS),
                    {(byte) 0x82},                          // lider no fim
                    {(byte) 0x82, 0x20, 0x41},              // lider + segundo byte invalido
                    {(byte) 0x80, (byte) 0xA0, (byte) 0xFD, (byte) 0xFE, (byte) 0xFF},
                    {(byte) 0x85, 0x40, (byte) 0xEB, (byte) 0x9F, (byte) 0xF0, 0x40},   // areas sem mapeamento
            };
            for (byte[] b : fixed) n = vector(o, list, n, "Shift_JIS", b);
            for (int i = 0; i < 200; i++) {
                byte[] b = new byte[1 + r.nextInt(12)];
                for (int j = 0; j < b.length; j++) {
                    int p = r.nextInt(10);
                    b[j] = (byte) (p < 3 ? 0x20 + r.nextInt(0x5F) : p < 6 ? 0x81 + r.nextInt(0x1F) : p < 8 ? 0xE0 + r.nextInt(0x1D) : r.nextInt(256));
                }
                n = vector(o, list, n, "Shift_JIS", b);
            }
            byte[][] utf = {
                    "Tap Battle — ドラゴン".getBytes(StandardCharsets.UTF_8),
                    {(byte) 0xC3, (byte) 0xA9, 0x41},
                    {(byte) 0xE3, (byte) 0x81},                 // truncado
                    {(byte) 0xFF, 0x41, (byte) 0x80, 0x42},     // bytes invalidos
                    {(byte) 0xC0, (byte) 0xAF},                 // forma longa
                    {(byte) 0xED, (byte) 0xA0, (byte) 0x80},    // surrogate
                    {(byte) 0xF0, (byte) 0x9F, (byte) 0x98, (byte) 0x80},  // fora do BMP
            };
            for (byte[] b : utf) n = vector(o, list, n, "utf-8", b);
            o.println("static const SjisVector g_sjis_vectors[] = {");
            o.print(list);
            o.println("};");
            o.println("#define SJIS_VECTOR_COUNT " + n);
        }
        System.out.println("tabela: " + leads + " bytes lideres; vetores gerados");
    }

    static int vector(PrintWriter o, StringBuilder list, int n, String cs, byte[] b) {
        String s = new String(b, Charset.forName(cs));
        byte[] u = s.getBytes(StandardCharsets.UTF_8);
        o.print("static const unsigned char v" + n + "_in[] = {");
        for (int i = 0; i < b.length; i++) o.print((i > 0 ? "," : "") + (b[i] & 0xFF));
        o.println("};");
        StringBuilder lit = new StringBuilder();
        for (byte x : u) lit.append(String.format("\\x%02x", x & 0xFF));
        list.append("    {\"").append(cs).append("\", ").append(b.length).append(", v").append(n)
                .append("_in, \"").append(lit).append("\"},\n");
        return n + 1;
    }

    static void dump(PrintWriter o, int[] v) {
        for (int i = 0; i < v.length; i += 16) {
            o.print("   ");
            for (int j = i; j < i + 16 && j < v.length; j++) o.printf(" 0x%04X,", v[j]);
            o.println();
        }
    }

    static String hex(String s) {
        StringBuilder b = new StringBuilder();
        for (char c : s.toCharArray()) b.append(String.format("U+%04X ", (int) c));
        return b.toString();
    }
}
