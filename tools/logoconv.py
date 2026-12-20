"""Convierte un logo (PNG) a bitmaps de 1 bit para el DOT, en anchos exactos.

Cualquier color sobre fondo blanco o transparente cuenta como "tinta" (negro
en el e-ink). Se recorta el margen, se reduce con buena calidad al ancho pedido
y se pasa a 1 bit con un umbral. El resultado se dibuja con drawBitmap().

Uso:
  pip install pillow
  python tools/logoconv.py assets_src/logos/Getnet.png getnet 120 160 200
  -> src/assets/logos/getnet_120.h ... y assets_src/muestras/logo_getnet.png
"""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "src", "assets", "logos")
PREVIEW = os.path.join(ROOT, "assets_src", "muestras")
THRESHOLD = 128  # tinta >= umbral -> negro


def ink(path):
    """Imagen en escala de grises donde 255 = tinta, 0 = fondo."""
    im = Image.open(path).convert("RGBA")
    bg = Image.new("RGBA", im.size, (255, 255, 255, 255))
    flat = Image.alpha_composite(bg, im).convert("RGB")
    # Tinta = cuanto se aleja del blanco el canal mas oscuro (el rojo cuenta)
    r, g, b = flat.split()
    from PIL import ImageChops
    darkest = ImageChops.darker(ImageChops.darker(r, g), b)
    out = darkest.point(lambda v: 255 - v)
    return out.crop(out.point(lambda v: 255 if v > 20 else 0).getbbox())


def to_bits(img):
    w, h = img.size
    row_bytes = (w + 7) // 8
    data = bytearray(row_bytes * h)
    for y in range(h):
        for x in range(w):
            if img.getpixel((x, y)) >= THRESHOLD:
                data[y * row_bytes + (x >> 3)] |= 0x80 >> (x & 7)
    return data


def main(src, name, widths):
    base = ink(src)
    os.makedirs(OUT, exist_ok=True)
    previews = []
    for w in widths:
        h = max(1, round(base.height * w / base.width))
        small = base.resize((w, h), Image.LANCZOS)
        bits = to_bits(small)
        cname = f"{name}_{w}"
        lines = [
            f"// Generado por tools/logoconv.py a partir de {os.path.basename(src)}. No editar.",
            "#pragma once",
            "#include <Arduino.h>",
            "",
            f"#define {cname.upper()}_W {w}",
            f"#define {cname.upper()}_H {h}",
            "",
            f"const uint8_t {cname}[] PROGMEM = {{",
        ]
        for i in range(0, len(bits), 16):
            lines.append("  " + ", ".join(f"0x{b:02X}" for b in bits[i:i + 16]) + ",")
        lines += ["};", ""]
        with open(os.path.join(OUT, cname + ".h"), "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines))
        mono = small.point(lambda v: 0 if v >= THRESHOLD else 255, "1")
        previews.append(mono)
        print(f"{cname}: {w}x{h} px, {len(bits)} B")

    # Muestra: cada tamano a escala real x3, uno debajo de otro
    scale = 3
    W = max(p.width for p in previews) * scale + 20
    H = sum(p.height * scale + 20 for p in previews)
    sheet = Image.new("1", (W, H), 1)
    y = 10
    for p in previews:
        sheet.paste(p.resize((p.width * scale, p.height * scale), Image.NEAREST), (10, y))
        y += p.height * scale + 20
    os.makedirs(PREVIEW, exist_ok=True)
    out = os.path.join(PREVIEW, f"logo_{name}.png")
    sheet.save(out)
    print("Muestra:", out)


if __name__ == "__main__":
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2], [int(w) for w in sys.argv[3:]])
