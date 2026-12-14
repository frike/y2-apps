"""Optional regeneration of the bundled art. Requires Playwright and local Chrome."""
from pathlib import Path
import struct
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[1] / 'art'
with sync_playwright() as pw:
    chrome = pw.chromium.launch(channel='chrome', headless=True,
                                args=['--disable-background-networking'])
    def render(slug, w, h):
        page = chrome.new_page(viewport={'width': w, 'height': h}, offline=True)
        page.set_content('<style>body{margin:0}svg{width:100%;height:100%}</style>' +
                         (root / (slug + '.svg')).read_text())
        data = page.screenshot(omit_background=True)
        page.close()
        return data

    for name in ['orbit-break', 'wheel-check']:
        (root / (name + '.png')).write_bytes(render(name, 440, 106))
    icons = bytearray()
    for tag, size in [(b'icp4', 16), (b'icp5', 32), (b'icp6', 64), (b'ic07', 128),
                      (b'ic08', 256), (b'ic09', 512), (b'ic10', 1024)]:
        raw = render('apps', size, size)
        icons.extend(struct.pack('>4sI', tag, len(raw) + 8) + raw)
    (root / 'Apps.icns').write_bytes(struct.pack('>4sI', b'icns', len(icons) + 8) + icons)
    chrome.close()
