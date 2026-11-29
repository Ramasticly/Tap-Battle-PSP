#!/usr/bin/env python3
"""Conversor de assets Tap Battle -> port PSP/PC, em Python (para rodar no celular com Termux).

Mesmo resultado do conversor Java (tools/converter): .pac com png -> ptx (PTX1/PTX2, recorte das
bordas transparentes, CLUT4/CLUT8 exatas ou CLUT8 quantizado), o resto dos .pac byte a byte.

Uso:
    python tb_converter.py          (sem nada: o script pergunta as pastas e as opcoes)
  ou, direto na linha de comando (os colchetes sao opcionais, nao se digitam):
    python tb_converter.py <pasta assets do APK> <pasta destino> [--tex clut8|8888] [--report r.txt]
    python tb_converter.py --pac arquivo.pac <pasta destino>

Requisitos: Python 3.8+ e numpy. Opcionais: Pillow (PNG mais rapido) e ffmpeg (efeitos se_NN.ogg
viram WAV como no Java; sem ffmpeg o .ogg e copiado e o jogo decodifica sozinho ao carregar).
Termux:  pkg install python python-numpy python-pillow ffmpeg

Diferencas para o Java:
  - pastas de pack extraidas pelo Compiler nao sao compiladas (use o .pac, ou o conversor Java);
  - a quantizacao CLUT8 pode escolher cores um pouco diferentes (mesmo algoritmo, outra ordem de
    percurso); o resto (8888, paletas exatas, recorte, containers) sai identico byte a byte.
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys
import zlib

try:
    import numpy as np
except ImportError:
    sys.exit("Falta o numpy. No Termux: pkg install python-numpy   (no PC: pip install numpy)")

try:
    from PIL import Image as PILImage
except ImportError:
    PILImage = None

MAX = 512
FMT_8888, FMT_CLUT8, FMT_CLUT4 = 0, 1, 2
HEADER, HEADER2 = 32, 40
PSNR_WARN = 32.0

TYPE_PNG = b"png\0"
TYPE_ACT, TYPE_BIN, TYPE_CNV, TYPE_DAC = b"act\0", b"bin\0", b"cnv\0", b"dac\0"
TYPE_SPR, TYPE_WAV, TYPE_PTX = b"spr\0", b"wav\0", b"ptx\0"


# ----------------------------------------------------------------------------- relatorio

class Report:
    def __init__(self):
        self.lines, self.warnings, self.errors = [], [], []
        self.counts, self.formats, self.kept = {}, {}, {}
        self.bytes_in = self.bytes_out = 0
        self.tex_in = self.tex_out = 0
        self.quantized, self.psnr_sum, self.psnr_min = 0, 0.0, float("inf")

    def count(self, what):
        self.counts[what] = self.counts.get(what, 0) + 1

    def keep(self, t):
        self.kept[t] = self.kept.get(t, 0) + 1

    def file(self, name, a, b):
        self.bytes_in += a
        self.bytes_out += b
        self.lines.append("%-28s %9d -> %9d bytes" % (name, a, b))

    def texture(self, label, r):
        self.count("textura")
        f = {FMT_8888: "8888", FMT_CLUT8: "CLUT8", FMT_CLUT4: "CLUT4"}[r.fmt]
        self.formats[f] = self.formats.get(f, 0) + 1
        if r.reduced():
            self.warnings.append(label + ": " + r.describe())
        self.tex_in += r.w * r.h * 4
        self.tex_out += len(r.blob)
        if not r.lossless():
            self.quantized += 1
            self.psnr_sum += r.psnr
            self.psnr_min = min(self.psnr_min, r.psnr)
            if r.psnr < PSNR_WARN:
                self.warnings.append(label + ": quantizacao com perda visivel provavel (" + r.describe() + ")")

    def render(self):
        def m(d):
            return "{" + ", ".join("%s=%d" % (k, d[k]) for k in sorted(d)) + "}"
        s = ["== Conversao Tap Battle -> PSP (Python) =="] + self.lines
        s.append("Total: %d -> %d bytes" % (self.bytes_in, self.bytes_out))
        if self.counts:
            s.append("Entradas: " + m(self.counts))
        if self.formats:
            s.append("Formatos de textura: " + m(self.formats))
        if self.tex_in:
            s.append("Memoria de textura: %d KB (RGBA sem recorte seria %d KB)" % (self.tex_out // 1024, self.tex_in // 1024))
        if self.quantized:
            s.append("Quantizadas: %d textura(s), PSNR medio %.1f dB, minimo %.1f dB"
                     % (self.quantized, self.psnr_sum / self.quantized, self.psnr_min))
        w = list(self.warnings) + ["%d entradas '%s' mantidas sem conversao (o jogo ignora este tipo)" % (n, k)
                                   for k, n in sorted(self.kept.items())]
        s.append("Avisos: %d" % len(w))
        s += ["  AVISO " + x for x in w]
        s.append("Erros: %d" % len(self.errors))
        s += ["  ERRO " + x for x in self.errors]
        return "\n".join(s) + "\n"


# ----------------------------------------------------------------------------- PAC

def pac_read(src):
    if len(src) < 2:
        raise ValueError("pac menor que o cabecalho")
    count = src[0] | src[1] << 8
    base = 2 + count * 16
    if base > len(src):
        raise ValueError("tabela do pac maior que o arquivo")
    out = []
    for i in range(count):
        off, size = struct.unpack_from("<ii", src, 2 + i * 16)
        typ = bytes(src[2 + i * 16 + 8:2 + i * 16 + 12])
        reserved = struct.unpack_from("<i", src, 2 + i * 16 + 12)[0]
        start = base + off
        if off < 0 or size < 0 or start + size > len(src):
            raise ValueError("entrada %d (%s) fora do arquivo" % (i, type_name(typ)))
        out.append([typ, bytes(src[start:start + size]), reserved])
    return out


def pac_write(entries):
    if len(entries) > 0xFFFF:
        raise ValueError("pac com mais de 65535 entradas")
    head = bytearray(struct.pack("<H", len(entries)))
    off = 0
    for typ, data, res in entries:
        head += struct.pack("<ii", off, len(data)) + typ + struct.pack("<i", res)
        off += len(data)
    return bytes(head) + b"".join(e[1] for e in entries)


def type_name(t):
    return t.rstrip(b"\0").decode("latin-1")


# ----------------------------------------------------------------------------- PNG

def _paeth_row(cur, prev, bpp):
    n = len(cur)
    for i in range(n):
        a = cur[i - bpp] if i >= bpp else 0
        b = prev[i]
        c = prev[i - bpp] if i >= bpp else 0
        p = a + b - c
        pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
        cur[i] = (cur[i] + (a if pa <= pb and pa <= pc else (b if pb <= pc else c))) & 255


def _avg_row(cur, prev, bpp):
    for i in range(len(cur)):
        left = cur[i - bpp] if i >= bpp else 0
        cur[i] = (cur[i] + ((left + prev[i]) >> 1)) & 255


def png_decode_own(b):
    """Igual ao PngDecoder.java / stb_image: sem gamma, 16 bits -> byte alto, todos os tipos."""
    if b[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("nao e PNG")
    p, w, h, depth, ctype, interlace = 8, 0, 0, 0, 0, 0
    plte = trns = None
    idat = bytearray()
    while p + 8 <= len(b):
        ln = struct.unpack_from(">i", b, p)[0]
        typ = b[p + 4:p + 8]
        d = p + 8
        if ln < 0 or d + ln > len(b):
            raise ValueError("chunk truncado")
        if typ == b"IHDR":
            w, h = struct.unpack_from(">ii", b, d)
            depth, ctype, interlace = b[d + 8], b[d + 9], b[d + 12]
        elif typ == b"PLTE":
            plte = b[d:d + ln]
        elif typ == b"tRNS":
            trns = b[d:d + ln]
        elif typ == b"IDAT":
            idat += b[d:d + ln]
        p = d + ln + 4
        if typ == b"IEND":
            break
    if w <= 0 or h <= 0:
        raise ValueError("IHDR invalido")
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(ctype)
    if channels is None:
        raise ValueError("tipo de cor PNG invalido: %d" % ctype)
    raw = zlib.decompressobj().decompress(bytes(idat))
    out = np.zeros((h, w, 4), np.uint8)

    def to8(v):
        if depth == 16:
            return v >> 8
        if depth == 8 or ctype == 3:
            return v
        return v * (255 // ((1 << depth) - 1))

    def do_pass(off, x0, y0, dx, dy, pw, ph):
        bpp = max(1, channels * depth // 8)
        stride = (pw * channels * depth + 7) // 8
        prev = bytearray(stride)
        rows = []
        for _ in range(ph):
            if off + 1 + stride > len(raw):
                raise ValueError("dados PNG truncados")
            f = raw[off]
            cur = bytearray(raw[off + 1:off + 1 + stride])
            off += 1 + stride
            if f == 1:
                a = np.frombuffer(bytes(cur), np.uint8).astype(np.uint32)
                pad = (-len(a)) % bpp
                a = np.concatenate([a, np.zeros(pad, np.uint32)]).reshape(-1, bpp)
                cur = bytearray((np.cumsum(a, axis=0) & 255).astype(np.uint8).reshape(-1)[:stride].tobytes())
            elif f == 2:
                cur = bytearray(((np.frombuffer(bytes(cur), np.uint8).astype(np.uint16)
                                  + np.frombuffer(bytes(prev), np.uint8)) & 255).astype(np.uint8).tobytes())
            elif f == 3:
                _avg_row(cur, prev, bpp)
            elif f == 4:
                _paeth_row(cur, prev, bpp)
            elif f != 0:
                raise ValueError("filtro PNG invalido: %d" % f)
            rows.append(bytes(cur))
            prev = cur
        # amostras -> valores
        data = np.frombuffer(b"".join(rows), np.uint8).reshape(ph, stride) if ph else np.zeros((0, stride), np.uint8)
        if depth == 8:
            s = data[:, :pw * channels].astype(np.int32).reshape(ph, pw, channels)
        elif depth == 16:
            d16 = data[:, :pw * channels * 2].astype(np.int32).reshape(ph, pw * channels, 2)
            s = (d16[:, :, 0] << 8 | d16[:, :, 1]).reshape(ph, pw, channels)
        else:
            bits = np.unpackbits(data, axis=1)[:, :pw * channels * depth].reshape(ph, pw * channels, depth)
            weights = (1 << np.arange(depth - 1, -1, -1)).astype(np.int32)
            s = (bits.astype(np.int32) * weights).sum(axis=2).reshape(ph, pw, channels)
        rgba = np.zeros((ph, pw, 4), np.int32)
        rgba[..., 3] = 255
        if ctype == 3:
            idx = s[..., 0]
            pal = np.zeros((256, 3), np.int32)
            if plte:
                pl = np.frombuffer(plte, np.uint8).astype(np.int32)
                n = len(pl) // 3
                pal[:n] = pl[:n * 3].reshape(n, 3)
                ok = idx * 3 + 2 < len(plte)
            else:
                ok = np.zeros_like(idx, bool)
            rgba[..., :3] = np.where(ok[..., None], pal[np.clip(idx, 0, 255)], 0)
            if trns:
                ta = np.full(256, 255, np.int32)
                ta[:len(trns)] = np.frombuffer(trns, np.uint8)
                rgba[..., 3] = np.where(idx < len(trns), ta[np.clip(idx, 0, 255)], 255)
        elif ctype == 0:
            v = s[..., 0]
            rgba[..., 0] = rgba[..., 1] = rgba[..., 2] = to8(v)
            if trns and len(trns) >= 2:
                rgba[..., 3] = np.where(v == (trns[0] << 8 | trns[1]), 0, 255)
        elif ctype == 4:
            g = to8(s[..., 0])
            rgba[..., 0] = rgba[..., 1] = rgba[..., 2] = g
            rgba[..., 3] = to8(s[..., 1])
        elif ctype == 2:
            for k in range(3):
                rgba[..., k] = to8(s[..., k])
            if trns and len(trns) >= 6:
                t = [(trns[0] << 8 | trns[1]), (trns[2] << 8 | trns[3]), (trns[4] << 8 | trns[5])]
                m = (s[..., 0] == t[0]) & (s[..., 1] == t[1]) & (s[..., 2] == t[2])
                rgba[..., 3] = np.where(m, 0, 255)
        else:
            for k in range(4):
                rgba[..., k] = to8(s[..., k])
        out[y0::dy, x0::dx][:ph, :pw] = rgba.astype(np.uint8)
        return off

    if interlace == 0:
        do_pass(0, 0, 0, 1, 1, w, h)
    else:
        off = 0
        for x0, y0, dx, dy in ((0, 0, 8, 8), (4, 0, 8, 8), (0, 4, 4, 8), (2, 0, 4, 4), (0, 2, 2, 4), (1, 0, 2, 2), (0, 1, 1, 2)):
            pw, ph = (w - x0 + dx - 1) // dx, (h - y0 + dy - 1) // dy
            if pw <= 0 or ph <= 0:
                continue
            off = do_pass(off, x0, y0, dx, dy, pw, ph)
    return w, h, out


def png_decode(b):
    """PNG -> (w, h, array h x w x 4 RGBA). Usa o Pillow nos casos em que ele da o mesmo resultado."""
    if PILImage is not None and b[:8] == b"\x89PNG\r\n\x1a\n" and len(b) > 26:
        depth, ctype = b[24], b[25]
        if depth == 8 and ctype in (2, 6):   # RGB/RGBA 8 bits: sem ambiguidade (o caso do jogo)
            import io
            im = PILImage.open(io.BytesIO(b))
            has_trns = b"tRNS" in b[:b.find(b"IDAT") if b.find(b"IDAT") > 0 else len(b)]
            if not has_trns:
                im = im.convert("RGBA")
                return im.width, im.height, np.asarray(im, np.uint8).copy()
    return png_decode_own(b)


# ----------------------------------------------------------------------------- textura

class TexResult:
    def __init__(self, blob, w, h, sw, sh, pw, ph, fmt, colors, cx, cy, cw, ch, psnr):
        self.blob, self.w, self.h, self.sw, self.sh, self.pw, self.ph = blob, w, h, sw, sh, pw, ph
        self.fmt, self.colors, self.cx, self.cy, self.cw, self.ch, self.psnr = fmt, colors, cx, cy, cw, ch, psnr

    def cropped(self):
        return self.cx != 0 or self.cy != 0 or self.cw != self.w or self.ch != self.h

    def reduced(self):
        return self.sw != self.cw or self.sh != self.ch

    def lossless(self):
        return self.psnr == float("inf")

    def describe(self):
        f = {FMT_8888: "8888", FMT_CLUT8: "CLUT8", FMT_CLUT4: "CLUT4"}[self.fmt]
        s = "%dx%d %s" % (self.w, self.h, f) + (" (%d cores)" % self.colors if self.colors > 0 else "")
        if self.cropped():
            s += " recorte %dx%d+%d+%d" % (self.cw, self.ch, self.cx, self.cy)
        if self.reduced():
            s += " reduzida para %dx%d" % (self.sw, self.sh)
        if not self.lossless():
            s += " quantizada %.1f dB" % self.psnr
        return s


def pow2(v):
    p = 1
    while p < v:
        p <<= 1
    return p


def premultiply(rgba):
    """SkMulDiv255Round do Skia (Bitmap premultiplicado do Android), como no Java."""
    a = rgba[..., 3:4].astype(np.int32)
    t = rgba[..., :3].astype(np.int32) * a + 128
    rgb = (t + (t >> 8)) >> 8
    rgb = np.where(a == 255, rgba[..., :3], rgb)
    return np.concatenate([rgb, a], axis=-1).astype(np.int64)


def downscale(rgba, sw, sh):
    """Media de caixa inteira (igual ao Java/gfx_common.c). rgba: h x w x 4 inteiro. Retorna ABGR."""
    h, w = rgba.shape[:2]
    if sw == w and sh == h:
        a = rgba
    else:
        S = np.zeros((h + 1, w + 1, 4), np.int64)
        S[1:, 1:] = rgba.cumsum(0).cumsum(1)
        ys = np.arange(sh + 1, dtype=np.int64) * h // sh
        xs = np.arange(sw + 1, dtype=np.int64) * w // sw
        y0, y1 = ys[:-1], ys[1:].copy()
        x0, x1 = xs[:-1], xs[1:].copy()
        y1 = np.where(y1 <= y0, y0 + 1, y1)
        x1 = np.where(x1 <= x0, x0 + 1, x1)
        tot = (S[y1][:, x1] - S[y0][:, x1] - S[y1][:, x0] + S[y0][:, x0])
        n = ((y1 - y0)[:, None] * (x1 - x0)[None, :])[..., None]
        a = tot // n
    a = a.astype(np.uint32)
    return (a[..., 3] << 24 | a[..., 2] << 16 | a[..., 1] << 8 | a[..., 0]).astype(np.uint32)


def crop_box(rgba):
    alpha = rgba[..., 3] != 0
    h, w = alpha.shape
    rows, cols = np.where(alpha.any(1))[0], np.where(alpha.any(0))[0]
    if len(rows) == 0:
        return 0, 0, 1, 1
    x0, x1, y0, y1 = max(0, cols[0] - 1), min(w - 1, cols[-1] + 1), max(0, rows[0] - 1), min(h - 1, rows[-1] + 1)
    return int(x0), int(y0), int(x1 - x0 + 1), int(y1 - y0 + 1)


def swizzle(linear, row_bytes, height):
    a = linear.reshape(height // 8, 8, row_bytes // 16, 16).transpose(0, 2, 1, 3)
    return a.reshape(-1)


# ---- quantizacao (median-cut + k-means, sem dithering), como Quantizer.java

ITER = 6
TRAIN_MAX = 16384


def _channels(c):
    c = c.astype(np.int64)
    return np.stack([c & 255, (c >> 8) & 255, (c >> 16) & 255, (c >> 24) & 255], axis=1)


def _median_cut(cols4, cnt, slots):
    order = np.arange(len(cols4))
    boxes = [(0, len(cols4))]

    def score(b):
        s, e = b
        if e - s < 2:
            return 0.0, 0
        sub = cols4[order[s:e]]
        rng = sub.max(0) - sub.min(0)
        w = cnt[order[s:e]].sum()
        q = int(np.argmax(rng))           # o primeiro canal de maior amplitude, como o Java
        return float(rng[q]) * np.sqrt(w), q

    scores = [score(boxes[0])]
    while len(boxes) < slots:
        bi = max(range(len(boxes)), key=lambda i: (scores[i][0], -i))
        if scores[bi][0] <= 0:
            break
        s, e = boxes[bi]
        q = scores[bi][1]
        idx = order[s:e]
        idx = idx[np.argsort(cols4[idx, q], kind="stable")]
        order[s:e] = idx
        c = np.cumsum(cnt[idx])
        total = c[-1]
        k = int(np.searchsorted(c * 2, total))  # primeiro j com acc*2 >= total
        cut = s + k + 1
        if cut >= e:
            cut = e - 1
        if cut <= s:
            cut = s + 1
        boxes[bi] = (s, cut)
        boxes.append((cut, e))
        scores[bi] = score(boxes[bi])
        scores.append(score(boxes[-1]))
    cent = np.zeros((len(boxes), 4))
    for i, (s, e) in enumerate(boxes):
        sub = order[s:e]
        w = cnt[sub].astype(np.float64)
        cent[i] = (cols4[sub] * w[:, None]).sum(0) / max(1.0, w.sum())
    return cent


def _nearest(points, cent, chunk=4096):
    out = np.empty(len(points), np.int64)
    c2 = (cent ** 2).sum(1)
    for s in range(0, len(points), chunk):
        p = points[s:s + chunk].astype(np.float64)
        d = c2[None, :] - 2 * p @ cent.T
        out[s:s + chunk] = np.argmin(d, axis=1)
    return out


def _kmeans(cols4, cnt, cent):
    w = cnt.astype(np.float64)
    for _ in range(ITER):
        lab = _nearest(cols4, cent)
        sums = np.zeros_like(cent)
        np.add.at(sums, lab, cols4 * w[:, None])
        ws = np.bincount(lab, weights=w, minlength=len(cent))
        nz = ws > 0
        cent[nz] = sums[nz] / ws[nz, None]
    return cent


def quantize(abgr, k=256):
    flat = abgr.reshape(-1)
    nz = flat[flat != 0]
    cols, cnt = np.unique(nz, return_counts=True)
    cols4 = _channels(cols)
    tcols4, tcnt = cols4, cnt
    if len(cols) > TRAIN_MAX:
        key = cols & np.uint32(0xFCFCFCFC)
        ukey, inv = np.unique(key, return_inverse=True)
        sums = np.zeros((len(ukey), 4), np.int64)
        np.add.at(sums, inv, cols4 * cnt[:, None])
        tcnt = np.bincount(inv, weights=cnt, minlength=len(ukey)).astype(np.int64)
        tcols4 = (sums + tcnt[:, None] // 2) // tcnt[:, None]
    cent = _median_cut(tcols4, tcnt, k - 1)
    cent = _kmeans(tcols4.astype(np.float64), tcnt, cent)
    pal = [0]
    seen = {0}
    for c in cent:
        r, g, b, a = [int(max(0, min(255, np.floor(v + 0.5)))) for v in c]
        if a >= 252:
            a = 255
        v = r | g << 8 | b << 16 | a << 24
        if v not in seen:
            seen.add(v)
            pal.append(v)
    pal_arr = np.array(pal, np.uint32)
    pal4 = _channels(pal_arr)
    # cor original -> mais proxima (indice >= 1; empate: menor indice, como o Java)
    lab = _nearest(cols4, pal4[1:].astype(np.float64)) + 1
    index = np.zeros(flat.shape, np.int64)
    pos = np.searchsorted(cols, flat)
    m = flat != 0
    index[m] = lab[pos[m]]
    err = (_channels(flat) - pal4[index]).astype(np.float64)
    mse = (err ** 2).sum() / (len(flat) * 4.0)
    psnr = float("inf") if mse == 0 else 10 * np.log10(255.0 * 255.0 / mse)
    return pal, index.reshape(abgr.shape), psnr


def encode(w, h, rgba, quantize_on=True):
    cx, cy, cw, ch = crop_box(rgba)
    area = rgba[cy:cy + ch, cx:cx + cw]
    sw, sh = min(cw, MAX), min(ch, MAX)
    abgr = downscale(premultiply(area), sw, sh)

    # paleta exata, na ordem da primeira aparicao (como o HashMap do Java preenchido em sequencia)
    flat = abgr.reshape(-1)
    u, first = np.unique(flat, return_index=True)
    fits = len(u) <= 256
    pal = {}
    psnr = float("inf")
    index = None
    if fits:
        for v in u[np.argsort(first)]:
            pal[int(v)] = len(pal)
    elif quantize_on:
        qp, index, psnr = quantize(abgr)
        pal = {c: i for i, c in enumerate(qp)}
        fits = True
    fmt = FMT_8888 if not fits else (FMT_CLUT4 if len(pal) <= 16 else FMT_CLUT8)

    min_w = 4 if fmt == FMT_8888 else (16 if fmt == FMT_CLUT8 else 32)
    pw, ph = pow2(max(sw, min_w)), pow2(max(sh, 8))
    padded = pw != sw or ph != sh
    if fmt != FMT_8888 and padded and 0 not in pal:
        if len(pal) == 16 and fmt == FMT_CLUT4:
            fmt, min_w = FMT_CLUT8, 16
            pw = pow2(max(sw, min_w))
        elif len(pal) == 256:
            fmt, min_w = FMT_8888, 4
            pw = pow2(max(sw, min_w))
        if fmt != FMT_8888:
            pal[0] = len(pal)

    bits = 32 if fmt == FMT_8888 else (8 if fmt == FMT_CLUT8 else 4)
    row_bytes = pw * bits // 8
    if fmt == FMT_8888:
        buf = np.zeros((ph, pw), np.uint32)
        buf[:sh, :sw] = abgr
        linear = buf.astype("<u4").view(np.uint8).reshape(ph, row_bytes)
    else:
        pad_index = pal.get(0, 0)
        idx = np.full((ph, pw), pad_index, np.uint8)
        if index is not None:
            idx[:sh, :sw] = index
        else:
            lut_keys = np.array(list(pal.keys()), np.uint32)
            lut_vals = np.array(list(pal.values()), np.uint8)
            o = np.argsort(lut_keys)
            idx[:sh, :sw] = lut_vals[o][np.searchsorted(lut_keys[o], abgr)]
        if fmt == FMT_CLUT8:
            linear = idx
        else:
            linear = (idx[:, 0::2] & 15) | ((idx[:, 1::2] & 15) << 4)   # pixel da esquerda no nibble baixo
            linear = linear.astype(np.uint8)
    pixels = swizzle(np.ascontiguousarray(linear).reshape(-1), row_bytes, ph).tobytes()

    cropped = cx != 0 or cy != 0 or cw != w or ch != h
    header = HEADER2 if cropped else HEADER
    colors = 0 if fmt == FMT_8888 else (256 if fmt == FMT_CLUT8 else 16)
    clut_off = ((header + len(pixels) + 15) & ~15) if colors > 0 else 0
    out = bytearray(b"PTX2" if cropped else b"PTX1")
    out += struct.pack("<6H", w, h, sw, sh, pw, ph)
    out += bytes([fmt, 1]) + struct.pack("<H", 0)
    out += struct.pack("<iii", len(pixels), clut_off, colors)
    if cropped:
        out += struct.pack("<4H", cx, cy, cw, ch)
    out += pixels
    if colors > 0:
        out += b"\0" * (clut_off - len(out))
        table = [0] * colors
        for c, i in pal.items():
            table[i] = c
        out += struct.pack("<%dI" % colors, *table)
    return TexResult(bytes(out), w, h, sw, sh, pw, ph, fmt, 0 if fmt == FMT_8888 else len(pal), cx, cy, cw, ch, psnr)


def encode_png(png, quantize_on=True):
    w, h, rgba = png_decode(png)
    return encode(w, h, rgba, quantize_on)


# ----------------------------------------------------------------------------- audio

def wav_info(b):
    if len(b) < 12 or b[:4] != b"RIFF" or b[8:12] != b"WAVE":
        return None
    info = {"format": 0, "channels": 0, "rate": 0, "bits": 0, "data": -1}
    p = 12
    while p + 8 <= len(b):
        ln = struct.unpack_from("<i", b, p + 4)[0]
        cid = b[p:p + 4]
        if cid == b"fmt " and p + 24 <= len(b):
            info["format"], info["channels"], info["rate"] = struct.unpack_from("<HHi", b, p + 8)
            info["bits"] = struct.unpack_from("<H", b, p + 22)[0]
        elif cid == b"data":
            info["data"] = p + 8
            break
        if ln < 0:
            break
        p += 8 + ln + (ln & 1)
    return info


def vorbis_rate_channels(ogg):
    """Taxa e canais do cabecalho de identificacao Vorbis (\x01vorbis, versao, canais, taxa)."""
    i = ogg.find(b"\x01vorbis")
    if i < 0 or i + 16 > len(ogg):
        raise ValueError("nao e Ogg Vorbis")
    return struct.unpack_from("<I", ogg, i + 12)[0], ogg[i + 11]


def ogg_to_wav_ffmpeg(path):
    """OGG -> WAV PCM16, taxa e canais originais (como o Java). None se nao houver ffmpeg."""
    if not shutil.which("ffmpeg"):
        return None
    rate, ch = vorbis_rate_channels(open(path, "rb").read())
    r = subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-f", "s16le", "-acodec", "pcm_s16le",
                        "-ar", str(rate), "-ac", str(ch), "-"], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if r.returncode != 0:
        raise ValueError(r.stderr.decode("utf-8", "replace").strip() or "ffmpeg falhou")
    pcm = r.stdout
    head = b"RIFF" + struct.pack("<i", 36 + len(pcm)) + b"WAVEfmt " + \
        struct.pack("<iHHiiHH", 16, 1, ch, rate, rate * ch * 2, ch * 2, 16)
    return head + b"data" + struct.pack("<i", len(pcm)) + pcm


# ----------------------------------------------------------------------------- conversao

class Converter:
    def __init__(self, out, quantize_on=True, verbose=False):
        self.out, self.q, self.verbose = out, quantize_on, verbose
        self.report = Report()

    def log(self, s):
        print(s, flush=True)

    def texture(self, label, png):
        try:
            r = encode_png(png, self.q)
            self.report.texture(label, r)
            if self.verbose:
                self.log("  " + label + ": " + r.describe())
            return r.blob
        except Exception as ex:   # como o Java: textura vazia e indice mantido
            self.report.warnings.append("%s: imagem nao decodificou (%s), textura vazia" % (label, ex))
            return b""

    def convert_entries(self, name, entries, inside_spr=False):
        out, img = [], 0
        for i, (typ, data, res) in enumerate(entries):
            where = "%s#%d" % (name, i)
            if typ == TYPE_PNG:
                label = where + (" (spr) " if inside_spr else " ") + "img %d" % img
                img += 1
                out.append([TYPE_PTX, self.texture(label, data), res])
            elif typ == TYPE_SPR:
                try:
                    inner = pac_read(data)
                except ValueError as ex:
                    self.report.warnings.append("%s: spr invalido (%s), copiado sem alteracao" % (where, ex))
                    out.append([typ, data, res])
                    continue
                out.append([TYPE_SPR, pac_write(self.convert_entries(name + "/spr", inner, True)), res])
            elif typ == TYPE_WAV:
                wi = wav_info(data)
                if wi is None:
                    self.report.warnings.append(where + ": wav sem cabecalho RIFF (o jogo toca a partir do byte 44)")
                elif not (wi["format"] == 1 and wi["channels"] == 1 and wi["rate"] == 22050 and wi["bits"] == 16 and wi["data"] == 44):
                    self.report.warnings.append("%s: wav fmt=%d %dch %dHz %dbit dados@%d - o jogo toca como 22050 Hz mono 16 bits a partir do byte 44"
                                                % (where, wi["format"], wi["channels"], wi["rate"], wi["bits"], wi["data"]))
                out.append([typ, data, res])
                self.report.count("wav")
            elif typ in (TYPE_ACT, TYPE_BIN, TYPE_CNV, TYPE_DAC):
                out.append([typ, data, res])
                self.report.count(type_name(typ))
            else:
                out.append([typ, data, res])
                self.report.keep(type_name(typ) or "(vazio)")
        return out

    def convert_pac_file(self, path):
        name = os.path.basename(path)[:-4]
        src = open(path, "rb").read()
        self.log("%s.pac ..." % name)
        try:
            dst = pac_write(self.convert_entries(name, pac_read(src)))
        except ValueError as ex:
            self.report.errors.append("%s.pac: %s" % (name, ex))
            return
        with open(os.path.join(self.out, name + ".pac"), "wb") as f:
            f.write(dst)
        self.report.file(name + ".pac", len(src), len(dst))

    def copy(self, path):
        dst = os.path.join(self.out, os.path.basename(path))
        shutil.copyfile(path, dst)
        self.report.file(os.path.basename(path), os.path.getsize(path), os.path.getsize(dst))

    def convert_dir(self, d):
        if not os.path.isdir(d):
            raise SystemExit("pasta de assets nao encontrada: " + d)
        names = sorted(os.listdir(d), key=lambda n: n.lower())
        for n in names:
            p, low = os.path.join(d, n), n.lower()
            if os.path.isdir(p):
                if n.startswith("#") or os.path.isfile(os.path.join(d, n + ".pac")):
                    continue
                self.report.warnings.append(n + "/: pasta de pack extraida ignorada (o conversor Python nao compila; use o .pac ou o conversor Java)")
            elif low.endswith(".pac"):
                self.convert_pac_file(p)
            elif low.endswith(".ogg"):
                if low.startswith("se_"):
                    try:
                        wav = ogg_to_wav_ffmpeg(p)
                    except ValueError as ex:
                        self.report.errors.append("%s: OGG nao decodificou (%s)" % (n, ex))
                        continue
                    if wav is None:
                        self.copy(p)   # o jogo tambem aceita se_NN.ogg (decodifica ao carregar)
                        self.report.count("se (ogg, sem ffmpeg)")
                    else:
                        on = n[:-4] + ".wav"
                        with open(os.path.join(self.out, on), "wb") as f:
                            f.write(wav)
                        self.report.file(on, os.path.getsize(p), len(wav))
                        self.report.count("se")
                else:
                    self.copy(p)
                    self.report.count("ogg")
            elif low.endswith(".png"):
                src = open(p, "rb").read()
                try:
                    r = encode_png(src, self.q)
                except Exception as ex:
                    self.report.errors.append("%s: imagem nao decodificou (%s)" % (n, ex))
                    continue
                self.report.texture(n, r)
                on = n[:-4] + ".ptx"
                with open(os.path.join(self.out, on), "wb") as f:
                    f.write(r.blob)
                self.report.file(on, len(src), len(r.blob))
            elif low.endswith(".bin"):
                self.copy(p)
            else:
                self.report.warnings.append(n + ": ignorado (tipo nao usado pelo port)")


def same_dir(a, b):
    return os.path.realpath(a) == os.path.realpath(b)


def run(inp, out, quantize_on=True, report=None, verbose=False, pac=None):
    """Converte e grava o relatorio. Retorna o codigo de saida (0 ok, 1 erros, 2 uso)."""
    if inp and same_dir(inp, out):
        print("ERRO: o destino nao pode ser a propria pasta de origem (os originais seriam sobrescritos).")
        print("      Use outra pasta, por exemplo a pasta acima: " + os.path.dirname(os.path.realpath(inp)))
        return 2
    os.makedirs(out, exist_ok=True)
    c = Converter(out, quantize_on, verbose)
    if pac:
        c.convert_pac_file(pac)
    else:
        c.convert_dir(inp)
    text = c.report.render()
    rp = report or os.path.join(out, "relatorio_conversao.txt")
    with open(rp, "w", encoding="utf-8") as f:
        f.write(text)
    print(text[text.find("Total:"):])
    print("Relatorio completo em: " + rp)
    return 1 if c.report.errors else 0


def clean_path(s):
    """Caminho digitado/colado: tira espacos e aspas das pontas, expande ~."""
    s = s.strip().strip('"').strip("'").strip()
    return os.path.expanduser(s) if s else s


def ask(prompt, default=None):
    full = prompt + (" [%s]" % default if default else "") + ": "
    v = input(full).strip()
    return v if v else (default or "")


def default_out(inp):
    r = os.path.realpath(inp)
    parent = os.path.dirname(r)
    # layout assets/assets (originais dentro da pasta do jogo): converte para a pasta de cima
    if os.path.basename(r).lower() == "assets" and os.path.basename(parent).lower() == "assets":
        return parent
    return r.rstrip("/\\") + "_convertido"


def interactive():
    print("== Conversor Tap Battle (assets do APK -> PSP/PC) ==")
    print("Enter aceita o valor entre colchetes. Ctrl+C cancela.\n")
    while True:
        inp = clean_path(ask("Pasta com os assets originais (do APK)"))
        if not inp:
            continue
        if not os.path.isdir(inp):
            print("  pasta nao encontrada: " + inp)
            continue
        if not any(n.lower().endswith(".pac") for n in os.listdir(inp)):
            print("  essa pasta nao tem nenhum arquivo .pac; confira o caminho")
            continue
        break
    while True:
        out = clean_path(ask("Pasta de destino", default_out(inp)))
        if same_dir(inp, out):
            print("  o destino nao pode ser a propria pasta de origem (sobrescreveria os originais)")
            continue
        break
    while True:
        q = ask("Qualidade das texturas: 1 = CLUT8, recomendado para PSP | 2 = 8888, sem perda (4x mais memoria)", "1")
        if q in ("1", "2"):
            break
        print("  responda 1 ou 2")
    rp = clean_path(ask("Arquivo do relatorio", os.path.join(out, "relatorio_conversao.txt")))
    print("\nOrigem:  " + inp + "\nDestino: " + out + "\nTexturas: " + ("CLUT8" if q == "1" else "8888"))
    if ask("Converter agora? (S/n)", "S").lower() not in ("s", "sim", "y", "yes"):
        print("cancelado")
        return 0
    print()
    code = run(inp, out, q == "1", rp)
    if code == 0:
        print("\nPronto. Copie o conteudo do destino para a pasta assets do jogo (se ja nao for ela).")
    return code


def main(argv=None):
    args = sys.argv[1:] if argv is None else argv
    if not args:   # sem argumentos: pergunta tudo no terminal
        try:
            code = interactive()
        except (KeyboardInterrupt, EOFError):
            print("\ncancelado")
            return 1
        try:
            if sys.stdin.isatty():
                input("\nAperte Enter para sair.")
        except (KeyboardInterrupt, EOFError):
            pass
        return code
    ap = argparse.ArgumentParser(description="Conversor de assets Tap Battle -> port PSP/PC (Python). "
                                             "Sem argumentos, pergunta tudo no terminal.")
    ap.add_argument("entrada", nargs="?", help="pasta assets do APK (ou use --pac)")
    ap.add_argument("saida", nargs="?", help="pasta destino")
    ap.add_argument("--in", dest="inp", help="pasta assets (mesmo que o 1o argumento)")
    ap.add_argument("--out", help="pasta destino (mesmo que o 2o argumento)")
    ap.add_argument("--pac", help="converte um .pac so")
    ap.add_argument("--tex", choices=["clut8", "8888"], default="clut8",
                    help="imagens com mais de 256 cores: CLUT8 quantizado (padrao) ou 8888 sem perda")
    ap.add_argument("--report", help="grava o relatorio neste arquivo (padrao: <destino>/relatorio_conversao.txt)")
    ap.add_argument("--verbose", action="store_true")
    a = ap.parse_args(args)
    out = a.out or (a.saida if a.pac is None else a.entrada)
    inp = a.inp or (a.entrada if a.pac is None else None)
    if not out or (not inp and not a.pac):
        ap.print_help()
        return 2
    return run(inp, out, a.tex == "clut8", a.report, a.verbose, a.pac)


if __name__ == "__main__":
    sys.exit(main())
