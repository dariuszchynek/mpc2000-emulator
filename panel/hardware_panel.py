# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Vubeatz and contributors
"""Hand-authored MPC2000 Classic front-panel artwork.

All geometry is in one 1280 x 910 coordinate space, including hit targets.
Artwork contains no photograph, sticker, LCD simulation or firmware data.
"""
import math
from panel_artwork import SVG

WIDTH, HEIGHT = 1280, 910
LCD = (274, 101, 384, 96)
FADER = (82, 622, 80, 170)
FADER_CAP = (92, 766, 60, 26)
FADER_VALUE = (102, 805, 40, 13)


def make_artwork(dest):
    dest.mkdir(parents=True, exist_ok=True)
    p = SVG(WIDTH, HEIGHT)
    for name, stops in {
        'case': ['#e0e1d4', '#d3d5c5', '#c7cbbb'],
        'lip': ['#a5aa97', '#c3c7b5', '#9ca28e'],
        'bezel': ['#282c2c', '#101415', '#333836'],
        'inset': ['#929ba0', '#838e93', '#97a0a0'],
    }.items():
        p.gradient(name, stops)
    p.rect(0, 0, WIDTH, HEIGHT, '#282d2c')
    # Layered case edges, front lip and a narrow shadow, no photograph texture.
    p.rect(39, 40, 1214, 844, '#1d2221', 16)
    p.rect(29, 30, 1222, 842, '#555e54', 13)
    p.rect(31, 793, 1218, 77, 'url(#lip)', 11)
    p.rect(27, 22, 1226, 809, '#747c6b', 10)
    p.rect(29, 23, 1222, 803, 'url(#case)', 9)
    p.path('M41 25 H1238', stroke='#f4f3e6', sw=2)
    p.path('M35 830 H1245', stroke='#3d463d', sw=2)
    p.path('M42 834 H1238', stroke='#d9ddcc')
    p.path('M49 858 H1229', stroke='#b4baa7')

    # Unbranded upper-left corner and hardware vent bank.
    p.text('INTEGRATED RHYTHM MACHINE', 489, 51, 8.5, tracking=1.2)
    p.text('16 BIT DRUM SAMPLER / MIDI SEQUENCER', 489, 68, 8.3, tracking=0.8)
    for col in range(4):
        for row in range(7):
            x, y = 747 + 112*col, 72 + 15*row
            p.rect(x, y, 83, 7, '#acb3a3', 3)
            p.rect(x+1, y+1, 81, 5, '#242b2a', 2)
            p.path(f'M{x+4} {y+7} H{x+79}', stroke='#eceede', sw=1)
    # One geometric alphabet, common cap height/baseline and deliberate spacing.
    ink = '#282e2b'
    p.path('M860 233 V201 H864 L880 221 L896 201 H900 V233', stroke=ink, sw=2.4)
    p.path('M914 233 V201 H940 Q946 201 946 207 V213 Q946 219 940 219 H914', stroke=ink, sw=2.4)
    p.path('M989 201 H963 Q956 201 956 209 V225 Q956 233 963 233 H989', stroke=ink, sw=2.4)
    p.path('M1012 208 V207 Q1012 201 1018 201 H1040 Q1046 201 1046 207 V212 '
           'Q1046 216 1041 219 L1017 227 Q1012 229 1012 233 H1046', stroke=ink, sw=5.4)
    for x in (1060, 1104, 1148):
        p.rect(x, 201, 32, 32, 'none', 4, ink, 5.4)
    p.rect(859, 242, 321, 3, '#9f3940')
    p.text('MIDI PRODUCTION CENTER', 1020, 268, 17.2, tracking=1.1, width=322)

    # The host never paints LCD contents; the native screen is inserted here.
    p.rect(236, 81, 462, 145, '#8b9480', 5)
    p.rect(237, 80, 460, 143, 'url(#bezel)', 4)
    p.path('M241 84 H691', stroke='#505753')
    p.rect(267, 94, 399, 109, '#090f0d', 3)
    p.rect(271, 98, 390, 102, '#47533f', 1)
    for n in range(6):
        p.text(f'F{n+1}', 306 + 64*n, 214, 8.8, '#d0d2c5', tracking=0.3)

    def knob(cx, cy, label, red=False):
        p.text(label, cx, cy-38, 9, tracking=0.9)
        p.circle(cx, cy, 25, '#bf825f' if red else '#c6cbb7', '#65715f', 1.5)
        p.path(f'M{cx-3} {cy-3} L{cx-14} {cy-15}', stroke='#f1f0e2', sw=3)
        for angle in range(-225, 46, 45):
            a=math.radians(angle)
            p.circle(cx+31*math.cos(a), cy+31*math.sin(a), 0.8, '#525d4c')
        p.text('MIN', cx-28, cy+39, 6.6, tracking=0.2)
        p.text('MAX', cx+27, cy+39, 6.6, tracking=0.2)
    knob(124, 126, 'MAIN VOLUME')
    knob(124, 230, 'REC GAIN', True)

    p.rect(725, 319, 485, 488, 'url(#inset)', 2)
    p.path('M744 339 H932 M1008 339 H1191', stroke='#637277', sw=0.8)
    p.text('DRUMS', 970, 343, 10.2, '#303c40', tracking=1.1)
    p.rect(625, 559, 88, 248, 'url(#inset)', 1)

    # Numeric/SHIFT keys, transport, cursors and pads retain existing port IDs.
    buttons = []
    def key(name, port, mask, box, style='ivory', label=None, sub=None, label_y=None, output=None):
        buttons.append((name, port, mask, box, output, style))
        x,y,w,h=box
        if label:
            p.text(label, x+w/2, y-10 if label_y is None else label_y,
                   9.2, tracking=0.65, width=max(w+35, 70))
        if sub:
            p.text(sub, x+w/2, y+h+8, 7.2, '#546050', tracking=0.2, width=w+29)

    for n in range(6):
        key(f'f{n+1}', 'KEYS', 1<<n, (284+64*n, 246, 44, 19), label=f'F{n+1}')
    key('main', 'KEYS', 0x100, (365, 307, 48, 20), label='MAIN SCREEN')
    key('window', 'KEYS', 0x200, (500, 307, 48, 20), label='OPEN WINDOW')

    menus={1:'SONG',2:'MISC',3:'LOAD',4:'SAMPLE',5:'TRIM',6:'PROGRAM',7:'MIXER',8:'OTHER',9:'MIDI / SYNC'}
    for row,digits in enumerate(((7,8,9),(4,5,6),(1,2,3))):
        for col,n in enumerate(digits):
            key(f'num{n}', 'NUMBERS', 1<<n, (100+75*col, 361+49*row, 42, 20),
                'grey', str(n), menus[n])
    p.rect(90, 495, 62, 42, '#9e9ba8', 1)
    key('shift', 'MODIFIERS', 2, (100, 509, 42, 20), 'grey', 'SHIFT', label_y=504, output='shift_active')
    key('num0', 'NUMBERS', 1, (175, 509, 42, 20), 'grey', '0')
    key('enter', 'KEYS', 0x4000, (250, 509, 42, 20), 'grey', 'ENTER')

    # Physical wheel: two invisible, non-overlapping left/right hit regions.
    p.text('DATA', 422, 356, 10)
    p.text('DIGIT', 505, 356, 10)
    p.text('-', 456, 356, 12, tracking=0)
    p.text('+', 472, 356, 12, tracking=0)
    p.circle(463, 430, 69, '#dcdbb4', '#727b5f', 1.5)
    p.circle(483, 455, 12, '#c3c8a0', '#979f81', 1)
    key('minus','KEYS',0x40,(394,361,69,138),'wheel_left')
    key('plus','KEYS',0x80,(463,361,69,138),'wheel_right')

    p.text('CURSOR', 463, 530, 10)
    key('left','KEYS',0x400,(406,545,30,64),'cursor_left')
    key('right','KEYS',0x800,(490,545,30,64),'cursor_right')
    key('up','KEYS',0x1000,(438,545,50,31),'cursor_up')
    key('down','KEYS',0x2000,(438,578,50,31),'cursor_down')

    # Fader column, and the two groups beside it, follow the hardware spacing.
    p.path('M101 558 H68 V811 H179 V558 H148', stroke='#8c9680', sw=0.9)
    p.text('NOTE', 123, 548, 9)
    p.text('VARIATION', 123, 560, 9)
    key('after','EXTRAS',0x1,(100,590,44,23),label='AFTER',label_y=577)
    key('tap','EXTRAS',0x2,(248,558,56,37),label='TAP TEMPO',label_y=536)
    p.text('NOTE REPEAT',276,549,8.7)
    key('undo','EXTRAS',0x4,(220,634,46,23),label='UNDO SEQ',label_y=618)
    key('erase','EXTRAS',0x8,(300,634,46,23),label='ERASE')

    p.path('M217 681 H360 M444 681 H606', stroke='#788570', sw=0.8)
    p.text('LOCATE',402,685,9.5)
    p.text('STEP',274,704,9.5)
    p.text('BAR',514,704,9.5)
    for name,mask,x,label in [('stepprev',0x10,217,'<'),('stepnext',0x20,295,'>'),
                               ('goto',0x40,373,'GO TO'),('barprev',0x800,451,'<<'),('barnext',0x8000,529,'>>')]:
        key(name,'EXTRAS',mask,(x,716,47,24),label=label)
    for name,mask,x,label,style in [('rec',0x80,212,'REC','red'),('overdub',0x100,291,'OVER DUB','red'),
                                   ('stop',0x200,370,'STOP','ivory'),('play',0x400,449,'PLAY','ivory'),
                                   ('playstart',0x10000,528,'PLAY START','ivory')]:
        key(name,'EXTRAS',mask,(x,777,57,40),style,label)

    def led(x,y,label=None):
        p.circle(x,y,3.4,'#5e685d')
        p.circle(x,y,2.3,'#333e34')
        p.circle(x-0.7,y-0.8,0.75,'#b7bba5')
        if label:p.text(label,x+10,y+3,8.2,align='left',tracking=0.1)
    for x,y,l in [(644,577,'A'),(682,577,'B'),(644,597,'C'),(682,597,'D')]:led(x,y,l)
    for name,mask,y,label in [('bank',0x1000,642,'PAD BANK'),('full',0x2000,710,'FULL LEVEL'),('levels',0x4000,778,'16 LEVELS')]:
        key(name,'EXTRAS',mask,(645,y,47,21),label=label)
    for x,y in [(122,583),(243,628),(222,765),(284,765),(459,765),(668,688),(668,755)]:led(x,y)
    for row in range(4):
        for col in range(4):
            n=(3-row)*4+col+1
            x,y=741+116*col,370+109*row
            key(f'pad{n}','PADS',1<<(n-1),(x,y,105,91),'pad')
            p.text(f'PAD {n}',x+3,y-6,8.8,'#26383e',align='left',tracking=0.6)

    # Shortcuts live off the physical face, so the panel stays faithful.
    p.text('M: MAIN   /   H: WINDOW   /   SHIFT + 1-9: MODES   /   - +: DATA   /   [ ]: FADER',
           640,898,9.3,'#b6c0b7',tracking=0.45)
    p.save(dest/'panel.svg')

    # Flat stateful controls: a solid face and one outline, without bevels.
    styles={'ivory':(80,35),'grey':(60,28),'red':(65,46),'pad':(105,95),
            'cursor_left':(30,64),'cursor_right':(30,64),'cursor_up':(50,31),'cursor_down':(50,31)}
    for style,(w,h) in styles.items():
        for pressed in (0,1):
            s=SVG(w,h)
            pad=style=='pad'
            if pad:
                # Uniform matte rubber: no gradient, shine or bevel highlights.
                s.rect(1,1,w-2,h-2,'#949b88' if pressed else '#787b71',3,'#424940',1.5)
                s.save(dest/f'{style}-{pressed}.svg')
                continue
            fill, edge = ('#bc716b','#87554f') if style=='red' else (
                ('#89998d','#58665c') if style=='grey' else ('#dddcb6','#68735b'))
            if pressed:
                fill, edge = '#9cac8b', '#5a6750'
            s.rect(1,1,w-2,h-2,fill,2,edge,1.2)
            if style.startswith('cursor_'):
                arrow={'cursor_left':f'M18 25 L12 32 L18 39',
                       'cursor_right':f'M12 25 L18 32 L12 39',
                       'cursor_up':f'M18 19 L25 12 L32 19',
                       'cursor_down':f'M18 12 L25 19 L32 12'}[style]
                s.path(arrow,stroke='#62684d',sw=1.5)
            s.save(dest/f'{style}-{pressed}.svg')
    for side in ('left','right'):
        for pressed in (0,1):
            s=SVG(69,138)
            s.rect(0,0,69,138,'none')
            if pressed:
                # A discreet indicator rather than a rectangular wheel button.
                s.circle(14 if side=='left' else 55,69,3,'#5d7948')
            s.save(dest/f'wheel_{side}-{pressed}.svg')

    track=SVG(80,170)
    track.rect(0,0,80,170,'none')
    track.rect(35,0,10,170,'#8a947e',1)
    track.rect(37,1,6,168,'#313b2e',1)
    for n in range(13):
        y=3+n*13.6
        track.path(f'M8 {y} H29 M51 {y} H72',stroke='#7b8b70',sw=0.9)
    track.save(dest/'fader-track.svg')
    cap=SVG(60,26)
    cap.rect(1,1,58,24,'#dadbb6',2,'#778464',1.2)
    cap.rect(2,11,56,4,'#82919b')
    cap.save(dest/'fader-cap.svg')
    return buttons
