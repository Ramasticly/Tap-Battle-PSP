#!/usr/bin/env python3
"""Testes do conversor Python.

    python3 tools/converter_py/test_tb_converter.py [caminho do tb-converter.jar]

1. Decodificador PNG proprio x Pillow nos tipos em que os dois concordam (8 bits, paleta, cinza,
   entrelacado, tRNS).
2. Equivalencia com o conversor Java: um .pac sintetico com PNGs de todos os tipos (inclusive
   16 bits e 1/2/4 bits), spr aninhado, wav e tipos desconhecidos; com --tex 8888 a saida tem que
   ser IDENTICA byte a byte. Precisa do Java e do jar (pula se nao houver).
3. Quantizacao: <= 256 cores, PSNR razoavel num degrade, cor transparente exata.
"""
import io
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tb_converter as T  # noqa: E402

fails = 0


def check(cond, msg):
    global fails
    if not cond:
        fails += 1
        print("FALHOU:", msg)


def png_raw(w, h, ctype, depth, rows, plte=None, trns=None, interlace=False):
    """PNG feito a mao (filtros variados) para cobrir o que o Pillow nao gera (ex.: 2 bits)."""
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    ihdr = struct.pack(">IIBBBBB", w, h, depth, ctype, 0, 0, 1 if interlace else 0)
    out = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr)
    if plte:
        out += chunk(b"PLTE", plte)
    if trns:
        out += chunk(b"tRNS", trns)
    return out + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")


def pil_png(img, **kw):
    b = io.BytesIO()
    img.save(b, "PNG", **kw)
    return b.getvalue()


