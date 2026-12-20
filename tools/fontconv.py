"""Convierte fuentes OTF/TTF a fuentes Adafruit GFX de 1 bit para el DOT.

Rasteriza cada glifo con FreeType en modo monocromo (con el hinting de la
fuente), asi que lo que se genera es exactamente lo que se ve en el e-ink.

Juego de caracteres: 0x20-0xFF (Latin-1) y el euro en 0x80.
El texto UTF-8 se traduce a estos codigos en display/Display.cpp.

Uso:
  pip install freetype-py pillow
  python tools/fontconv.py                 # genera todas las fuentes de FONTS
  python tools/fontconv.py --preview out.png   # ademas, una muestra ampliada
  python tools/fontconv.py --all            # catalogo: todas las variantes en
                                            # varios tamanos (src/assets/fonts/catalog)
                                            # y una muestra PNG por familia

Un .h solo ocupa flash si el firmware lo incluye, asi que el catalogo no cuesta nada.

Las fuentes originales (assets_src/fonts) no se suben a git; los .h generados si.
"""
import argparse
import os
import sys

import freetype

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "assets_src", "fonts")
OUT = os.path.join(ROOT, "src", "assets", "fonts")

# (nombre C, archivo, altura de mayuscula en px). La altura coincide con la
# de la Helvetica U8g2 a la que sustituye, para no mover la maquetacion.
FONTS = [
    ("SanHead_Bold_25", "SantanderHeadline-Bold.otf", 25),   # importe (Huge)
    ("SanHead_Bold_19", "SantanderHeadline-Bold.otf", 19),   # titulos (H1)
    ("SanHead_Bold_14", "SantanderHeadline-Bold.otf", 14),   # H2
    ("SanHead_Bold_12", "SantanderHeadline-Bold.otf", 12),   # H3
    ("SanMicro_Bold_11", "SantanderMicroText-Bd.otf", 11),   # BodyBold
    ("SanMicro_Reg_11", "SantanderMicroText.otf", 11),       # Body
    # A 8 px (Small) las tildes se pierden: ahi se mantiene la Helvetica U8g2,
    # dibujada pixel a pixel para tamanos pequenos.
]

# Catalogo (--all): alturas de mayuscula por familia.
CATALOG_DIR = os.path.join(OUT, "catalog")
CATALOG_SIZES = {
    "SantanderHeadline": [10, 12, 14, 16, 19, 22, 25, 30],
    "SantanderMicroText": [8, 9, 10, 11, 12, 14, 16],
}
SAMPLE = "Total 1.234,56 € · Pago completado · ñáéíóú ¡Gracias!"

FIRST, LAST = 0x20, 0xFF
EURO_CODE = 0x80


def codepoint(code):
    if code == EURO_CODE:
        return 0x20AC
    if 0x81 <= code <= 0x9F:
        return None  # controles C1: sin glifo
    return code


def load(face, cp):
    face.load_char(cp, freetype.FT_LOAD_RENDER | freetype.FT_LOAD_TARGET_MONO)
    g = face.glyph
    bm = g.bitmap
    rows = []
    for y in range(bm.rows):
        row = []
        for x in range(bm.width):
            byte = bm.buffer[y * bm.pitch + (x >> 3)]
            row.append((byte >> (7 - (x & 7))) & 1)
        rows.append(row)
    return {
        "w": bm.width,
        "h": bm.rows,
        "left": g.bitmap_left,
        "top": g.bitmap_top,
        "adv": int(round(g.advance.x / 64)),
        "rows": rows,
    }


def size_for_cap(path, cap):
    face = freetype.Face(path)
    for px in range(cap, cap * 3):
        face.set_pixel_sizes(0, px)
        if load(face, ord("H"))["h"] >= cap:
            return face, px
    raise SystemExit(f"No se encuentra tamano para altura {cap} en {path}")


