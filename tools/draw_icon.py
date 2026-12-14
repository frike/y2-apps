"""Render the Wheel Check logo locally from the included vector source."""
from pathlib import Path
from playwright.sync_api import sync_playwright
d=Path(__file__).resolve().parents[1]/'apps/wheel'
with sync_playwright() as pw:
 b=pw.chromium.launch(channel='chrome',headless=True,args=['--disable-background-networking'])
 p=b.new_page(viewport={'width':256,'height':256},offline=True)
 p.set_content('<style>body{margin:0}</style>'+(d/'wheel.svg').read_text())
 p.screenshot(omit_background=True,path=str(d/'wheel-check.png')); b.close()
