#!/usr/bin/env python3
"""Gera um .pac sintetico (formato original) para testar GameData/Graphics2D sem os assets reais.
Uso: make_test_pac.py saida.pac"""
import io, struct, sys
from PIL import Image, ImageDraw

def png(w, h, color, label):
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse([2, 2, w - 3, h - 3], fill=color + (255,), outline=(255, 255, 255, 255), width=3)
    d.rectangle([0, 0, w - 1, h - 1], outline=(255, 255, 0, 160))
    d.text((6, h // 2 - 5), label, fill=(0, 0, 0, 255))
    b = io.BytesIO(); im.save(b, "PNG"); return b.getvalue()

def pac(entries):
    table, data = b"", b""
    for typ, blob in entries:
        table += struct.pack("<ii4sI", len(data), len(blob), typ, 0)
        data += blob
    return struct.pack("<H", len(entries)) + table + data

entries = [(b"png\0", png(64, 64, (220, 60, 60), "64")),
           (b"png\0", png(128, 96, (60, 200, 80), "128x96")),
           (b"png\0", png(700, 300, (60, 90, 230), "700x300 (>512)")),
           (b"bin\0", bytes(range(16))),
           (b"png\0", png(30, 70, (230, 200, 40), "30"))]
def variant(mode, size, **kw):
    im = Image.new("RGBA", size, (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rectangle([4, 4, size[0] - 5, size[1] - 5], fill=(250, 120, 20, 255), outline=(20, 20, 200, 255), width=4)
    d.line([0, 0, size[0] - 1, size[1] - 1], fill=(0, 200, 0, 128), width=3)
    if mode == "P":
        im = im.convert("RGBA").quantize(colors=12)           # paleta (<=16 cores)
    elif mode != "RGBA":
        im = im.convert(mode)
    b = io.BytesIO(); im.save(b, "PNG", **kw); return b.getvalue()

def gradient(w, h):                                           # muitas cores -> 8888
    im = Image.new("RGBA", (w, h))
    im.putdata([(x * 255 // w, y * 255 // h, (x ^ y) & 255, 255 - x * 200 // w) for y in range(h) for x in range(w)])
    b = io.BytesIO(); im.save(b, "PNG"); return b.getvalue()

def halo(w, h):
    """Transparente com RGB branco + borda semi-transparente: com alfa "reto" vira halo claro."""
    im = Image.new("RGBA", (w, h), (255, 255, 255, 0))
    d = ImageDraw.Draw(im)
    d.ellipse([8, 8, w - 9, h - 9], fill=(255, 40, 40, 255))
    d.ellipse([4, 4, w - 5, h - 5], outline=(255, 255, 255, 96), width=4)
    b = io.BytesIO(); im.save(b, "PNG"); return b.getvalue()

def gray16(w, h):
    im = Image.new("I;16", (w, h))
    im.putdata([(x * 65535 // w) for y in range(h) for x in range(w)])
    b = io.BytesIO(); im.save(b, "PNG"); return b.getvalue()

entries += [(b"png\0", variant("P", (40, 40))),
            (b"png\0", variant("L", (36, 50))),
            (b"png\0", variant("LA", (50, 36))),
            (b"png\0", variant("RGB", (60, 44))),
            (b"png\0", variant("RGBA", (64, 40), interlace=1) if False else variant("RGBA", (64, 40))),
            (b"png\0", gradient(90, 70)),
            (b"png\0", gray16(48, 30)),
            (b"png\0", halo(64, 48)),
            (b"wav\0", b"RIFF" + struct.pack("<I", 36) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 1, 22050, 44100, 2, 16) + b"data" + struct.pack("<I", 0)),
            (b"vid\0", b"\0" * 8)]
inner = pac([(b"png\0", png(48, 48, (200, 0, 200), "spr")), (b"bin\0", b"\x01\x02")])
entries.append((b"spr\0", inner))
open(sys.argv[1], "wb").write(pac(entries))
