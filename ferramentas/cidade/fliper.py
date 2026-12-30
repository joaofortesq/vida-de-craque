# Desenha as figuras do jogo do fliperama: media/cidade/fliper.png (folha) e fliper.txt (nome x y largura altura).
# Tudo e desenhado aqui, sem imagem de fora. A letra e a Bowlby One (OFL), a mesma dos titulos do jogo.
# uso: python3 ferramentas/cidade/fliper.py <BowlbyOne.ttf>
import math, os, random, sys
from PIL import Image, ImageDraw, ImageFont
S = 4; W, H = 1024, 512; folha = Image.new('RGBA', (W, H), (0, 0, 0, 0)); tab = []; random.seed(7)
def novo(w, h): i = Image.new('RGBA', (w * S, h * S), (0, 0, 0, 0)); return i, ImageDraw.Draw(i)
def poe(nome, i, x, y):
    w, h = i.size[0] // S, i.size[1] // S; p = i.resize((w, h), Image.LANCZOS)
    a = p.getchannel('A'); fundo = p.filter(__import__('PIL.ImageFilter', fromlist=['x']).MaxFilter(3)); fundo.putalpha(0); fundo.paste(p, (0, 0), a.point(lambda v: 255 if v > 8 else 0)); fundo.putalpha(a)
    folha.paste(fundo, (x, y)); tab.append((nome, x, y, w, h))
def E(d, x, y, rx, ry, c): d.ellipse([(x - rx) * S, (y - ry) * S, (x + rx) * S, (y + ry) * S], fill=c)
def L(d, p, g, c):
    d.line([(a * S, b * S) for a, b in p], fill=c, width=int(g * S), joint='curve')
    for a, b in p: E(d, a, b, g / 2, g / 2, c)
def P(d, p, c): d.polygon([(a * S, b * S) for a, b in p], fill=c)
def R(d, x, y, w, h, c): d.rectangle([x * S, y * S, (x + w) * S - 1, (y + h) * S - 1], fill=c)

# ---------- fundo: estadio de noite, gol e grande area vistos de tras do batedor ----------
i, d = novo(480, 408); GX, GY, GW, GH = 60, 104, 360, 136
for y in range(408): t = y / 200; d.rectangle([0, y * S, 480 * S, y * S + S], fill=(int(14 + 16 * t), int(16 + 26 * t), int(52 + 50 * t), 255))
for x in (46, 434): R(d, x - 2, 48, 4, 60, (40, 44, 74, 255)); R(d, x - 24, 48, 48, 14, (60, 66, 104, 255)); [E(d, x - 18 + k * 12, 55, 5, 5, (255, 250, 214, 255)) for k in range(4)]
R(d, 0, 74, 480, 104, (24, 26, 62, 255)); cores = [(255, 201, 40), (30, 92, 190), (244, 240, 226), (208, 64, 47), (86, 178, 112)]
for fila in range(9):
    for k in range(62): c = random.choice(cores); q = .45 + fila * .05; x = k * 8 + (fila % 2) * 4 + random.uniform(-1, 1); y = 80 + fila * 11 + random.uniform(-1.5, 1.5); E(d, x, y, 3, 3, (int(206 * q), int(150 * q), int(112 * q), 255)); P(d, [(x - 4, y + 9), (x - 3, y + 3), (x + 3, y + 3), (x + 4, y + 9)], tuple(int(v * q) for v in c) + (255,))
R(d, 0, 176, 480, 26, (15, 42, 110, 255)); f = ImageFont.truetype(sys.argv[1], 15 * S)
for k, t in enumerate(['PINHAL ALTO', 'NOVA ARACA', 'ZECA LANCHES', 'VILA BELA']): d.text(((60 + k * 120) * S, 189 * S), t, font=f, fill=(255, 201, 40, 255) if k % 2 else (255, 248, 228, 255), anchor='mm')
for k in range(9): y0 = 202 + (k / 9) ** 1.5 * 206; y1 = 202 + ((k + 1) / 9) ** 1.5 * 206; d.rectangle([0, y0 * S, 480 * S, y1 * S], fill=(46, 134, 62, 255) if k % 2 else (56, 152, 72, 255))
cal = (240, 246, 232, 255); L(d, [(0, 240), (480, 240)], 2.5, cal); L(d, [(28, 240), (-10, 300)], 2.5, cal); L(d, [(452, 240), (490, 300)], 2.5, cal); L(d, [(44, 240), (26, 262), (454, 262), (436, 240)], 2, cal); E(d, 240, 352, 9, 4, cal)
R(d, GX, GY, GW, GH, (10, 14, 40, 255))
for fila in range(7):
    for k in range(48): c = random.choice(cores); x = GX + k * 8; E(d, x, GY + 6 + fila * 11, 3, 3, tuple(int(v * .20) for v in c) + (255,))
