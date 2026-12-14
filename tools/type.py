"""Rasterize the bundled OFL font into small ASCII masks for the RGB renderer."""
from pathlib import Path
import sys
from PIL import ImageFont


def rasterize():
    metadata = []
    data = bytearray()
    for size, weight in [(15, 620), (18, 660), (26, 740), (32, 770)]:
        font = ImageFont.truetype('fonts/DMSans.ttf', size)
        font.set_variation_by_axes([size, weight])
        table = []
        for n in range(32, 127):
            mask, (left, top) = font.getmask2(chr(n), mode='L', anchor='ls')
            w, h = mask.size
            table.append(f'{{{len(data)},{left},{top},{w},{h},{round(font.getlength(chr(n)))}}}')
            data.extend(bytes(mask))
        metadata.append('{\n' + ',\n'.join(table) + '}')
    return metadata, data


if __name__ == '__main__':
    tables, pixels = rasterize()
    with Path(sys.argv[1]).open('w') as f:
        f.write('static const Glyph glyphs[][95] = {\n' + ',\n'.join(tables) + '};\n')
        f.write('static const uint8_t masks[] = {\n')
        for i in range(0, len(pixels), 32):
            f.write(','.join(map(str, pixels[i:i + 32])) + ',\n')
        f.write('};\n')
