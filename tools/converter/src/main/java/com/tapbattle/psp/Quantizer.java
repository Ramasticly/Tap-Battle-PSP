package com.tapbattle.psp;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/**
 * Quantizacao de cores para CLUT8: median-cut seguido de k-means (Lloyd), sem dithering.
 * Trabalha sobre ABGR premultiplicado (o formato final da textura), com erro quadratico nos 4 canais.
 * O indice 0 e sempre a cor 0x00000000 (transparente), exata: preenchimento e areas vazias.
 */
final class Quantizer {
    private Quantizer() {}

    static final class Result {
        final int[] palette;   // ABGR; palette[0] == 0
        final int[] index;     // indice por pixel
        final double psnr;     // dB (infinito se sem perda)

        Result(int[] palette, int[] index, double psnr) { this.palette = palette; this.index = index; this.psnr = psnr; }
    }

    private static final int ITER = 6;
    private static final int TRAIN_MAX = 16384;   // acima disso, o treino usa cores com 6 bits/canal

    static int ch(int c, int k) { return (c >>> (8 * k)) & 0xFF; }

    static Result quantize(int[] abgr, int k) {
        // histograma das cores nao transparentes
        Map<Integer, int[]> hist = new HashMap<>();
        for (int c : abgr) if (c != 0) hist.computeIfAbsent(c, z -> new int[1])[0]++;
        int[] cols = new int[hist.size()], cnt = new int[hist.size()];
        int n = 0;
        for (Map.Entry<Integer, int[]> e : hist.entrySet()) { cols[n] = e.getKey(); cnt[n] = e.getValue()[0]; n++; }

        // conjunto de treino (reduzido se houver cores demais)
        int[] tcols = cols, tcnt = cnt;
        if (n > TRAIN_MAX) {
            Map<Integer, long[]> red = new HashMap<>();   // chave 6 bits/canal -> soma por canal + contagem
            for (int i = 0; i < n; i++) {
                int c = cols[i], key = c & 0xFCFCFCFC;
                long[] s = red.computeIfAbsent(key, z -> new long[5]);
                for (int q = 0; q < 4; q++) s[q] += (long) ch(c, q) * cnt[i];
                s[4] += cnt[i];
            }
            tcols = new int[red.size()]; tcnt = new int[red.size()];
            int j = 0;
            for (long[] s : red.values()) {
                int c = 0;
                for (int q = 0; q < 4; q++) c |= (int) ((s[q] + s[4] / 2) / s[4]) << (8 * q);
                tcols[j] = c; tcnt[j] = (int) Math.min(Integer.MAX_VALUE, s[4]); j++;
            }
        }

        int slots = k - 1;
        double[][] cent = medianCut(tcols, tcnt, slots);
        kmeans(tcols, tcnt, cent);

        // paleta final (sem repetidas; alfa quase opaco vira opaco: premultiplicado continua valido)
        int[] pal = new int[cent.length + 1];
        int m = 1;
        for (double[] c : cent) {
            int a = clamp(c[3]);
            if (a >= 252) a = 255;
            int v = clamp(c[0]) | clamp(c[1]) << 8 | clamp(c[2]) << 16 | a << 24;
            if (v == 0) continue;
            boolean dup = false;
            for (int i = 1; i < m; i++) if (pal[i] == v) { dup = true; break; }
            if (!dup) pal[m++] = v;
        }
        pal = Arrays.copyOf(pal, m);

        // mapeia cada cor original para a mais proxima
        Map<Integer, Integer> map = new HashMap<>(n * 2);
        for (int i = 0; i < n; i++) map.put(cols[i], nearest(pal, cols[i]));
        int[] index = new int[abgr.length];
        double se = 0;
        for (int i = 0; i < abgr.length; i++) {
            int c = abgr[i];
            int idx = c == 0 ? 0 : map.get(c);
            index[i] = idx;
            int p = pal[idx];
            for (int q = 0; q < 4; q++) { int d = ch(c, q) - ch(p, q); se += d * d; }
        }
        double mse = se / (abgr.length * 4.0);
        double psnr = mse == 0 ? Double.POSITIVE_INFINITY : 10 * Math.log10(255.0 * 255.0 / mse);
        return new Result(pal, index, psnr);
    }

    static int clamp(double v) { return (int) Math.max(0, Math.min(255, Math.round(v))); }

