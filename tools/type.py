"""Rasterize the bundled OFL font into labels and title masks for the RGB renderer."""
from pathlib import Path
import sys
from PIL import Image, ImageDraw, ImageFont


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


def array(f, name, data):
    f.write(f'static const uint8_t {name}[] = {{\n')
    for i in range(0, len(data), 32):
        f.write(','.join(map(str, data[i:i + 32])) + ',\n')
    f.write('};\n')


def title(f, name, text, size, limit, stroke, lean=0):
    scale = 3
    for pixels in range(size, 11, -1):
        font = ImageFont.truetype('fonts/DMSans.ttf', pixels * scale, layout_engine=ImageFont.Layout.BASIC)
        font.set_variation_by_axes([40, 905])
        left, top, right, bottom = font.getbbox(text, stroke_width=stroke * scale)
        h = (bottom - top + scale - 1) // scale
        w = (right - left + scale - 1) // scale + lean
        if w <= limit:
            break
    else:
        raise ValueError(f'Title too wide for {limit} pixels')
    layers = []
    for border in (stroke, 0):
        mask = Image.new('L', (w * scale, h * scale))
        ImageDraw.Draw(mask).text((-left, -top), text, font=font, fill=255, stroke_width=border * scale)
        if lean:
            mask = mask.transform(mask.size, Image.Transform.AFFINE,
                                  (1, lean / h, -lean * scale, 0, 1, 0), Image.Resampling.BILINEAR)
        layers.append(mask.resize((w, h), Image.Resampling.LANCZOS).tobytes())
    array(f, name + '_pixels', b''.join(layers))
    f.write(f'static const TitleMask {name} = {{{w}, {h}, {name}_pixels}};\n')


if __name__ == '__main__':
    header = Path(sys.argv[1])
    tables, pixels = rasterize()
    with header.open('w') as f:
        f.write('static const Glyph glyphs[][95] = {\n' + ',\n'.join(tables) + '};\n')
        array(f, 'masks', pixels)
    with header.with_name('titles.h').open('w') as f:
        if len(sys.argv) == 2:
            title(f, 'snake_title', 'Snake', 99, 340, 5)
            title(f, 'downhill_title', 'Downhill', 87, 434, 4, 14)
            title(f, 'space_title', 'Space', 77, 247, 3, 10)
            title(f, 'courier_title', 'Courier', 69, 259, 3, 8)
            title(f, 'maze_title', 'Maze Escape', 62, 424, 4)
            title(f, 'orbit_title', 'Orbit Break', 64, 407, 3, 8)
        title(f, 'game_title', sys.argv[2] if len(sys.argv) > 2 else 'Star Catch', 74, 434, 4)
