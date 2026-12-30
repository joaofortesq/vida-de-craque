#!/usr/bin/env python3
"""Cria os clubes ficticios do Vida de Craque: nomes, elencos, escudos e uniformes. Tudo desenhado aqui, sem marca real."""
import json, math, pathlib, random, sqlite3, subprocess
from PIL import Image, ImageDraw
raiz = pathlib.Path(__file__).resolve().parent.parent
base = raiz / 'platform/android/app/src/main/assets/databases/default'
(base / 'clubes').mkdir(exist_ok=True)
AM, AZ, VM, VD, PR, BR, LJ, GR, CE, VI = '#ffc928', '#1746b5', '#d0402f', '#1f8a4c', '#15161c', '#f4f1e6', '#e8742c', '#7a1f2b', '#6fb7e8', '#5b2f8f'
# Nome, sigla e cores saem do universo (carreira/js/universo.js). So os oito clubes que ja entram em campo passam por aqui.
# id: nome, sigla, camisa, detalhe, calcao, meia, padrao, reserva (camisa, calcao), forma do escudo
FORMA = {1: 'escudo', 2: 'redondo', 3: 'losango', 4: 'escudo', 5: 'redondo', 6: 'losango', 7: 'escudo', 8: 'redondo'}
C = {}
for c in sorted((c for c in json.loads(subprocess.check_output(['node', str(raiz / 'ferramentas/universo.mjs'), '--json']))['clubes'] if 'antigo' in c), key=lambda c: c['antigo']['num']):
    casa, fora, n = c['uniformes']['casa'].split(), c['uniformes']['fora'].split(), c['antigo']['num']
    C[n] = (c['antigo'].get('banco', c['completo']), c['sigla'], *casa[:5], (fora[0], fora[2]), FORMA[n])
N = 1024
FR, TR, LARG = (105, 402), (617, 914), 297        # corpo da camisa: frente e costas
ALT, CAL, MEI = 420, (418, 578), (586, 768)       # barra da camisa, calcao e meias
def molde(ombro=(0, 170)):
    m = Image.new('L', (N, N), 0); d = ImageDraw.Draw(m)
    for x0 in (0, 512): d.rectangle([x0, 0, x0 + 511, 180], fill=255)
    for a, b in (FR, TR): d.rectangle([a, 0, b, CAL[1]], fill=255)
    d.rectangle([0, MEI[0], 552, MEI[1]], fill=255); return m
