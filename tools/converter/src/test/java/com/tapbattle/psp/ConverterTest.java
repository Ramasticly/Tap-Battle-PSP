package com.tapbattle.psp;

import static org.junit.jupiter.api.Assertions.*;

import com.zue.gd.util.PacExtractor;
import java.awt.image.BufferedImage;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Random;
import javax.imageio.IIOImage;
import javax.imageio.ImageIO;
import javax.imageio.ImageWriteParam;
import javax.imageio.ImageWriter;
import javax.imageio.stream.ImageOutputStream;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

class ConverterTest {

    // ---------- helpers ----------

    static BufferedImage image(int w, int h, int colors, long seed) {
        BufferedImage img = new BufferedImage(w, h, BufferedImage.TYPE_INT_ARGB);
        Random r = new Random(seed);
        int[] pal = new int[colors];
        for (int i = 0; i < colors; i++) pal[i] = r.nextInt();
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) img.setRGB(x, y, pal[r.nextInt(colors)]);
        return img;
    }

    static byte[] png(BufferedImage img, boolean interlaced) throws Exception {
        ByteArrayOutputStream bo = new ByteArrayOutputStream();
        ImageWriter wr = ImageIO.getImageWritersByFormatName("png").next();
        try (ImageOutputStream io = ImageIO.createImageOutputStream(bo)) {
            wr.setOutput(io);
            ImageWriteParam p = wr.getDefaultWriteParam();
            if (interlaced) p.setProgressiveMode(ImageWriteParam.MODE_DEFAULT);
            else p.setProgressiveMode(ImageWriteParam.MODE_DISABLED);
            wr.write(null, new IIOImage(img, null, null), p);
        }
        wr.dispose();
        return bo.toByteArray();
    }

    static byte[] rgbaOf(BufferedImage img) {
        int w = img.getWidth(), h = img.getHeight();
        byte[] o = new byte[w * h * 4];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int c = img.getRGB(x, y), p = (y * w + x) * 4;
                o[p] = (byte) (c >> 16); o[p + 1] = (byte) (c >> 8); o[p + 2] = (byte) c; o[p + 3] = (byte) (c >>> 24);
            }
        return o;
    }

    /** Le um texel do PTX como o runtime (gfx_common.c:gfx_tex_texel). Retorna ABGR. */
    static int texel(byte[] ptx, int x, int y) {
        int pw = PacCodec.u16(ptx, 12), fmt = ptx[16], swz = ptx[17];
        int clutOff = PacCodec.s32(ptx, 24);
        int bits = fmt == 0 ? 32 : fmt == 1 ? 8 : 4;
        int row = pw * bits / 8, xb = x * bits / 8;
        int off = swz != 0 ? (y / 8) * row * 8 + (xb / 16) * 128 + (y % 8) * 16 + (xb % 16) : y * row + xb;
        off += ptx[3] == '2' ? TextureEncoder.HEADER2 : TextureEncoder.HEADER;
        int b = ptx[off] & 0xFF;
        switch (fmt) {
            case 1: return PacCodec.s32(ptx, clutOff + b * 4);
            case 2: return PacCodec.s32(ptx, clutOff + ((x & 1) != 0 ? b >> 4 : b & 15) * 4);
            default: return PacCodec.s32(ptx, off);
        }
    }

    static int abgr(byte[] rgba, int i) {
        return (rgba[i * 4 + 3] & 0xFF) << 24 | (rgba[i * 4 + 2] & 0xFF) << 16 | (rgba[i * 4 + 1] & 0xFF) << 8 | (rgba[i * 4] & 0xFF);
    }

    static byte[] resource(String name) throws Exception {
        try (InputStream in = ConverterTest.class.getResourceAsStream("/" + name)) {
            assertNotNull(in, name);
            return in.readAllBytes();
        }
    }

    // ---------- PacCodec ----------

    @Test
    void pacRoundTripIsByteExact() {
        List<PacCodec.Entry> es = new ArrayList<>();
        es.add(new PacCodec.Entry(PacCodec.TYPE_BIN, new byte[]{1, 2, 3}));
        es.add(new PacCodec.Entry(PacCodec.TYPE_DAC, new byte[0]));
        es.add(new PacCodec.Entry(PacCodec.TYPE_ACT, new byte[]{9}, 0x1234));
        byte[] pac = PacCodec.write(es);
        assertEquals(2 + 3 * 16 + 4, pac.length);
        assertArrayEquals(pac, PacCodec.write(PacCodec.read(pac)));
    }

    @Test
    void pacRejectsTruncatedEntry() {
        byte[] pac = PacCodec.write(List.of(new PacCodec.Entry(PacCodec.TYPE_BIN, new byte[10])));
        assertThrows(IllegalArgumentException.class, () -> PacCodec.read(Arrays.copyOf(pac, pac.length - 1)));
    }

    // ---------- PngDecoder ----------

    @Test
    void pngDecoderMatchesImageIoIncludingInterlaced() throws Exception {
        BufferedImage img = image(37, 23, 300, 7);
        for (boolean il : new boolean[]{false, true}) {
            PngDecoder.Image d = PngDecoder.decode(png(img, il));
            assertEquals(37, d.w);
            assertEquals(23, d.h);
            assertArrayEquals(rgbaOf(img), d.rgba, "interlaced=" + il);
        }
    }

    // ---------- TextureEncoder ----------

    @Test
    void swizzleIsReversible() {
        byte[] in = new byte[64 * 16];
        new Random(1).nextBytes(in);
        assertArrayEquals(in, TextureEncoder.unswizzle(TextureEncoder.swizzle(in, 64, 16), 64, 16));
    }

    @Test
    void formatChoiceIsLosslessAndTexelsMatch() {
        int[][] cases = {{20, 12, 10}, {33, 17, 200}, {50, 40, 2000}};   // w, h, cores
        int[] expectFmt = {TextureEncoder.FMT_CLUT4, TextureEncoder.FMT_CLUT8, TextureEncoder.FMT_8888};
        TextureEncoder.setQuantize(false);   // o caso de 2000 cores so e sem perda em 8888
        try {
        for (int k = 0; k < cases.length; k++) {
            BufferedImage img = image(cases[k][0], cases[k][1], cases[k][2], k);
            byte[] rgba = rgbaOf(img);
            TextureEncoder.Result r = TextureEncoder.encode(img.getWidth(), img.getHeight(), rgba);
            byte[] pm = TextureEncoder.premultiply(rgba);   // a textura sai premultiplicada
            if (cases[k][2] <= 16) assertTrue(r.fmt == TextureEncoder.FMT_CLUT4 || r.fmt == TextureEncoder.FMT_CLUT8);
            else assertEquals(expectFmt[k], r.fmt);
            for (int y = 0; y < r.sh; y++)
                for (int x = 0; x < r.sw; x++)
                    assertEquals(abgr(pm, (y + r.cy) * r.w + x + r.cx), texel(r.blob, x, y), "caso " + k + " (" + x + "," + y + ")");
            // preenchimento transparente
            if (r.pw > r.sw) assertEquals(0, texel(r.blob, r.sw, 0));
            if (r.ph > r.sh) assertEquals(0, texel(r.blob, 0, r.sh));
            assertEquals(0, r.blob.length % 16, "blob alinhado");
            assertTrue(r.lossless());
        }
        } finally {
            TextureEncoder.setQuantize(true);
        }
    }

    @Test
    void transparentBordersAreCroppedWithMargin() {
        // 64x48 transparente com um bloco opaco em (20..29, 10..14)
        int w = 64, h = 48;
        byte[] rgba = new byte[w * h * 4];
        for (int y = 10; y < 15; y++)
            for (int x = 20; x < 30; x++) {
                int p = (y * w + x) * 4;
                rgba[p] = (byte) (x * 7); rgba[p + 1] = (byte) (y * 9); rgba[p + 2] = 77; rgba[p + 3] = (byte) 255;
            }
        TextureEncoder.Result r = TextureEncoder.encode(w, h, rgba);
        assertTrue(r.cropped());
        assertEquals('2', r.blob[3]);
        assertEquals(19, r.cx); assertEquals(9, r.cy);       // 1 px de margem
        assertEquals(12, r.cw); assertEquals(7, r.ch);
        assertEquals(r.cw, r.sw); assertEquals(r.ch, r.sh);
        assertEquals(19, PacCodec.u16(r.blob, 32)); assertEquals(9, PacCodec.u16(r.blob, 34));
        assertEquals(12, PacCodec.u16(r.blob, 36)); assertEquals(7, PacCodec.u16(r.blob, 38));
        // margem transparente e conteudo no lugar certo
        assertEquals(0, texel(r.blob, 0, 0));
        assertEquals(0, texel(r.blob, r.sw - 1, r.sh - 1));
        assertEquals(abgr(TextureEncoder.premultiply(rgba), 10 * w + 20), texel(r.blob, 1, 1));
        assertEquals(abgr(TextureEncoder.premultiply(rgba), 14 * w + 29), texel(r.blob, 10, 5));
        // encostado na borda: sem margem daquele lado; imagem toda opaca: sem recorte (PTX1)
        byte[] full = new byte[8 * 8 * 4];
        Arrays.fill(full, (byte) 255);
        TextureEncoder.Result f = TextureEncoder.encode(8, 8, full);
        assertFalse(f.cropped());
        assertEquals('1', f.blob[3]);
        // toda transparente: 1x1
        TextureEncoder.Result e = TextureEncoder.encode(32, 32, new byte[32 * 32 * 4]);
        assertEquals(1, e.cw); assertEquals(1, e.ch);
        assertEquals(0, texel(e.blob, 0, 0));
    }

    @Test
    void manyColorsAreQuantizedToClut8WithLowError() {
        // degrade suave RGBA com borda semi-transparente: > 256 cores
        int w = 128, h = 128;
        byte[] rgba = new byte[w * h * 4];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int p = (y * w + x) * 4;
                rgba[p] = (byte) (x * 2); rgba[p + 1] = (byte) (y * 2); rgba[p + 2] = (byte) ((x + y) & 255);
                rgba[p + 3] = (byte) (x < 8 ? x * 32 : 255);
            }
        TextureEncoder.Result r = TextureEncoder.encode(w, h, rgba);
        assertEquals(TextureEncoder.FMT_CLUT8, r.fmt);
        assertFalse(r.lossless());
        assertTrue(r.psnr > 32, "PSNR " + r.psnr);
        assertTrue(r.colors <= 256);
        // a cor 0 (transparente) existe na paleta e o preenchimento usa ela
        assertEquals(0, texel(r.blob, r.sw, 0) | (r.pw > r.sw ? 0 : 0));
        // erro por texel limitado
        byte[] pm = TextureEncoder.premultiply(rgba);
        int worst = 0;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int a = abgr(pm, y * w + x), b = texel(r.blob, x, y);
                for (int q = 0; q < 4; q++) worst = Math.max(worst, Math.abs(((a >>> (8 * q)) & 255) - ((b >>> (8 * q)) & 255)));
            }
        assertTrue(worst < 40, "pior erro por canal " + worst);
        // texel opaco continua opaco
        assertEquals(255, texel(r.blob, 100, 100) >>> 24);
    }

    @Test
    void texturesArePremultipliedLikeAndroid() {
        // Skia SkMulDiv255Round
        assertEquals(0, TextureEncoder.mulDiv255Round(200, 0));
        assertEquals(255, TextureEncoder.mulDiv255Round(255, 255));
        assertEquals(100, TextureEncoder.mulDiv255Round(200, 128));   // 200*128/255 = 100,39
        assertEquals(64, TextureEncoder.mulDiv255Round(128, 128));    // 64,25
        for (int c = 0; c < 256; c++)
            for (int a = 0; a < 256; a++)
                assertEquals(Math.round(c * a / 255.0), TextureEncoder.mulDiv255Round(c, a), c + "*" + a);
        // transparente colorido -> RGB 0; semi-transparente -> RGB * a
        byte[] rgba = {(byte) 255, (byte) 200, 50, 0, (byte) 200, 100, 10, (byte) 128, 1, 2, 3, (byte) 255, 0, 0, 0, 0};
        TextureEncoder.Result r = TextureEncoder.encode(4, 1, rgba);
        assertEquals(0, texel(r.blob, 0, 0));
        assertEquals(0x80 << 24 | 5 << 16 | 50 << 8 | 100, texel(r.blob, 1, 0));
        assertEquals(0xFF << 24 | 3 << 16 | 2 << 8 | 1, texel(r.blob, 2, 0));
        // pixels transparentes coloridos diferentes viram a mesma cor (0) -> menos cores na paleta
        assertEquals(3, r.colors);
    }

    @Test
    void largeImagesAreBoxDownscaledTo512() {
        int w = 1030, h = 40;
        byte[] rgba = new byte[w * h * 4];
        for (int i = 0; i < w * h; i++) { rgba[i * 4] = (byte) (i % w); rgba[i * 4 + 3] = (byte) 255; }
        TextureEncoder.Result r = TextureEncoder.encode(w, h, rgba);
        assertEquals(512, r.sw);
        assertEquals(40, r.sh);
        assertEquals(1030, r.w);
        // pixel 0 do resultado = media dos pixels 0..1 da origem (1030/512 -> caixas de 2 ou 3)
        int[] down = TextureEncoder.downscale(w, h, rgba, 512, 40);
        assertEquals(down[0], texel(r.blob, 0, 0));
        assertEquals(down[511], texel(r.blob, 511, 0));
    }

    // ---------- Audio ----------

    @Test
    void oggDecodesToPcmWav() throws Exception {
        byte[] wav = AudioConverter.oggToWav(resource("se_00.ogg"));
        AudioConverter.WavInfo wi = AudioConverter.wavInfo(wav);
        assertNotNull(wi);
        assertEquals(1, wi.format);
        assertEquals(1, wi.channels);
        assertEquals(22050, wi.rate);
        assertEquals(16, wi.bits);
        assertEquals(44, wi.dataOffset);
        int samples = wi.dataSize / 2;
        assertTrue(samples > 22050 * 0.45 && samples < 22050 * 0.6, "duracao ~0,5 s: " + samples);
        int peak = 0;
        for (int i = 0; i < samples; i++) peak = Math.max(peak, Math.abs((short) PacCodec.u16(wav, 44 + i * 2)));
        assertTrue(peak > 3000, "sinal audivel, pico " + peak);

        AudioConverter.WavInfo st = AudioConverter.wavInfo(AudioConverter.oggToWav(resource("se_stereo.ogg")));
        assertEquals(2, st.channels);
        assertEquals(44100, st.rate);
    }

    // ---------- Pac / pasta de pack ----------

    static byte[] samplePac() throws Exception { return samplePac(true); }

    static byte[] samplePac(boolean withSpr) throws Exception {
        List<PacCodec.Entry> es = new ArrayList<>();
        es.add(new PacCodec.Entry(PacCodec.TYPE_PNG, png(image(30, 20, 8, 1), false)));
        es.add(new PacCodec.Entry(PacCodec.TYPE_PNG, png(image(64, 64, 5000, 2), false)));
        es.add(new PacCodec.Entry(PacCodec.TYPE_WAV, AudioConverter.pcm16ToWav(new byte[200], 22050, 1)));
        List<PacCodec.Entry> spr = List.of(
                new PacCodec.Entry(PacCodec.TYPE_PNG, png(image(16, 16, 3, 3), false)),
                new PacCodec.Entry(PacCodec.TYPE_BIN, new byte[]{1, 0, 0, 0}));
        if (withSpr) es.add(new PacCodec.Entry(PacCodec.TYPE_SPR, PacCodec.write(spr)));
        es.add(new PacCodec.Entry(PacCodec.TYPE_WEB, new byte[4]));
        return PacCodec.write(es);
    }

    @Test
    void pacConversionKeepsContainerAndReplacesImages() throws Exception {
        Report rep = new Report();
        byte[] out = new PacConverter(rep).convert("t", samplePac());
        List<PacCodec.Entry> es = PacCodec.read(out);
        assertEquals(5, es.size(), "web mantido (indices intactos)");
        assertEquals(PacCodec.TYPE_WEB, es.get(4).type);
        assertEquals(PacCodec.TYPE_PTX, es.get(0).type);
        assertEquals(TextureEncoder.FMT_CLUT4, es.get(0).data[16]);
        assertEquals(TextureEncoder.FMT_CLUT8, es.get(1).data[16]);   // 5000 cores: quantizada (padrao)
        assertEquals(PacCodec.TYPE_WAV, es.get(2).type);
        List<PacCodec.Entry> spr = PacCodec.read(es.get(3).data);
        assertEquals(PacCodec.TYPE_PTX, spr.get(0).type);
        assertArrayEquals(new byte[]{1, 0, 0, 0}, spr.get(1).data);
        assertTrue(rep.render().contains("1 entradas 'web' mantidas"), rep.render());
        assertFalse(rep.hasErrors());
    }

    @Test
    void unknownTypesAreKeptByteIdenticalAndIndicesUnchanged() throws Exception {
        // como os .pac do mod: png, cnv, plt (texto), e PNGs com tipo vazio
        byte[] plt = "1\r\ncommon".getBytes(java.nio.charset.StandardCharsets.US_ASCII);
        byte[] extraPng = png(image(8, 8, 3, 9), false);
        List<PacCodec.Entry> in = List.of(
                new PacCodec.Entry(PacCodec.TYPE_PNG, png(image(16, 16, 4, 1), false), 11235094),
                new PacCodec.Entry(PacCodec.TYPE_CNV, new byte[]{1, 2, 3}, 2405506),
                new PacCodec.Entry(0x706C7400, plt, 9761276),
                new PacCodec.Entry(0, extraPng, 3359544));
        Report rep = new Report();
        List<PacCodec.Entry> out = PacCodec.read(new PacConverter(rep).convert("m", PacCodec.write(in)));
        assertEquals(4, out.size());
        assertEquals(PacCodec.TYPE_PTX, out.get(0).type);
        assertEquals(11235094, out.get(0).reserved);          // campo reservado preservado
        for (int i = 1; i < 4; i++) {
            assertEquals(in.get(i).type, out.get(i).type);
            assertArrayEquals(in.get(i).data, out.get(i).data);
            assertEquals(in.get(i).reserved, out.get(i).reserved);
        }
        String r = rep.render();
        assertTrue(r.contains("'plt' mantidas") && r.contains("'(vazio)' mantidas"), r);
    }

    @Test
    void extractedPackFolderConvertsLikeThePac(@TempDir Path tmp) throws Exception {
        // sem spr: o bin de sprite sintetico nao segue o formato real que o SprExtractor espera
        byte[] pac = samplePac(false);
        // sem Extras: a pasta extraida e o .pac devem gerar o mesmo resultado
        List<PacCodec.Entry> noWeb = new ArrayList<>(PacCodec.read(pac));
        noWeb.removeIf(e -> e.type == PacCodec.TYPE_WEB);
        pac = PacCodec.write(noWeb);
        File assets = tmp.resolve("assets").toFile();
        assertTrue(assets.mkdirs());
        Files.write(new File(assets, "test.pac").toPath(), pac);
        PacExtractor.extract(assets.getAbsolutePath(), "test.pac");
        assertTrue(new File(assets, "test").isDirectory(), "PacExtractor criou a pasta");

        File outA = tmp.resolve("a").toFile(), outB = tmp.resolve("b").toFile();
        PspConverter ca = new PspConverter(outA);
        assertTrue(outA.mkdirs());
        ca.convertPacFile(new File(assets, "test.pac"));
        PspConverter cb = new PspConverter(outB);
        assertTrue(outB.mkdirs());
        cb.convertPackFolder(new File(assets, "test"));
        assertFalse(cb.report().hasErrors(), cb.report().render());

        byte[] a = Files.readAllBytes(new File(outA, "test.pac").toPath());
        byte[] b = Files.readAllBytes(new File(outB, "test.pac").toPath());
        assertArrayEquals(a, b, "pasta extraida e .pac geram o mesmo .pac PSP");
    }
}
