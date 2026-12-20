"""Convierte una palabra fija (p. ej. "Dot") en un bitmap de 1 bit, con una
fuente de assets_src/fonts a una altura de mayuscula exacta. Sirve para
rotulos que acompanan al logo sin tener que incluir la fuente entera.

Uso:
  pip install freetype-py
  python tools/wordconv.py Dot SantanderHeadline-Bold.otf 33 dot_word
  -> src/assets/logos/dot_word.h
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fontconv as fc  # noqa: E402

OUT = os.path.join(fc.ROOT, "src", "assets", "logos")


def main(text, file, cap, name):
    face, px = fc.size_for_cap(os.path.join(fc.SRC, file), cap)
    glyphs, x = [], 0
    for ch in text:
        g = fc.load(face, ord(ch))
        glyphs.append((x, g))
        x += g["adv"]
    left = min(x0 + g["left"] for x0, g in glyphs)
    right = max(x0 + g["left"] + g["w"] for x0, g in glyphs)
    top = max(g["top"] for _, g in glyphs)          # px por encima de la base
    bottom = max(g["h"] - g["top"] for _, g in glyphs)  # px por debajo
    W, H = right - left, top + bottom
    pix = [[0] * W for _ in range(H)]
    for x0, g in glyphs:
        for ry, row in enumerate(g["rows"]):
            for rx, bit in enumerate(row):
                if bit:
                    pix[top - g["top"] + ry][x0 + g["left"] - left + rx] = 1
    row_bytes = (W + 7) // 8
    data = bytearray(row_bytes * H)
    for y in range(H):
        for xx in range(W):
            if pix[y][xx]:
                data[y * row_bytes + (xx >> 3)] |= 0x80 >> (xx & 7)
    N = name.upper()
    lines = [
        f'// Generado por tools/wordconv.py: "{text}" en {file} ({px} px). No editar.',
        "#pragma once",
        "#include <Arduino.h>",
        "",
        f"#define {N}_W {W}",
        f"#define {N}_H {H}",
        f"#define {N}_BASE {top}  // filas desde arriba hasta la linea base",
        "",
        f"const uint8_t {name}[] PROGMEM = {{",
    ]
    for i in range(0, len(data), 16):
        lines.append("  " + ", ".join(f"0x{b:02X}" for b in data[i:i + 16]) + ",")
    lines += ["};", ""]
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, name + ".h"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print(f"{name}: '{text}' {W}x{H} px, base a {top} px")


if __name__ == "__main__":
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4])