def uniforme(cam, det, cal, meia, pad, arq):
    im = Image.new('RGB', (N, N), cam); d = ImageDraw.Draw(im)
    for a, b in (FR, TR):
        if pad == 'listras':
            for i in range(0, 7, 2): d.rectangle([a + 21 + i * 42.4, 0, a + 21 + (i + 1) * 42.4, ALT], fill=det)
        if pad == 'faixa': d.rectangle([a, 200, b, 262], fill=det)
        if pad == 'diagonal': d.polygon([(a, 90), (a, 170), (b, 400), (b, 320)], fill=det)
        if pad == 'metade': d.rectangle([(a + b) // 2, 0, b, ALT], fill=det)
        if pad == 'aros':
            for y in range(110, ALT, 104): d.rectangle([a, y, b, y + 48], fill=det)
        c = (a + b) // 2
        d.pieslice([c - 48, -52, c + 48, 48], 0, 180, fill=det if pad != 'liso' or det != cam else PR)
        d.rectangle([a, CAL[0], b, CAL[1]], fill=cal); d.rectangle([a, CAL[1] - 16, b, CAL[1]], fill=det if det != cal else cam)
    for x in (0, 494, 512, 1006): d.rectangle([x, 0, x + 17, 180], fill=det)
    d.rectangle([0, MEI[0], 552, MEI[1]], fill=meia); d.rectangle([0, MEI[0] + 14, 552, MEI[0] + 40], fill=det if det != meia else cam)
    s = Image.new('RGBA', (N, N), (0, 0, 0, 255)); s.paste(im, (0, 0), molde()); s.save(arq, optimize=False)
def escudo(sig, a, b, forma, arq):
    S = 512; im = Image.new('RGBA', (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    def f(m, cor):
        if forma == 'redondo': d.ellipse([20 + m, 20 + m, S - 20 - m, S - 20 - m], fill=cor)
        elif forma == 'losango': d.polygon([(256, 8 + m * 1.4), (S - 28 - m * 1.4, 256), (256, S - 8 - m * 1.4), (28 + m * 1.4, 256)], fill=cor)
        else: d.polygon([(56 + m, 30 + m), (S - 56 - m, 30 + m), (S - 56 - m, 270)] + [(256 + (200 - m) * math.cos(t), 270 + (214 - m) * math.sin(t)) for t in [i * math.pi / 24 for i in range(25)]] + [(56 + m, 270)], fill=cor)
    f(0, PR if a == BR else BR); f(16, a); f(44, b); f(58, a)
    c, r = (256, 262), 92; bo = BR if a != BR else b
    d.ellipse([c[0] - r, c[1] - r, c[0] + r, c[1] + r], fill=bo)
    p = lambda q, g, x, y: [(x + q * math.cos(g + k * math.tau / 5), y + q * math.sin(g + k * math.tau / 5)) for k in range(5)]
    e = PR if a != PR else LJ; d.polygon(p(34, -math.pi / 2, *c), fill=e)
    for k in range(5):
        t = -math.pi / 2 + k * math.tau / 5; d.line([(c[0] + 34 * math.cos(t), c[1] + 34 * math.sin(t)), (c[0] + 86 * math.cos(t), c[1] + 86 * math.sin(t))], fill=e, width=9)
    im.resize((128, 128), Image.LANCZOS).save(arq)
rgb = lambda h: ', '.join(str(int(h[i:i + 2], 16)) for i in (1, 3, 5))
R = random.Random(2027)
P = 'João Pedro Lucas Mateus Rafael Bruno Caio Diego Felipe Gustavo Henrique Igor Jonas Kauã Leandro Murilo Natan Otávio Paulo Renan Samuel Thiago Vitor Wesley Yuri André Breno Danilo Everton Fábio Gabriel Hugo Ivan Jean Kleber Luan Marcos Nicolas Ruan Tales'.split()
S = 'Silva Souza Moraes Teixeira Barbosa Rocha Nunes Peixoto Farias Queiroz Lopes Amaral Batista Cardoso Duarte Esteves Figueira Godoy Leme Macedo Nogueira Pacheco Rezende Sampaio Tavares Vargas Xavier Zanetti Bueno Camargo Dantas Freitas Guedes Prado Siqueira Toledo Assis Brito Cunha Franco'.split()
con = sqlite3.connect(base / 'database.sqlite'); con.text_factory = bytes; q = con.execute
q('delete from leagues where id > 1'); q('delete from countries where id > 1')
q("update regions set name='América do Sul'"); q("update countries set name='Brasil'")
q("update leagues set name='Copa Nova Araçá', country_id=1, logo_url='clubes/copa.png' where id=1")
usados = set()
for i, (nome, sig, cam, det, cal, meia, pad, (rc, rs), forma) in C.items():
    b = f'clubes/{sig.lower()}'
    uniforme(cam, det, cal, meia, pad, base / f'{b}_kit_01.png'); uniforme(rc, cam if cam != rc else det, rs, rc, 'liso', base / f'{b}_kit_02.png'); escudo(sig, cam, det, forma, base / f'{b}_logo.png')
    q('update teams set league_id=1,name=?,shortname=?,logo_url=?,kit_url=?,color1=?,color2=? where id=?', (nome, sig, f'{b}_logo.png', b, rgb(cam), rgb(det), i))
    for (pid,) in q('select id from players where team_id=? order by formationorder', (i,)).fetchall():
        while True:
            n = (R.choice(P), R.choice(S))
            if n not in usados: usados.add(n); break
        q('update players set firstname=?,lastname=?,age=?,skincolor=?,hairstyle=?,haircolor=? where id=?', (*n, R.randint(17, 31), R.choices([1, 2, 3, 4], [2, 3, 3, 2])[0], R.choice(['short01', 'short02', 'medium01', 'medium02', 'bald', 'short01', 'short02']), R.choices(['black', 'brown', 'darkblonde', 'blonde'], [7, 4, 1, 1])[0], pid))
escudo('COP', AM, AZ, 'escudo', base / 'clubes/copa.png')
con.commit(); con.execute('vacuum'); con.close(); print('8 clubes,', len(usados), 'jogadores')
