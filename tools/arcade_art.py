"""Generate the launcher banners and AppDir icons from our vector sprites."""
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[1]
games = {
 'snake': ('snake', 'Snake', 'Eat fruit and grow', '103045', '006968', '42e8bd'),
 'downhill': ('downhill', 'Downhill', 'Jump and carve', '282955', '7153ad', 'ff9d87'),
 'space-courier': ('courier', 'Space Courier', 'Deliver the cargo', '26184f', '4c3496', 'dc78ee'),
 'maze-escape': ('maze', 'Maze Escape', 'Find the key', '202249', '314988', '40bcfb'),
}
symbols = {
'star-catch': '''
<g transform="translate(0 -10)">
 <path d="M-23-42v21M-8-50v28M9-56v32M23-45v20" stroke="#f3b4ff" stroke-width="4" stroke-linecap="round" opacity=".6"/>
 <path d="M0-34Q5-9 33 0Q7 6 0 34Q-6 7-33 0Q-7-7 0-34" fill="url(#sun)" stroke="#ffec99" stroke-width="3" stroke-linejoin="round"/>
 <path d="M0-29 1 1-28 0Q-6-5 0-29" fill="#ffffcd"/>
 <path d="M0-22Q4-4 21 0Q4 4 0 22Q-3 4-21 0Q-4-3 0-22" fill="white"/>
 <path d="M-45 19Q0 39 45 19L25 48Q0 57-25 48Z" fill="#22245a"/>
 <path d="M-45 20Q0 40 45 20L30 40Q0 53-30 40Z" fill="#198fb3"/>
 <path d="M-43 20Q0 43 43 20" fill="none" stroke="url(#mint)" stroke-width="11" stroke-linecap="round"/>
 <circle cy="36" r="8" fill="#cbfff8"/><circle cy="35" r="4" fill="white"/>
 <path d="M37-26v16m-8-8h16M-43-32v12m-6-6h12" stroke="#fffad0" stroke-width="3" stroke-linecap="round"/>
</g>''',
'snake': '''
<path d="M-104 25h53q12 0 12-10v-32q0-12 13-12h14Q1-29 1-15v25q0 12 13 12H30" stroke="#052e39" stroke-width="23" fill="none" stroke-linecap="round"/>
<path d="M-104 22h52q12 0 12-10v-32q0-12 13-12h14Q1-32 1-18V7q0 12 13 12H30" stroke="url(#mint)" stroke-width="20" fill="none" stroke-linecap="round"/>
<path d="M-103 18h52q6 0 6-7v-32q0-15 17-15h14" fill="none" stroke="#c1ffd9" stroke-width="3" stroke-linecap="round"/>
<path d="M-38 2v3m14-38h4M0-15v3" stroke="#159c88" stroke-width="6" stroke-linecap="round"/>
<g transform="translate(23 14) rotate(-17)">
 <path d="M16 3h12l4-3m-4 3 4 3" fill="none" stroke="#ff6480" stroke-width="3" stroke-linecap="round"/>
 <rect x="-16" y="-15" width="36" height="32" rx="12" fill="#148477"/>
 <rect x="-16" y="-17" width="36" height="30" rx="12" fill="#b5fa79"/>
 <circle cx="7" cy="-7" r="7" fill="#fff"/><circle cx="10" cy="-7" r="4" fill="#152347"/>
 <path d="M-8 3q10 10 18 2" fill="none" stroke="#316455" stroke-width="2.4" stroke-linecap="round"/>
 <path d="M-10-10h6" stroke="#ecffab" stroke-width="3" stroke-linecap="round"/>
</g>
<g transform="translate(49 -19) rotate(12)">
 <path d="M0-6q0-14 11-11Q9-6 0-6" fill="#adff83"/>
 <path d="M0-6Q-8-13-13-4q-3 9 7 17h12Q15 6 13-4 9-13 0-6" fill="url(#berry)"/>
 <path d="M-8 0q1-4 4-4" stroke="#ffefdf" stroke-width="3" fill="none" stroke-linecap="round"/>
</g>''',
'downhill': '''
<circle cx="46" cy="-14" r="29" fill="#ffdb9c"/>
<path d="M-142 50-70-23l16 16 26-28L16 4 35-8 80 22 128-17v75h-270Z" fill="#9389e7"/>
<path d="m-88-5 18-18 17 17-12-5-6 6-4-7zm31-1 29-29 29 26-24-9-5 8-7-11-9 10Z" fill="#fff3ea"/>
<path d="M-140 55-7-7 121 35v30h-261Z" fill="#c6d6ff"/>
<path d="M-100 35Q-5 4 120 19v46h-220Z" fill="#f3f5ff"/>
<path d="M-65 41 2 19M-41 41 12 22" fill="none" stroke="#b3bff4" stroke-width="4"/>
<path d="M-52 17v-34l-19 4 19 7" fill="#ff3571" stroke="#ff3571" stroke-width="3"/>
<g transform="rotate(19)">
 <path d="M-23 27h50q8 0 10-7M-19 34h54q7 0 10-6" fill="none" stroke="#34357c" stroke-width="4" stroke-linecap="round"/>
 <path d="m-14 7 20 7-11 12M-8 11l31 2-1 16" stroke="#1b2250" stroke-width="10" stroke-linejoin="round" fill="none"/>
 <path d="m-17 1-25-20m48 9 27-9" stroke="#39437f" stroke-width="3"/>
 <path d="m-26 5 15-17 12-1 4 21-26 9Z" fill="url(#berry)"/>
 <path d="M-16-3 8 4 21-4" fill="none" stroke="#ff985a" stroke-width="9" stroke-linecap="round"/>
 <path d="m-3-15-29-1-8-8" stroke="#ffca54" stroke-width="6" fill="none"/>
 <circle cx="0" cy="-23" r="15" fill="#ff4972"/>
 <circle cx="-4" cy="-38" r="4.5" fill="#ffd985"/>
 <rect x="-16" y="-26" width="34" height="16" rx="7" fill="#262754"/>
 <rect x="-6" y="-24" width="22" height="10" rx="4" fill="#6eeaff"/>
 <path d="m2-23-6 8M9-23l-6 8" stroke="#e1fcff" stroke-width="3"/>
</g>''',
'space-courier': '''
<g transform="rotate(-16)">
 <ellipse rx="96" ry="28" fill="none" stroke="#faa8f6" stroke-width="1.5" stroke-dasharray="5 6" opacity=".8"/>
 <circle cx="-46" cy="-8" r="21" fill="url(#berry)"/>
 <path d="M-64-18h37M-64-14h37M-63 2h35" stroke="#ffbd89" stroke-width="2"/>
 <ellipse cx="-46" cy="-7" rx="34" ry="7" fill="none" stroke="#ffcf88" stroke-width="3"/>
</g>
<g transform="translate(8 0) rotate(43)">
 <path d="M-11 18 0 53 11 18" fill="#5f92ff"/><path d="m-8 18 8 23 8-23" fill="#51e9ff"/><path d="m-5 18 5 15 5-15" fill="white"/>
 <path d="M-9-8-26 10v17l15-8h22l15 8V10L9-8" fill="#8492f7"/>
 <path d="M-12 22Q-23-9 0-39 23-9 12 22Z" fill="#e1e9ff"/>
 <path d="M0-39Q23-9 12 22H0" fill="#a5baf4"/>
 <path d="M-10-21Q-6-33 0-39 6-33 10-21Z" fill="#ff547b"/>
 <circle cy="-5" r="11" fill="#303273"/><circle cy="-5" r="7.5" fill="#46cff8"/>
 <path d="M-5-3q1-7 7-7" stroke="#fff" stroke-width="2" fill="none"/>
 <rect x="-11" y="12" width="22" height="10" rx="2" fill="#ffae51"/><rect x="-2" y="12" width="5" height="10" fill="#ffe997"/>
</g>''',
'maze-escape': '''
<path d="M-82-47v43h-25v-21m46-21v25h31v-29m-34 91V3h30m62-51v23h29v-23M31 49V9h55v25h24" stroke="#628ee4" opacity=".58" stroke-width="10" stroke-linejoin="round" fill="none"/>
<g transform="translate(-13 0)">
 <path d="M-20 1Q-27 21-47 30q23 7 49-10" fill="#ef4e62"/>
 <path d="M-13 15v20M12 15v20" stroke="#47265d" stroke-width="13" stroke-linecap="round"/>
 <rect x="-18" y="1" width="36" height="28" rx="9" fill="#ff7346"/>
 <rect x="-27" y="-34" width="54" height="52" rx="21" fill="url(#sun)"/>
 <rect x="-19" y="-18" width="43" height="29" rx="13" fill="#292043"/>
 <path d="M-7-7v8M12-7v8" stroke="#fcf5c2" stroke-width="5" stroke-linecap="round"/>
 <path d="M-16 16h31" stroke="#fa4263" stroke-width="7" stroke-linecap="round"/>
 <path d="M-16-21q4-8 15-8" stroke="#fff0ae" stroke-width="4" fill="none" stroke-linecap="round"/>
</g>
<g transform="translate(47 -18) rotate(37)" stroke="#ffdb62" stroke-width="6" fill="none">
 <circle r="10"/><path d="M0 10v23m0-4h10M0 20h7"/>
</g>'''}
def svg(slug, icon=False):
    _,_,_,a,b,c=games[slug]
    box='279 -11 128 128' if icon else '0 0 440 106'
    points = ([(242,28),(271,64),(386,77),(296,49),(418,29)] if slug == 'star-catch'
              else [(242,28),(278,64),(385,73),(307,13),(418,29)])
    stars=''.join(f'<path d="M{x} {y}v8m-4-4h8" stroke="#fff7cd" opacity=".85"/>' for x,y in points)
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="{box}">
<defs>
<linearGradient id="bg"><stop stop-color="#{a}"/><stop offset="1" stop-color="#{b}"/></linearGradient>
<radialGradient id="halo"><stop stop-color="#{c}"/><stop offset="1" stop-color="#{c}" stop-opacity="0"/></radialGradient>
<linearGradient id="mint"><stop stop-color="#23bcce"/><stop offset="1" stop-color="#81ff94"/></linearGradient>
<linearGradient id="berry" x2="0" y2="1"><stop stop-color="#ffac85"/><stop offset=".49" stop-color="#ff527b"/><stop offset="1" stop-color="#b12476"/></linearGradient>
<linearGradient id="sun" x2="0" y2="1"><stop stop-color="#ffec89"/><stop offset=".55" stop-color="#ff9d39"/><stop offset="1" stop-color="#eb5439"/></linearGradient>
<linearGradient id="veil"><stop stop-color="#{a}"/><stop offset="1" stop-color="#{a}" stop-opacity="0"/></linearGradient>
</defs>
<path d="M0-16h440v145H0Z" fill="url(#bg)"/>
<ellipse cx="345" cy="50" rx="155" ry="105" fill="url(#halo)" opacity=".74"/>
{stars}
<g transform="translate(343 53) scale({.94 if icon else .72})">{symbols[slug]}</g>
<path d="M0-14h302v148H0Z" fill="url(#veil)"/>
</svg>'''
if __name__=='__main__':
    if sys.argv[1:] == ['--starter']:
        games = {'star-catch': (None, 'Star Catch', 'Catch the stars', '16173b', '462674', '8059cf')}
    with sync_playwright() as pw:
        browser=pw.chromium.launch(channel='chrome',headless=True,args=['--disable-background-networking'])
        for slug,(folder,title,comment,*_) in games.items():
            dest=root/'apps'/folder if folder else root/'starter'
            (dest/(slug+'.desktop')).write_text(f'''[Desktop Entry]
Type=Application
Name={title}
Comment={comment}
Exec=AppRun
Icon={slug}
Terminal=false
Categories=Game;ArcadeGame;
''')
            for icon,(width,height) in enumerate([(440,106),(256,256)]):
                page=browser.new_page(viewport=dict(width=width,height=height),offline=True)
                page.set_content('<style>body{margin:0}svg{width:100%;height:100%}</style>'+svg(slug,icon))
                output = ((dest if icon else root/'art')/(slug+'.png') if folder else
                          dest/('icon.png' if icon else 'banner.png'))
                page.screenshot(path=str(output))
                page.close()
        browser.close()