R(d, GX, GY + 74, GW, 26, (9, 25, 66, 255)); R(d, GX, GY + 100, GW, 36, (30, 92, 44, 255)); rede = (150, 162, 196, 255)
P(d, [(GX, GY), (GX + 26, GY + 18), (GX + 26, GY + 112), (GX, GY + GH)], (16, 22, 56, 255)); P(d, [(GX + GW, GY), (GX + GW - 26, GY + 18), (GX + GW - 26, GY + 112), (GX + GW, GY + GH)], (16, 22, 56, 255))
for k in range(19): x = GX + 26 + k * (GW - 52) / 18; L(d, [(GX + k * GW / 18, GY), (x, GY + 18), (x, GY + 112)], .8, rede)
for k in range(8): y = GY + 18 + k * 94 / 7; L(d, [(GX, GY + k * GH / 7), (GX + 26, y), (GX + GW - 26, y), (GX + GW, GY + k * GH / 7)], .8, rede)
for a, b in (((GX, GY - 3), (GX, GY + GH)), ((GX + GW, GY - 3), (GX + GW, GY + GH)), ((GX, GY), (GX + GW, GY))): L(d, [a, b], 8, (170, 176, 190, 255)); L(d, [(a[0] - 1, a[1] - 1), (b[0] - 1, b[1] - 1)], 5, (252, 252, 248, 255))
R(d, 0, 0, 480, 46, (8, 10, 26, 255)); R(d, 0, 46, 480, 3, (255, 201, 40, 255)); poe('fundo', i, 0, 0)

# ---------- lado aberto do gol: riscas, para enxergar a rede atras ----------
i, d = novo(360, 132)
for k in range(-12, 34): P(d, [(k * 16, 132), (k * 16 + 7, 132), (k * 16 + 73, 0), (k * 16 + 66, 0)], (255, 214, 66, 255))
poe('vao', i, 488, 0)

