package com.tapbattle.psp;

import com.zue.gd.util.CompileError;
import com.zue.gd.util.ErrorReporter;
import com.zue.gd.util.HelpFolder;
import com.zue.gd.util.PacBuilder;
import com.zue.gd.util.RealPacBuilder;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.FileVisitResult;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.SimpleFileVisitor;
import java.nio.file.StandardCopyOption;
import java.nio.file.attribute.BasicFileAttributes;
import java.util.Arrays;
import java.util.Comparator;
import java.util.Locale;

/**
 * Conversor de assets Tap Battle -> PSP (linha de comando).
 *
 * <pre>
 * java -jar tb-converter.jar --in &lt;pasta de assets&gt; --out &lt;pasta PSP&gt; [--report r.txt] [--prefer-pac] [--verbose]
 *     [--tex clut8|8888]
 * java -jar tb-converter.jar --pack &lt;pasta de um pack extraido&gt; --out &lt;pasta PSP&gt;
 * java -jar tb-converter.jar --pac &lt;arquivo.pac&gt; --out &lt;pasta PSP&gt;
 * </pre>
 *
 * Na pasta de assets:
 * <ul>
 *   <li>cada .pac e convertido;</li>
 *   <li>cada subpasta (exceto #HELP) e um pack extraido: e compilada com a biblioteca do Compiler
 *       (PacBuilder.build numa copia temporaria) e empacotada (RealPacBuilder.packFolder). Se existir
 *       a pasta E o .pac de mesmo nome, vale a pasta (mesma regra do Compiler no jogo), a menos que
 *       --prefer-pac seja usado;</li>
 *   <li>se_NN.ogg -> WAV PCM16; bgm_NN.ogg copiado (streaming no PSP); *.png soltos -> .ptx;
 *       *.bin soltos (save.bin, mk.bin) copiados; o resto e ignorado com aviso.</li>
 * </ul>
 * Codigo de saida: 0 = ok, 1 = houve erros, 2 = uso incorreto.
 */
public final class PspConverter {
    private final Report report = new Report();
    private final PacConverter pacs = new PacConverter(report);
    private final File out;
    private boolean preferPac;

    PspConverter(File out) { this.out = out; }

    public static void main(String[] args) {
        String in = null, pack = null, pac = null, outDir = null, reportPath = null;
        boolean preferPac = false, verbose = false;
        for (int i = 0; i < args.length; i++) {
            String a = args[i];
            switch (a) {
                case "--in": in = arg(args, ++i); break;
                case "--pack": pack = arg(args, ++i); break;
                case "--pac": pac = arg(args, ++i); break;
                case "--out": outDir = arg(args, ++i); break;
                case "--report": reportPath = arg(args, ++i); break;
                case "--prefer-pac": preferPac = true; break;
                case "--verbose": verbose = true; break;
                case "--tex": {
                    String t = arg(args, ++i);
                    if (!"clut8".equals(t) && !"8888".equals(t)) {
                        System.err.println("--tex deve ser clut8 ou 8888"); usage(); System.exit(2); return;
                    }
                    TextureEncoder.setQuantize("clut8".equals(t));
                    break;
                }
                case "-h": case "--help": usage(); System.exit(0); return;
                default: System.err.println("argumento desconhecido: " + a); usage(); System.exit(2); return;
            }
        }
        int sources = (in != null ? 1 : 0) + (pack != null ? 1 : 0) + (pac != null ? 1 : 0);
        if (outDir == null || sources != 1) { usage(); System.exit(2); return; }

        String src = in != null ? in : pack;
        if (src != null) {
            try {
                if (new File(src).getCanonicalFile().equals(new File(outDir).getCanonicalFile())) {
                    System.err.println("ERRO: o destino nao pode ser a propria pasta de origem (os originais seriam sobrescritos).");
                    System.exit(2);
                    return;
                }
            } catch (IOException e) {
                // segue: o erro real (pasta inexistente etc.) aparece na conversao
            }
        }
        PspConverter c = new PspConverter(new File(outDir));
        c.preferPac = preferPac;
        c.report.setVerbose(verbose);
        try {
            Files.createDirectories(c.out.toPath());
            if (in != null) c.convertAssetsDir(new File(in));
            else if (pack != null) c.convertPackFolder(new File(pack));
            else c.convertPacFile(new File(pac));
        } catch (Exception e) {
            c.report.error("falha geral: " + e);
        }
        String text = c.report.render();
        System.out.print(text);
        if (reportPath != null) {
            try {
                Files.write(new File(reportPath).toPath(), text.getBytes(StandardCharsets.UTF_8));
            } catch (IOException e) {
                System.err.println("nao foi possivel gravar o relatorio: " + e.getMessage());
            }
        }
        System.exit(c.report.hasErrors() ? 1 : 0);
    }

