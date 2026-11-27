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
inner = pac([(b"png\0", png(48, 48, (200, 0, 200), "spr")), (b"bin\0", b"\x01\x02")])
entries.append((b"spr\0", inner))
open(sys.argv[1], "wb").write(pac(entries))