PELE, SOMBRA, CAB = (196, 134, 92, 255), (164, 104, 68, 255), (34, 24, 22, 255); AM, AZ, CR = (255, 201, 40, 255), (22, 60, 150, 255), (250, 248, 238, 255)
def batedor(nome, x, perna, braco, tronco=0, pe=None, y0=0):  # de costas
    i, d = novo(110, 134); q = 74 + y0
    for l in (-1, 1): jx, jy, px, py = perna[(l + 1) // 2]; L(d, [(55 + l * 8, q), (jx, jy)], 13, PELE if l > 0 else SOMBRA); L(d, [(jx, jy), (px, py)], 10, AZ if l < 0 else (30, 78, 184, 255)); E(d, px + l * 3, py + 4, 8, 5, (24, 24, 30, 255))
    P(d, [(42, q - 6), (68, q - 6), (72, q + 14), (57, q + 16), (55, q + 8), (52, q + 16), (38, q + 14)], AZ)
    for l in (-1, 1): cx, cy, mx, my = braco[(l + 1) // 2]; L(d, [(55 + tronco + l * 16, 34 + y0), (cx, cy)], 10, AM); L(d, [(cx, cy), (mx, my)], 8, PELE); E(d, mx, my, 5, 5, PELE)
    P(d, [(38 + tronco, 28 + y0), (72 + tronco, 28 + y0), (70, q), (40, q)], AM); P(d, [(66 + tronco, 28 + y0), (72 + tronco, 28 + y0), (70, q), (64, q)], (226, 168, 24, 255))
    d.text(((55 + tronco * .6) * S, (50 + y0) * S), '9', font=ImageFont.truetype(sys.argv[1], 25 * S), fill=AZ, anchor='mm'); L(d, [(55 + tronco, 28 + y0), (55 + tronco, 22 + y0)], 10, SOMBRA); E(d, 55 + tronco * 1.4, 14 + y0, 11, 13, PELE); E(d, 55 + tronco * 1.4, 11 + y0, 12, 12, CAB); poe(nome, i, x, 140)
batedor('bate0', 488, [(44, 98, 44, 122), (68, 97, 70, 121)], [(30, 50, 28, 68), (80, 50, 83, 68)])
batedor('bate1', 600, [(46, 98, 34, 112), (68, 95, 76, 120)], [(26, 44, 18, 32), (84, 54, 92, 66)], 3)
batedor('bate2', 712, [(44, 98, 42, 122), (74, 88, 92, 72)], [(22, 40, 10, 34), (84, 50, 94, 58)], -5)
batedor('bate3', 824, [(42, 96, 36, 118), (70, 96, 76, 118)], [(28, 22, 18, 5), (82, 22, 92, 5)], 0)
VE, VS, PR = (64, 196, 120, 255), (40, 150, 88, 255), (26, 28, 36, 255); PC = (222, 170, 128, 255)
def goleiro(nome, x, fn): i, d = novo(120, 104); fn(d); poe(nome, i, x, 280)
def rosto(d, x, y): E(d, x, y, 10, 11, PC); E(d, x, y - 5, 10.5, 7, (96, 60, 34, 255)); E(d, x - 4, y + 1, 1.4, 1.8, PR); E(d, x + 4, y + 1, 1.4, 1.8, PR); L(d, [(x - 3, y + 6), (x + 3, y + 6)], 1.2, (140, 70, 56, 255))
def parado(k):
    def f(d):
        a = 3 if k else 0
        for l in (-1, 1): L(d, [(60 + l * 8, 62), (60 + l * (17 + a), 78), (60 + l * (15 + a), 96)], 10, PR if l < 0 else (40, 42, 54, 255)); E(d, 60 + l * (18 + a), 98, 8, 4.5, (240, 240, 240, 255)); L(d, [(60 + l * 14, 32), (60 + l * 30, 44 - a * 2), (60 + l * 40, 34 - a * 3)], 9, VE if l < 0 else VS); E(d, 60 + l * 41, 31 - a * 3, 7, 7, CR)
        P(d, [(44, 26), (76, 26), (73, 64), (47, 64)], VE); P(d, [(70, 26), (76, 26), (73, 64), (67, 64)], VS); rosto(d, 60, 16)
    return f
goleiro('gol0', 488, parado(0)); goleiro('gol1', 610, parado(1))
def voa(d):  # esticado para a direita
    L(d, [(44, 62), (24, 70), (6, 66)], 10, PR); L(d, [(42, 68), (26, 84), (8, 88)], 10, (40, 42, 54, 255)); E(d, 5, 65, 5, 8, CR); E(d, 6, 90, 5, 8, CR); P(d, [(38, 56), (76, 36), (86, 54), (46, 76)], VE); L(d, [(78, 40), (96, 28), (108, 20)], 9, VE); L(d, [(82, 50), (100, 42), (112, 34)], 9, VS); E(d, 110, 17, 7, 7, CR); E(d, 114, 32, 7, 7, CR); rosto(d, 90, 34)
goleiro('gol2', 732, voa)
def pega(d):
    for l in (-1, 1): L(d, [(60 + l * 7, 66), (60 + l * 11, 82), (60 + l * 9, 97)], 10, PR if l < 0 else (40, 42, 54, 255)); E(d, 60 + l * 12, 99, 8, 4.5, (240, 240, 240, 255))
    P(d, [(44, 28), (76, 28), (73, 66), (47, 66)], VE); P(d, [(70, 28), (76, 28), (73, 66), (67, 66)], VS); rosto(d, 60, 17)
    for l in (-1, 1): L(d, [(60 + l * 15, 34), (60 + l * 24, 50), (60 + l * 9, 54)], 9, VE if l < 0 else VS); E(d, 60 + l * 10, 54, 7, 7, CR)
goleiro('gol3', 854, pega)

i, d = novo(32, 32); E(d, 16, 16, 15, 15, (120, 126, 140, 255)); E(d, 15.4, 15.2, 14, 14, (252, 252, 250, 255)); P(d, [(16 + 5.6 * math.sin(k * 2 * math.pi / 5), 16 - 5.6 * math.cos(k * 2 * math.pi / 5)) for k in range(5)], PR)
for k in range(5): a = k * 2 * math.pi / 5; L(d, [(16 + 5.6 * math.sin(a), 16 - 5.6 * math.cos(a)), (16 + 10 * math.sin(a), 16 - 10 * math.cos(a))], 1.4, PR); E(d, 16 + 12.4 * math.sin(a), 16 - 12.4 * math.cos(a), 2.6, 2.6, PR)
poe('bola', i, 976, 0)
i, d = novo(64, 64)
for r, c in ((29, PR), (28, (255, 72, 58, 255)), (21, PR), (20, (0, 0, 0, 0))): E(d, 32, 32, r, r, c)
for k in range(4): a = k * math.pi / 2; L(d, [(32 + 12 * math.cos(a), 32 + 12 * math.sin(a)), (32 + 31 * math.cos(a), 32 + 31 * math.sin(a))], 5, (255, 72, 58, 255))
E(d, 32, 32, 4, 4, (255, 255, 255, 255)); poe('mira', i, 856, 0)
i, d = novo(16, 16); R(d, 0, 0, 16, 16, (255, 255, 255, 255)); poe('cor', i, 928, 0)
i, d = novo(16, 16); E(d, 8, 8, 7.4, 7.4, (255, 255, 255, 255)); poe('ponto', i, 948, 0)
i, d = novo(48, 16); E(d, 24, 8, 23, 7, (20, 60, 30, 255)); poe('sombra', i, 928, 72)

# ---------- letras ----------
f = ImageFont.truetype(sys.argv[1], 34 * S); x, y = 2, 412
for c in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!/:+-ÃÇÉ':
    w = int(math.ceil(f.getlength(c) / S)) + 2; i, d = novo(w, 48); d.text((S, 38 * S), c, font=f, fill=(255, 255, 255, 255), anchor='ls')
    if x + w + 2 > W: x, y = 2, y + 50
    poe('l%d' % ord(c), i, x, y); x += w + 3
s = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../platform/android/app/src/main/assets/media/cidade/')
folha.save(s + 'fliper.png', optimize=True); open(s + 'fliper.txt', 'w').write('\n'.join('%s %d %d %d %d' % t for t in tab) + '\n'); print(folha.size, os.path.getsize(s + 'fliper.png'), y + 50, len(tab))
