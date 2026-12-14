"""Rasterize the launcher and app fonts into masks for the RGB renderer."""
from pathlib import Path
import sys
from PIL import Image, ImageDraw, ImageFont


def app_font(size, bold=False):
    weight = 'Bold' if bold else 'SemiBold'
    return ImageFont.truetype(f'fonts/ChakraPetch-{weight}.ttf', size, layout_engine=ImageFont.Layout.BASIC)


def launcher_font(size, weight):
    font = ImageFont.truetype('fonts/DMSans.ttf', size)
    font.set_variation_by_axes([size, weight])
    return font


def rasterize(header, fonts):
    metadata = []
    data = bytearray()
    for font in fonts:
        table = []
        for n in range(32, 127):
            mask, (left, top) = font.getmask2(chr(n), mode='L', anchor='ls')
            w, h = mask.size
            table.append(f'{{{len(data)},{left},{top},{w},{h},{round(font.getlength(chr(n)))}}}')
            data.extend(bytes(mask))
        metadata.append('{\n' + ',\n'.join(table) + '}')
    with header.open('w') as f:
        f.write('static const Glyph glyphs[][95] = {\n' + ',\n'.join(metadata) + '};\n')
        array(f, 'masks', data)


def array(f, name, data):
    f.write(f'static const uint8_t {name}[] = {{\n')
    for i in range(0, len(data), 32):
        f.write(','.join(map(str, data[i:i + 32])) + ',\n')
    f.write('};\n')


def title(f, name, text, size, limit, stroke=0):
    scale = 4
    text = text.upper()
    for pixels in range(size, 11, -1):
        font = app_font(pixels * scale)
        spacing = round(0.025 * pixels * scale)
        left, top, right, bottom = font.getbbox(text, stroke_width=stroke * scale)
        w = (right - left + spacing * (len(text) - 1) + scale - 1) // scale + 2
        h = (bottom - top + scale - 1) // scale + 2
        if w <= limit:
            break
    else:
        raise ValueError(f'Title too wide for {limit} pixels')
    fill = name + '_pixels'
    ink = name + '_ink' if stroke else fill
    layers = [(fill, 0)]
    if stroke:
        layers.append((ink, stroke))
    for layer, border in layers:
        mask = Image.new('L', (w * scale, h * scale))
        draw = ImageDraw.Draw(mask)
        x = scale - left
        for char in text:
            draw.text((x, scale - top), char, font=font, fill=255, stroke_width=border * scale)
            x += round(font.getlength(char)) + spacing
        array(f, layer, mask.resize((w, h), Image.Resampling.LANCZOS).tobytes())
    f.write(f'static const TitleMask {name} = {{{w}, {h}, {ink}, {fill}}};\n')


if __name__ == '__main__':
    header = Path(sys.argv[1])
    rasterize(header, [app_font(15), app_font(17), app_font(23), app_font(32, bold=True)])
    if len(sys.argv) == 2:
        faces = [(15, 620), (18, 660), (26, 740), (32, 770)]
        rasterize(header.with_name('launcher-glyphs.h'), [launcher_font(*face) for face in faces])
    with header.with_name('titles.h').open('w') as f:
        if len(sys.argv) == 2:
            title(f, 'snake_title', 'Snake', 75, 333)
            title(f, 'downhill_title', 'Downhill', 72, 405)
            title(f, 'space_title', 'Space', 65, 235)
            title(f, 'courier_title', 'Courier', 56, 238)
            title(f, 'maze_title', 'Maze Escape', 52, 405, stroke=2)
            title(f, 'orbit_title', 'Orbit Break', 54, 390)
        title(f, 'game_title', sys.argv[2] if len(sys.argv) > 2 else 'Star Catch', 61, 413)
