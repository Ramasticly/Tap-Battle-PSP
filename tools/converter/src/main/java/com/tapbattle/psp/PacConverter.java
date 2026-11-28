package com.tapbattle.psp;

import java.util.ArrayList;
import java.util.List;

/**
 * Converte o conteudo de um .pac original no .pac PSP, mantendo o mesmo conteiner (o TCBManajer
 * tambem le .pac crus via GetResData2/readDataRaw):
 * <ul>
 *   <li>png  -> ptx (TextureEncoder)</li>
 *   <li>spr  -> mesmo mini-pac, com png -> ptx (recursivo)</li>
 *   <li>wav  -> bytes identicos (o jogo toca do offset 44 como 22050 Hz mono 16 bits); aviso se o
 *       cabecalho disser outra coisa</li>
 *   <li>act/bin/cnv/dac -> bytes identicos</li>
 *   <li>vid/web (Extras), plt, tipo vazio (paletas do mod) e qualquer tipo desconhecido -> bytes
 *       identicos: o GameData original ignora esses tipos, e remove-los deslocaria o indice das
 *       entradas seguintes (o TCBManajer tambem le .pac crus por indice)</li>
 * </ul>
 * Imagens que falham na decodificacao viram uma entrada ptx vazia (0 bytes): o runtime cria
 * textura 0 e mantem o indice, como o GameData original faz quando o PNG nao decodifica.
 */
public final class PacConverter {
    private final Report report;

    public PacConverter(Report report) { this.report = report; }

    public byte[] convert(String name, byte[] pac) {
        return PacCodec.write(convertEntries(name, PacCodec.read(pac), false));
    }

    private List<PacCodec.Entry> convertEntries(String name, List<PacCodec.Entry> in, boolean insideSpr) {
        List<PacCodec.Entry> out = new ArrayList<>(in.size());
        int img = 0;
        for (int i = 0; i < in.size(); i++) {
            PacCodec.Entry e = in.get(i);
            String where = name + "#" + i;
            switch (e.type) {
                case PacCodec.TYPE_PNG: {
                    String label = where + (insideSpr ? " (spr) " : " ") + "img " + img++;
                    out.add(new PacCodec.Entry(PacCodec.TYPE_PTX, texture(label, e.data), e.reserved));
                    break;
                }
                case PacCodec.TYPE_SPR: {
                    List<PacCodec.Entry> inner;
                    try {
                        inner = PacCodec.read(e.data);
                    } catch (IllegalArgumentException ex) {
                        report.warn(where + ": spr invalido (" + ex.getMessage() + "), copiado sem alteracao");
                        out.add(e);
                        break;
                    }
                    out.add(new PacCodec.Entry(PacCodec.TYPE_SPR,
                            PacCodec.write(convertEntries(name + "/spr", inner, true)), e.reserved));
                    break;
                }
                case PacCodec.TYPE_WAV: {
                    AudioConverter.WavInfo wi = AudioConverter.wavInfo(e.data);
                    if (wi == null) report.warn(where + ": wav sem cabecalho RIFF (o jogo toca a partir do byte 44)");
                    else if (!wi.matchesGameVoice())
                        report.warn(where + ": wav " + wi + " - o jogo toca como 22050 Hz mono 16 bits a partir do byte 44");
                    out.add(e);
                    report.count("wav");
                    break;
                }
                case PacCodec.TYPE_ACT:
                case PacCodec.TYPE_BIN:
                case PacCodec.TYPE_CNV:
                case PacCodec.TYPE_DAC:
                    out.add(e);
                    report.count(e.typeName());
                    break;
                default:
                    // vid/web/plt/vazio/desconhecido: mantido como esta (o jogo ignora)
                    out.add(e);
                    report.kept(e.typeName().isEmpty() ? "(vazio)" : e.typeName());
                    break;
            }
        }
        return out;
    }

    private byte[] texture(String label, byte[] png) {
        try {
            TextureEncoder.Result r = TextureEncoder.encodePng(png);
            report.texture(label, png.length, r);
            return r.blob;
        } catch (RuntimeException ex) {
            report.warn(label + ": imagem nao decodificou (" + ex.getMessage() + "), textura vazia");
            return new byte[0];
        }
    }
}