def convert(name, file, cap, outdir=OUT, quiet=False):
    path = os.path.join(SRC, file)
    face, px = size_for_cap(path, cap)
    bitmap = bytearray()
    glyphs = []
    for code in range(FIRST, LAST + 1):
        cp = codepoint(code)
        if cp is None or face.get_char_index(cp) == 0:
            glyphs.append((len(bitmap), 0, 0, 0, 0, 0))
            continue
        g = load(face, cp)
        offset = len(bitmap)
        acc, nbits = 0, 0
        for row in g["rows"]:
            for bit in row:
                acc = (acc << 1) | bit
                nbits += 1
                if nbits == 8:
                    bitmap.append(acc)
                    acc, nbits = 0, 0
        if nbits:
            bitmap.append(acc << (8 - nbits))
        glyphs.append((offset, g["w"], g["h"], g["adv"], g["left"], -g["top"]))

    y_adv = int(round(face.size.height / 64))
    asc = int(round(face.size.ascender / 64))
    lines = [
        f"// Generado por tools/fontconv.py a partir de {file} ({px} px). No editar.",
        "#pragma once",
        "#include <Adafruit_GFX.h>",
        "",
        f"#define {name.upper()}_CAP {cap}",
        f"#define {name.upper()}_ASCENT {asc}",
        "",
        f"const uint8_t {name}Bitmaps[] PROGMEM = {{",
    ]
    for i in range(0, len(bitmap), 16):
        lines.append("  " + ", ".join(f"0x{b:02X}" for b in bitmap[i:i + 16]) + ",")
    lines += ["};", "", f"const GFXglyph {name}Glyphs[] PROGMEM = {{"]
    for code, (off, w, h, adv, xo, yo) in zip(range(FIRST, LAST + 1), glyphs):
        lines.append(f"  {{{off:5}, {w:3}, {h:3}, {adv:3}, {xo:4}, {yo:4}}},  // 0x{code:02X}")
    lines += [
        "};",
        "",
        f"const GFXfont {name} PROGMEM = {{(uint8_t*){name}Bitmaps, (GFXglyph*){name}Glyphs, "
        f"0x{FIRST:02X}, 0x{LAST:02X}, {y_adv}}};",
        "",
    ]
    os.makedirs(outdir, exist_ok=True)
    with open(os.path.join(outdir, name + ".h"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    if not quiet:
        print(f"{name}: {file} a {px} px, mayuscula {cap} px, {len(bitmap)} B de glifos")
    return face


def preview(out_png, fonts=None, scale=3, label_w=0):
    """Muestra ampliada de cada fuente tal como se vera (1 bit)."""
    from PIL import Image, ImageDraw

    sample = SAMPLE
    rendered = []
    for name, file, cap in fonts or FONTS:
        face, _ = size_for_cap(os.path.join(SRC, file), cap)
        rendered.append((name, face))
    line_h = [int(face.size.height / 64) + 6 for _, face in rendered]
    W, H = 760 + label_w, sum(line_h) + 10
    img = Image.new("1", (W, H), 1)
    draw = ImageDraw.Draw(img)
    y = 4
    for (name, face), lh in zip(rendered, line_h):
        if label_w:
            draw.text((2, y), name, fill=0)
        x = 4 + label_w
        base = y + int(face.size.ascender / 64)
        for ch in sample:
            g = load(face, ord(ch))
            for ry, row in enumerate(g["rows"]):
                for rx, bit in enumerate(row):
                    px, py = x + g["left"] + rx, base - g["top"] + ry
                    if bit and 0 <= px < W and 0 <= py < H:
                        img.putpixel((px, py), 0)
            x += g["adv"]
        y += lh
    img = img.resize((W * scale, H * scale), Image.NEAREST)
    img.save(out_png)
    print("Muestra:", out_png)


def c_name(file, cap):
    """SantanderHeadline-BoldIt.otf -> SantanderHeadline_BoldIt_19"""
    base = os.path.splitext(file)[0]
    for fam in CATALOG_SIZES:
        if base.startswith(fam):
            style = base[len(fam):].lstrip("-") or "Regular"
            return f"{fam}_{style}_{cap}".replace("-", "")
    return f"{base}_{cap}".replace("-", "")


def catalog():
    files = sorted(f for f in os.listdir(SRC) if f.lower().endswith((".otf", ".ttf")))
    total = 0
    for fam, sizes in CATALOG_SIZES.items():
        fam_files = [f for f in files if f.startswith(fam)]
        rows = []
        for file in fam_files:
            for cap in sizes:
                name = c_name(file, cap)
                convert(name, file, cap, CATALOG_DIR, quiet=True)
                rows.append((name, file, cap))
                total += 1
        png = os.path.join(ROOT, "assets_src", "muestras", f"muestra_{fam}.png")
        os.makedirs(os.path.dirname(png), exist_ok=True)
        preview(png, rows, scale=2, label_w=190)
    print(f"Catalogo: {total} fuentes en {CATALOG_DIR}")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--preview", help="PNG de muestra ampliada")
    ap.add_argument("--all", action="store_true", help="catalogo de todas las variantes")
    args = ap.parse_args()
    for f in FONTS:
        convert(*f)
    if args.preview:
        preview(args.preview)
    if args.all:
        catalog()