    private static String arg(String[] a, int i) {
        if (i >= a.length) { usage(); System.exit(2); }
        return a[i];
    }

    private static void usage() {
        System.err.println("Uso:\n"
                + "  java -jar tb-converter.jar --in <pasta de assets> --out <pasta PSP> [--report r.txt] [--prefer-pac] [--verbose]\n"
                + "      [--tex clut8|8888]  imagens com mais de 256 cores: CLUT8 quantizado (padrao) ou 8888\n"
                + "  java -jar tb-converter.jar --pack <pasta de um pack extraido> --out <pasta PSP>\n"
                + "  java -jar tb-converter.jar --pac <arquivo.pac> --out <pasta PSP>");
    }

    Report report() { return report; }

    // ------------------------------------------------------------------

    void convertAssetsDir(File dir) throws IOException {
        if (!dir.isDirectory()) throw new IOException("pasta de assets nao encontrada: " + dir);
        File[] files = dir.listFiles();
        if (files == null) return;
        Arrays.sort(files, Comparator.comparing(f -> f.getName().toLowerCase(Locale.ROOT)));
        for (File f : files) {
            String n = f.getName(), lower = n.toLowerCase(Locale.ROOT);
            if (f.isDirectory()) {
                if (HelpFolder.isHelp(f)) continue;
                if (preferPac && new File(dir, n + ".pac").isFile()) continue;
                convertPackFolder(f);
            } else if (lower.endsWith(".pac")) {
                String base = n.substring(0, n.length() - 4);
                if (!preferPac && new File(dir, base).isDirectory()) {
                    report.info(n + ": ignorado (a pasta extraida '" + base + "' tem prioridade)");
                    continue;
                }
                convertPacFile(f);
            } else if (lower.endsWith(".ogg")) {
                convertOgg(f);
            } else if (lower.endsWith(".png")) {
                convertLoosePng(f);
            } else if (lower.endsWith(".bin")) {
                copy(f, new File(out, n));
            } else {
                report.warn(n + ": ignorado (tipo nao usado pelo port)");
            }
        }
    }

    void convertPacFile(File f) throws IOException {
        byte[] src = Files.readAllBytes(f.toPath());
        String name = f.getName().substring(0, f.getName().length() - 4);
        writePac(name, src);
    }

    private void writePac(String name, byte[] src) throws IOException {
        byte[] dst;
        try {
            dst = pacs.convert(name, src);
        } catch (IllegalArgumentException e) {
            report.error(name + ".pac: " + e.getMessage());
            return;
        }
        Files.write(new File(out, name + ".pac").toPath(), dst);
        report.file(name + ".pac", src.length, dst.length);
    }

