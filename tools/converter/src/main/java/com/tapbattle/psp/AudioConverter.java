package com.tapbattle.psp;

import com.jcraft.jogg.Packet;
import com.jcraft.jogg.Page;
import com.jcraft.jogg.StreamState;
import com.jcraft.jogg.SyncState;
import com.jcraft.jorbis.Block;
import com.jcraft.jorbis.Comment;
import com.jcraft.jorbis.DspState;
import com.jcraft.jorbis.Info;
import java.io.ByteArrayOutputStream;

/**
 * Audio:
 * - OGG (efeitos se_NN.ogg) -> WAV PCM 16 bits, mesma taxa e canais (decodificado com JOrbis).
 * - WAV de dentro dos .pac (vozes): o jogo original toca os bytes a partir do offset 44 como PCM
 *   16 bits mono 22050 Hz, ignorando o cabecalho (SoundEffect.loadAudioTrack + audioThread).
 *   Por isso esses WAVs NAO sao alterados; wavInfo so serve para avisar no relatorio.
 */
public final class AudioConverter {
    private AudioConverter() {}

    public static final class WavInfo {
        public int format, channels, rate, bits, dataOffset = -1, dataSize;

        public boolean matchesGameVoice() {
            return format == 1 && channels == 1 && rate == 22050 && bits == 16 && dataOffset == 44;
        }

        @Override public String toString() {
            return "fmt=" + format + " " + channels + "ch " + rate + "Hz " + bits + "bit dados@" + dataOffset;
        }
    }

    /** Le o cabecalho RIFF/WAVE; retorna null se nao for WAV. */
    public static WavInfo wavInfo(byte[] b) {
        if (b == null || b.length < 12 || b[0] != 'R' || b[1] != 'I' || b[2] != 'F' || b[3] != 'F'
                || b[8] != 'W' || b[9] != 'A' || b[10] != 'V' || b[11] != 'E') return null;
        WavInfo w = new WavInfo();
        int p = 12;
        while (p + 8 <= b.length) {
            int len = PacCodec.s32(b, p + 4);
            String id = new String(b, p, 4, java.nio.charset.StandardCharsets.ISO_8859_1);
            if (id.equals("fmt ") && p + 24 <= b.length) {
                w.format = PacCodec.u16(b, p + 8);
                w.channels = PacCodec.u16(b, p + 10);
                w.rate = PacCodec.s32(b, p + 12);
                w.bits = PacCodec.u16(b, p + 22);
            } else if (id.equals("data")) {
                w.dataOffset = p + 8;
                w.dataSize = Math.min(len, b.length - w.dataOffset);
                break;
            }
            if (len < 0) break;
            p += 8 + len + (len & 1);
        }
        return w;
    }

    public static byte[] pcm16ToWav(byte[] pcm, int rate, int channels) {
        ByteArrayOutputStream o = new ByteArrayOutputStream(44 + pcm.length);
        o.write('R'); o.write('I'); o.write('F'); o.write('F');
        PacCodec.le32(o, 36 + pcm.length);
        o.write('W'); o.write('A'); o.write('V'); o.write('E');
        o.write('f'); o.write('m'); o.write('t'); o.write(' ');
        PacCodec.le32(o, 16);
        PacCodec.le16(o, 1);
        PacCodec.le16(o, channels);
        PacCodec.le32(o, rate);
        PacCodec.le32(o, rate * channels * 2);
        PacCodec.le16(o, channels * 2);
        PacCodec.le16(o, 16);
        o.write('d'); o.write('a'); o.write('t'); o.write('a');
        PacCodec.le32(o, pcm.length);
        o.write(pcm, 0, pcm.length);
        return o.toByteArray();
    }

    /** Decodifica OGG Vorbis inteiro para WAV PCM16 (taxa e canais originais). */
    public static byte[] oggToWav(byte[] ogg) {
        SyncState sync = new SyncState();
        StreamState stream = new StreamState();
        Page page = new Page();
        Packet packet = new Packet();
        Info info = new Info();
        Comment comment = new Comment();
        DspState dsp = new DspState();
        Block block = new Block(dsp);
        ByteArrayOutputStream pcm = new ByteArrayOutputStream(ogg.length * 8);

        sync.init();
        int index = sync.buffer(ogg.length);
        System.arraycopy(ogg, 0, sync.data, index, ogg.length);
        sync.wrote(ogg.length);

        if (sync.pageout(page) != 1) throw new IllegalArgumentException("nao e um stream Ogg");
        stream.init(page.serialno());
        info.init();
        comment.init();
        if (stream.pagein(page) < 0 || stream.packetout(packet) != 1 || info.synthesis_headerin(comment, packet) < 0) {
            throw new IllegalArgumentException("cabecalho Vorbis invalido");
        }
        int headers = 1;
        while (headers < 3) {
            int r = sync.pageout(page);
            if (r == 0) throw new IllegalArgumentException("cabecalhos Vorbis incompletos");
            if (r < 0) continue;
            stream.pagein(page);
            while (headers < 3) {
                int pr = stream.packetout(packet);
                if (pr == 0) break;
                if (pr < 0) throw new IllegalArgumentException("cabecalho Vorbis corrompido");
                info.synthesis_headerin(comment, packet);
                headers++;
            }
        }
        int rate = info.rate;
        dsp.synthesis_init(info);
        block.init(dsp);
        int channels = info.channels;
        float[][][] pcmf = new float[1][][];
        int[] idx = new int[channels];

        boolean eos = false;
        while (!eos) {
            int r = sync.pageout(page);
            if (r == 0) break;
            if (r < 0) continue;
            stream.pagein(page);
            while (true) {
                int pr = stream.packetout(packet);
                if (pr == 0) break;
                if (pr < 0) continue;
                if (block.synthesis(packet) == 0) dsp.synthesis_blockin(block);
                int samples;
                while ((samples = dsp.synthesis_pcmout(pcmf, idx)) > 0) {
                    float[][] f = pcmf[0];
                    for (int i = 0; i < samples; i++) {
                        for (int c = 0; c < channels; c++) {
                            int v = (int) (f[c][idx[c] + i] * 32767.0f);
                            if (v > 32767) v = 32767;
                            if (v < -32768) v = -32768;
                            pcm.write(v & 0xFF);
                            pcm.write((v >> 8) & 0xFF);
                        }
                    }
                    dsp.synthesis_read(samples);
                }
            }
            if (page.eos() != 0) eos = true;
        }
        stream.clear();
        block.clear();
        dsp.clear();
        info.clear();
        sync.clear();
        return pcm16ToWav(pcm.toByteArray(), rate, channels);
    }
}