def gen_images():
    from PIL import Image
    rng = np.random.default_rng(7)
    imgs = []
    # RGBA com borda transparente (recorte) e muitas cores
    a = np.zeros((40, 50, 4), np.uint8)
    a[5:30, 8:44] = rng.integers(0, 256, (25, 36, 4), dtype=np.uint8)
    a[5:30, 8:44, 3] |= 1
    imgs.append(("rgba_recorte", pil_png(Image.fromarray(a, "RGBA"))))
    imgs.append(("rgba_adam7", _adam7(rng.integers(0, 256, (11, 14, 4), dtype=np.uint8))))
    # RGB, L, LA, P com tRNS
    imgs.append(("rgb", pil_png(Image.fromarray(rng.integers(0, 256, (17, 23, 3), dtype=np.uint8), "RGB"))))
    imgs.append(("cinza", pil_png(Image.fromarray(rng.integers(0, 256, (16, 16), dtype=np.uint8), "L"))))
    imgs.append(("cinza_alfa", pil_png(Image.fromarray(rng.integers(0, 256, (9, 31, 2), dtype=np.uint8), "LA"))))
    p = Image.fromarray(rng.integers(0, 12, (20, 20), dtype=np.uint8), "P")
    p.putpalette(list(rng.integers(0, 256, 36, dtype=np.uint8)))
    imgs.append(("paleta_trns", pil_png(p, transparency=bytes([0, 128, 255]))))
    # feitos a mao: 2 bits cinza, 4 bits paleta, 16 bits RGBA, entrelacado RGB, filtros 1..4
    w, h = 13, 7
    rows = b"".join(bytes([y % 5]) + bytes(rng.integers(0, 256, (w * 2 + 7) // 8, dtype=np.uint8)) for y in range(h))
    imgs.append(("cinza_2bits", png_raw(w, h, 0, 2, bytes([0]) * 0 + _filter0(rows, h, (w * 2 + 7) // 8))))
    rows4 = _filter0(bytes(rng.integers(0, 256, h * ((w * 4 + 7) // 8), dtype=np.uint8)), h, (w * 4 + 7) // 8)
    imgs.append(("paleta_4bits", png_raw(w, h, 3, 4, rows4, plte=bytes(rng.integers(0, 256, 48, dtype=np.uint8)), trns=b"\x00\x80")))
    rows16 = _filters(bytes(rng.integers(0, 256, h * w * 8, dtype=np.uint8)), h, w * 8, 8)
    imgs.append(("rgba_16bits", png_raw(w, h, 6, 16, rows16)))
    imgs.append(("rgb_filtros", png_raw(w, h, 2, 8, _filters(bytes(rng.integers(0, 256, h * w * 3, dtype=np.uint8)), h, w * 3, 3))))
    il = Image.fromarray(rng.integers(0, 256, (21, 19, 4), dtype=np.uint8), "RGBA")
    b = io.BytesIO()
    il.save(b, "PNG")
    imgs.append(("grande_reduzida", pil_png(Image.fromarray(rng.integers(0, 256, (20, 600, 4), dtype=np.uint8) | 1, "RGBA"))))
    return imgs


def _adam7(px):
    """PNG RGBA 8 bits entrelacado (Adam7) feito a mao, com filtros variados em cada passo."""
    h, w = px.shape[:2]
    data = b""
    for x0, y0, dx, dy in ((0, 0, 8, 8), (4, 0, 8, 8), (0, 4, 4, 8), (2, 0, 4, 4), (0, 2, 2, 4), (1, 0, 2, 2), (0, 1, 1, 2)):
        sub = px[y0::dy, x0::dx]
        if sub.size == 0:
            continue
        data += _filters(sub.tobytes(), sub.shape[0], sub.shape[1] * 4, 4)
    return png_raw(w, h, 6, 8, data, interlace=True)


def _filter0(raw, h, stride):
    return b"".join(b"\x00" + raw[y * stride:(y + 1) * stride] for y in range(h))


def _filters(raw, h, stride, bpp):
    """Codifica cada linha com o filtro y % 5 (so para gerar bytes validos: o decoder desfaz)."""
    out, prev = b"", bytes(stride)
    for y in range(h):
        cur = raw[y * stride:(y + 1) * stride]
        f = y % 5
        enc = bytearray(stride)
        for i in range(stride):
            a = cur[i - bpp] if i >= bpp else 0
            b = prev[i]
            c = prev[i - bpp] if i >= bpp else 0
            if f == 0:
                p = 0
            elif f == 1:
                p = a
            elif f == 2:
                p = b
            elif f == 3:
                p = (a + b) >> 1
            else:
                pp = a + b - c
                pa, pb, pc = abs(pp - a), abs(pp - b), abs(pp - c)
                p = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
            enc[i] = (cur[i] - p) & 255
        out += bytes([f]) + bytes(enc)
        prev = cur
    return out


def test_decoder_vs_pillow(imgs):
    from PIL import Image
    for name, png in imgs:
        if name in ("cinza_2bits", "rgba_16bits", "paleta_4bits"):
            continue   # o Pillow converte esses de outro jeito; o Java cobre (teste 2)
        w, h, own = T.png_decode_own(png)
        ref = np.asarray(Image.open(io.BytesIO(png)).convert("RGBA"))
        check(own.shape == ref.shape and np.array_equal(own, ref), "decoder x Pillow: " + name)


def test_java_equivalence(imgs, jar):
    if not jar or not os.path.isfile(jar) or not shutil.which("java"):
        print("(pulado: sem java ou sem jar) equivalencia com o conversor Java")
        return
    entries = [[T.TYPE_PNG, png, i] for i, (_, png) in enumerate(imgs)]
    entries.append([T.TYPE_SPR, T.pac_write([[T.TYPE_PNG, imgs[0][1], 0], [T.TYPE_BIN, b"\x01\x02", 0]]), 77])
    entries.append([T.TYPE_WAV, b"RIFF" + struct.pack("<i", 40) + b"WAVEfmt " + struct.pack("<iHHiiHH", 16, 1, 1, 22050, 44100, 2, 16) + b"data" + struct.pack("<i", 4) + b"\0\0\0\0", 0])
    entries.append([b"plt\0", b"1\r\ncommon", 3])
    entries.append([b"\0\0\0\0", b"qualquer", 0])
    entries.append([T.TYPE_PNG, b"nao e png", 0])
    src = T.pac_write(entries)
    d = tempfile.mkdtemp()
    try:
        pac = os.path.join(d, "sint.pac")
        open(pac, "wb").write(src)
        jo, po = os.path.join(d, "java"), os.path.join(d, "py")
        subprocess.run(["java", "-jar", jar, "--pac", pac, "--out", jo, "--tex", "8888"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for pil in (True, False):
            saved = T.PILImage
            if not pil:
                T.PILImage = None
            T.main(["--pac", pac, po, "--tex", "8888"])
            T.PILImage = saved
            a, b = open(os.path.join(jo, "sint.pac"), "rb").read(), open(os.path.join(po, "sint.pac"), "rb").read()
            if a != b:
                ea, eb = T.pac_read(a), T.pac_read(b)
                bad = [i for i in range(min(len(ea), len(eb))) if ea[i][1] != eb[i][1]]
                names = [imgs[i][0] if i < len(imgs) else str(i) for i in bad]
                check(False, "saida difere do Java (Pillow=%s) nas entradas %s" % (pil, names))
            else:
                print("ok: identico ao Java (Pillow=%s), %d entradas" % (pil, len(entries)))
    finally:
        shutil.rmtree(d)


def test_quantize():
    w = h = 128
    x, y = np.meshgrid(np.arange(w), np.arange(h))
    rgba = np.stack([x * 2, y * 2, (x + y) & 255, np.where(x < 8, x * 32, 255)], -1).astype(np.uint8)
    r = T.encode(w, h, rgba, True)
    check(r.fmt == T.FMT_CLUT8 and not r.lossless(), "degrade vira CLUT8 quantizado")
    check(r.psnr > 32, "PSNR %.1f > 32" % r.psnr)
    check(r.colors <= 256, "<= 256 cores")
    clut_off, colors = struct.unpack_from("<ii", r.blob, 24)
    pal = struct.unpack_from("<%dI" % colors, r.blob, clut_off)
    check(pal[0] == 0, "cor 0 transparente exata no indice 0")


def test_interactive_and_guard():
    import builtins
    d = tempfile.mkdtemp()
    try:
        src = os.path.join(d, "TapBattle", "assets", "assets")
        os.makedirs(src)
        a = np.full((8, 8, 4), 200, np.uint8)
        T.pac_write  # noqa
        open(os.path.join(src, "x.pac"), "wb").write(T.pac_write([[T.TYPE_PNG, pil_png(__import__("PIL.Image", fromlist=["Image"]).fromarray(a, "RGBA")), 0]]))
        answers = iter(["/nao/existe", " '" + src + "' ", "", "9", "2", "", "s"])
        saved = builtins.input
        builtins.input = lambda prompt="": next(answers)
        try:
            code = T.main([])
        finally:
            builtins.input = saved
        dest = os.path.dirname(src)
        check(code == 0, "interativo termina com 0")
        check(os.path.isfile(os.path.join(dest, "x.pac")), "interativo: destino padrao = pasta de cima de assets/assets")
        check(T.pac_read(open(os.path.join(dest, "x.pac"), "rb").read())[0][0] == T.TYPE_PTX, "interativo converteu")
        before = open(os.path.join(src, "x.pac"), "rb").read()
        check(T.main([src, src + "/"]) == 2, "mesma pasta -> codigo 2")
        check(open(os.path.join(src, "x.pac"), "rb").read() == before, "mesma pasta: original intacto")
    finally:
        shutil.rmtree(d)


if __name__ == "__main__":
    jar = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "..", "converter", "target", "tb-converter.jar")
    imgs = gen_images()
    test_decoder_vs_pillow(imgs)
    test_java_equivalence(imgs, jar)
    test_quantize()
    test_interactive_and_guard()
    print("%d falha(s)" % fails if fails else "OK: todos os testes do conversor Python passaram")
    sys.exit(1 if fails else 0)