    /** Compila uma pasta de pack extraida (copia temporaria) e converte o .pac resultante. */
    void convertPackFolder(File folder) throws IOException {
        if (!folder.isDirectory()) throw new IOException("pasta de pack nao encontrada: " + folder);
        String name = folder.getName();
        Path tmpRoot = Files.createTempDirectory("tbconv");
        try {
            File work = new File(tmpRoot.toFile(), name);   // o nome da pasta importa (gamedata/text00)
            copyTree(folder.toPath(), work.toPath());
            ErrorReporter rep = new ErrorReporter();
            PacBuilder.isApp = false;
            PacBuilder.cleanProjectFolder(work);
            try {
                PacBuilder.build(work.getAbsolutePath(), null, null, rep);
            } catch (Exception e) {
                report.error(name + ": falha ao compilar a pasta (" + e + ")");
                return;
            }
            for (CompileError ce : rep.getErrors()) {
                String msg = name + ": " + ce;
                if (ce.severity == CompileError.Severity.ERROR) report.error(msg);
                else report.warn(msg);
            }
            if (rep.hasErrors()) {
                report.error(name + ": pack nao gerado por causa dos erros de compilacao acima");
                return;
            }
            byte[] pac = RealPacBuilder.packFolder(work);
            if (pac.length <= 2) report.warn(name + ": pasta sem nenhum arquivo que o jogo carrega (pack vazio)");
            writePac(name, pac);
        } finally {
            deleteTree(tmpRoot);
        }
    }

    private void convertOgg(File f) throws IOException {
        String n = f.getName(), lower = n.toLowerCase(Locale.ROOT);
        byte[] src = Files.readAllBytes(f.toPath());
        if (lower.startsWith("se_")) {
            try {
                byte[] wav = AudioConverter.oggToWav(src);
                String outName = n.substring(0, n.length() - 4) + ".wav";
                Files.write(new File(out, outName).toPath(), wav);
                report.file(outName, src.length, wav.length);
                report.count("se");
            } catch (RuntimeException e) {
                report.error(n + ": OGG nao decodificou (" + e.getMessage() + ")");
            }
        } else {
            copy(f, new File(out, n));     // bgm e outros: streaming com stb_vorbis no PSP
            report.count("ogg");
        }
    }

    private void convertLoosePng(File f) throws IOException {
        String n = f.getName();
        byte[] src = Files.readAllBytes(f.toPath());
        try {
            TextureEncoder.Result r = TextureEncoder.encodePng(src);
            report.texture(n, src.length, r);
            String outName = n.substring(0, n.length() - 4) + ".ptx";
            Files.write(new File(out, outName).toPath(), r.blob);
            report.file(outName, src.length, r.blob.length);
        } catch (RuntimeException e) {
            report.error(n + ": imagem nao decodificou (" + e.getMessage() + ")");
        }
    }

    private void copy(File from, File to) throws IOException {
        Files.copy(from.toPath(), to.toPath(), StandardCopyOption.REPLACE_EXISTING);
        report.file(to.getName(), from.length(), to.length());
    }

    private static void copyTree(Path from, Path to) throws IOException {
        Files.walkFileTree(from, new SimpleFileVisitor<Path>() {
            @Override public FileVisitResult preVisitDirectory(Path d, BasicFileAttributes a) throws IOException {
                Files.createDirectories(to.resolve(from.relativize(d).toString()));
                return FileVisitResult.CONTINUE;
            }

            @Override public FileVisitResult visitFile(Path f, BasicFileAttributes a) throws IOException {
                Files.copy(f, to.resolve(from.relativize(f).toString()), StandardCopyOption.REPLACE_EXISTING);
                return FileVisitResult.CONTINUE;
            }
        });
    }

    private static void deleteTree(Path p) {
        try {
            Files.walkFileTree(p, new SimpleFileVisitor<Path>() {
                @Override public FileVisitResult visitFile(Path f, BasicFileAttributes a) throws IOException {
                    Files.delete(f);
                    return FileVisitResult.CONTINUE;
                }

                @Override public FileVisitResult postVisitDirectory(Path d, IOException e) throws IOException {
                    Files.delete(d);
                    return FileVisitResult.CONTINUE;
                }
            });
        } catch (IOException ignored) {
            // temporario: falha na limpeza nao afeta o resultado
        }
    }
}
