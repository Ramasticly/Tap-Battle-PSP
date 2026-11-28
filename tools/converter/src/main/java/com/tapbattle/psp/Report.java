package com.tapbattle.psp;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

/** Relatorio da conversao: o que foi feito, avisos e erros. */
public final class Report {
    private final List<String> lines = new ArrayList<>();
    private final List<String> warnings = new ArrayList<>();
    private final List<String> errors = new ArrayList<>();
    private final Map<String, Integer> counts = new TreeMap<>();
    private final Map<String, Integer> formats = new TreeMap<>();
    private long bytesIn, bytesOut;
    private boolean verbose;

    public void setVerbose(boolean v) { verbose = v; }

    public void info(String s) { lines.add(s); }
    public void warn(String s) { warnings.add(s); }
    public void error(String s) { errors.add(s); }
    public boolean hasErrors() { return !errors.isEmpty(); }
    public List<String> warnings() { return warnings; }
    public List<String> errors() { return errors; }

    public void count(String what) { counts.merge(what, 1, Integer::sum); }

    private final Map<String, Integer> kept = new TreeMap<>();
    /** Entrada de tipo que o jogo ignora, mantida sem conversao (um aviso agrupado por tipo). */
    public void kept(String type) { kept.merge(type, 1, Integer::sum); }

    public void file(String name, long in, long out) {
        bytesIn += in;
        bytesOut += out;
        lines.add(String.format("%-28s %9d -> %9d bytes", name, in, out));
    }

    public void texture(String label, int pngBytes, TextureEncoder.Result r) {
        count("textura");
        String f = r.fmt == TextureEncoder.FMT_8888 ? "8888" : r.fmt == TextureEncoder.FMT_CLUT8 ? "CLUT8" : "CLUT4";
        formats.merge(f, 1, Integer::sum);
        if (r.sw != r.w || r.sh != r.h) warn(label + ": " + r.describe());
        if (verbose) lines.add("  " + label + ": " + r.describe() + ", " + pngBytes + " -> " + r.blob.length + " bytes");
    }

    public String render() {
        StringBuilder sb = new StringBuilder();
        sb.append("== Conversao Tap Battle -> PSP ==\n");
        for (String l : lines) sb.append(l).append('\n');
        sb.append(String.format("Total: %d -> %d bytes%n", bytesIn, bytesOut));
        if (!counts.isEmpty()) sb.append("Entradas: ").append(counts).append('\n');
        if (!formats.isEmpty()) sb.append("Formatos de textura: ").append(formats).append('\n');
        for (Map.Entry<String, Integer> k : kept.entrySet())
            warnings.add(k.getValue() + " entradas '" + k.getKey() + "' mantidas sem conversao (o jogo ignora este tipo)");
        kept.clear();
        sb.append("Avisos: ").append(warnings.size()).append('\n');
        for (String w : warnings) sb.append("  AVISO ").append(w).append('\n');
        sb.append("Erros: ").append(errors.size()).append('\n');
        for (String e : errors) sb.append("  ERRO ").append(e).append('\n');
        return sb.toString();
    }
}