    static int nearest(int[] pal, int c) {
        int c0 = ch(c, 0), c1 = ch(c, 1), c2 = ch(c, 2), c3 = ch(c, 3);
        int best = 1, bd = Integer.MAX_VALUE;
        for (int i = 1; i < pal.length; i++) {
            int p = pal[i];
            int d0 = c0 - (p & 0xFF), d1 = c1 - ((p >>> 8) & 0xFF), d2 = c2 - ((p >>> 16) & 0xFF), d3 = c3 - (p >>> 24);
            int d = d0 * d0 + d1 * d1 + d2 * d2 + d3 * d3;
            if (d < bd) { bd = d; best = i; }
        }
        return best;
    }

    /** Median-cut ponderado: divide a caixa de maior (amplitude x peso) no ponto mediano. */
    static double[][] medianCut(int[] cols, int[] cnt, int slots) {
        Integer[] order = new Integer[cols.length];
        for (int i = 0; i < order.length; i++) order[i] = i;
        List<int[]> boxes = new ArrayList<>();      // {inicio, fim}
        boxes.add(new int[] {0, cols.length});
        while (boxes.size() < slots) {
            int bi = -1, bch = 0;
            double bscore = 0;
            for (int i = 0; i < boxes.size(); i++) {
                int[] b = boxes.get(i);
                if (b[1] - b[0] < 2) continue;
                long w = 0;
                int[] lo = {255, 255, 255, 255}, hi = {0, 0, 0, 0};
                for (int j = b[0]; j < b[1]; j++) {
                    int c = cols[order[j]];
                    w += cnt[order[j]];
                    for (int q = 0; q < 4; q++) { int v = ch(c, q); if (v < lo[q]) lo[q] = v; if (v > hi[q]) hi[q] = v; }
                }
                for (int q = 0; q < 4; q++) {
                    double score = (hi[q] - lo[q]) * Math.sqrt(w);
                    if (score > bscore) { bscore = score; bi = i; bch = q; }
                }
            }
            if (bi < 0) break;
            int[] b = boxes.get(bi);
            final int q = bch;
            Arrays.sort(order, b[0], b[1], (x, y) -> Integer.compare(ch(cols[x], q), ch(cols[y], q)));
            long total = 0;
            for (int j = b[0]; j < b[1]; j++) total += cnt[order[j]];
            long acc = 0;
            int cut = b[0] + 1;
            for (int j = b[0]; j < b[1] - 1; j++) {
                acc += cnt[order[j]];
                if (acc * 2 >= total) { cut = j + 1; break; }
                cut = j + 2;
            }
            if (cut >= b[1]) cut = b[1] - 1;
            boxes.set(bi, new int[] {b[0], cut});
            boxes.add(new int[] {cut, b[1]});
        }
        double[][] cent = new double[boxes.size()][4];
        for (int i = 0; i < boxes.size(); i++) {
            int[] b = boxes.get(i);
            double w = 0;
            for (int j = b[0]; j < b[1]; j++) {
                int c = cols[order[j]], m = cnt[order[j]];
                for (int q = 0; q < 4; q++) cent[i][q] += ch(c, q) * (double) m;
                w += m;
            }
            for (int q = 0; q < 4; q++) cent[i][q] /= Math.max(1, w);
        }
        return cent;
    }

    /** Lloyd: reatribui cada cor ao centro mais proximo e recalcula os centros. */
    static void kmeans(int[] cols, int[] cnt, double[][] cent) {
        int k = cent.length;
        for (int it = 0; it < ITER; it++) {
            double[][] sum = new double[k][4];
            double[] w = new double[k];
            for (int i = 0; i < cols.length; i++) {
                int c = cols[i];
                double c0 = ch(c, 0), c1 = ch(c, 1), c2 = ch(c, 2), c3 = ch(c, 3);
                int best = 0;
                double bd = Double.MAX_VALUE;
                for (int j = 0; j < k; j++) {
                    double[] p = cent[j];
                    double d0 = c0 - p[0], d1 = c1 - p[1], d2 = c2 - p[2], d3 = c3 - p[3];
                    double d = d0 * d0 + d1 * d1 + d2 * d2 + d3 * d3;
                    if (d < bd) { bd = d; best = j; }
                }
                double m = cnt[i];
                sum[best][0] += c0 * m; sum[best][1] += c1 * m; sum[best][2] += c2 * m; sum[best][3] += c3 * m;
                w[best] += m;
            }
            for (int j = 0; j < k; j++)
                if (w[j] > 0) for (int q = 0; q < 4; q++) cent[j][q] = sum[j][q] / w[j];
        }
    }
}
