#!/usr/bin/env python3
"""Texturas do atleta: tecido e pele em tom neutro, moldes das pecas, letras e as 10 cabecas (rosto + fios num atlas).
O motor pinta depois: cor da pele, do cabelo e do uniforme sao parametros. Fonte: Microsoft Rocketbox (MIT). Letras: DejaVu Sans.
uso: texturas.py <pasta com as texturas ja separadas (corpo_c, corpo_n, *_c, *_o)> <mascara das pecas> <pasta das mascaras de cabelo> [outra]"""
import sys, pathlib, numpy as np, scipy.ndimage as nd
from PIL import Image, ImageDraw, ImageFont
O = pathlib.Path(sys.argv[1]); HM = [pathlib.Path(p) for p in sys.argv[3:]] + [O]
D = pathlib.Path(__file__).resolve().parents[2] / 'platform/android/app/src/main/assets/media/atleta'; D.mkdir(parents=True, exist_ok=True)
K = 2.6; LU = np.array([.3, .6, .1]); lin = lambda a: np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4)
raiz = lambda a: (np.sqrt(np.clip(a, 0, 1)) * 255 + .5).astype(np.uint8)
le = lambda p, n, m='RGB': np.asarray(Image.open(p).convert(m).resize((n, n), Image.LANCZOS)).astype(float) / 255
# ---------- corpo ----------
N = 1024; c = le(O / 'corpo_c.webp', N); m = le(sys.argv[2], N); L = lin(c); gar = np.clip(m.sum(2), 0, 1); yy, xx = np.mgrid[0:N, 0:N] / N; bx = np.minimum(xx, 1 - xx)

# a malha diz o que e pele (braco, mao e coxa fora do pano) e o que e chuteira
def folha():
    b = (D / 'atleta.bin').read_bytes(); o = 16 + 24 * 40; nv, ni = np.frombuffer(b, '<i4', 2, o); v = np.frombuffer(b, '<f4', nv * 17, o + 8).reshape(-1, 17); t = np.frombuffer(b, '<u4', ni, o + 8 + nv * 68).reshape(-1, 3); f = Image.new('L', (N, N), 0); d = ImageDraw.Draw(f)
    for k in t:
        w = {}
        for q in k:
            for z in range(3): w[int(v[q, 11 + z])] = w.get(int(v[q, 11 + z]), 0) + v[q, 14 + z]
        z = max(w, key=w.get); c = 128 if z in (18, 19, 22, 23) else 255; p = [tuple(v[q, 6:8] * N) for q in k]; d.polygon(p, fill=c, outline=c)
    return np.asarray(f)
fo = folha(); topo = (yy < .07) & (bx > .285); m[..., 1] = np.where(topo & (fo > 0), 1, m[..., 1]); gar = np.clip(m.sum(2), 0, 1); L[topo] = lin(np.array(200 / 255.)); m[fo == 128] = 0; gar = np.clip(m.sum(2), 0, 1); pele = (fo == 255) & (gar < .5); sapato = (fo == 128) & (gar < .5); print('pele', pele.mean().round(3), 'chuteira', sapato.mean().round(3))
bom = nd.binary_erosion(pele, iterations=3) & (c.max(2) > .16)
ref = np.median(L[bom], 0); print('pele do corpo', ref)
rel = np.ones_like(L); s = nd.distance_transform_edt(~bom, return_distances=False, return_indices=True); rel = (L / ref / K)[s[0], s[1]]
pano = np.repeat((L @ LU)[..., None], 3, 2) / lin(np.array(200 / 255.)); cz = L @ LU; cz = cz / np.percentile(cz[sapato], 90) if sapato.any() else cz
base = np.where(pele[..., None], rel, np.where(gar[..., None] > .5, np.clip(pano, 0, 1.6) / 1.6, np.clip(cz, 0, 1.6)[..., None] / 1.6)); vazio = ~(pele | (gar > .5) | sapato)
i = nd.distance_transform_edt(vazio, return_distances=False, return_indices=True); base = base[i[0], i[1]]; Image.fromarray(raiz(base)).save(D / 'corpo.jpg', quality=92)
pl = pele[i[0], i[1]] & (gar < .5); mo = np.dstack([m[..., 0] > .5, m[..., 1] > .5, m[..., 2] > .5]); mo = mo[i[0], i[1]]
Image.fromarray((np.dstack([*(mo[..., k] for k in range(3)), pl]) * 255).astype(np.uint8), 'RGBA').save(D / 'molde.png', optimize=True)
n = le(O / 'corpo_n.webp', N)[..., :2] * 2 - 1; nz = np.sqrt(np.clip(1 - (n ** 2).sum(2), .05, 1)); Image.fromarray(((np.dstack([n, nz]) * .5 + .5) * 255).astype(np.uint8)).save(D / 'relevo.jpg', quality=88)
# letras e numeros das costas: folha propria, branca, que o motor pinta com a cor do clube
F = '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'; g = Image.new('L', (512, 256), 0)
def poe(t, x, y, w, h):
    q = Image.new('L', (900, 900), 0); e = ImageDraw.Draw(q); f = ImageFont.truetype(F, 400); e.text((100, 100), t, font=f, fill=255); q = q.crop((*q.getbbox()[:1], 0, q.getbbox()[2], 900)); topo, pe = ImageFont.truetype(F, 400).getbbox('H')[1] + 100 - 6, ImageFont.truetype(F, 400).getbbox('H')[3] + 100 + 6
    H = h - 6; q = q.crop((0, topo, q.width, pe + 40 * (t == 'Q'))); q = q.resize((max(4, min(w - 6, round(q.width * H / (pe - topo)))), H), Image.LANCZOS); g.paste(q, (x + (w - q.width) // 2, y + 3)); return q.width
for k in range(26): poe(chr(65 + k), k % 13 * 39, k // 13 * 40, 39, 40)
for k in range(10): poe(str(k), k % 5 * 102, 80 + k // 5 * 88, 102, 88)
Image.fromarray(np.dstack([np.full((256, 512, 3), 255, np.uint8), np.asarray(g)]), 'RGBA').save(D / 'letras.png', optimize=True)
# fios soltos pintados na testa destas duas cabecas: cobre com a pele logo abaixo
def testa(L):
    n = len(L); y, x = np.mgrid[0:n, 0:n] / n; w = np.clip(1 - np.maximum(abs(x - .512) / .115, abs(y - .188) / .036), 0, 1); w = np.clip(w * 3, 0, 1)[..., None]; r = int(.232 * n); L += w * (nd.gaussian_filter1d(L[r - 3:r + 4].mean(0), n * .012, axis=0)[None] - L)
# ---------- cabecas ----------
for h in 'Sports_Male_02 Male_Child_01 Male_Adult_01 Male_Adult_04 Male_Adult_06 Male_Adult_16 Male_Adult_10 Sports_Male_03 Male_Adult_11 Male_Adult_12'.split():
    n = 512; L = lin(le(O / f'{h}_c.webp', n))
    if h in ('Male_Adult_04', 'Sports_Male_03'): testa(L)
    hp = next((p / f'{h}_h.png' for p in HM if (p / f'{h}_h.png').exists()), None); M = le(hp, n, 'L') if hp else np.zeros((n, n))
    yy, xx = (np.mgrid[0:n, 0:n] + .5) / n; olho = ((yy > .64) & (xx < .16)) | ((yy > .83) & (xx < .37)); M = M * ~olho
    pt = np.concatenate([L[a:b, e:f].reshape(-1, 3) for a, b, e, f in ((150, 165, 225, 285), (215, 235, 190, 215), (215, 235, 297, 322))]); ref = np.median(pt, 0); lu = L @ LU; HL = (lu * M).sum() / max(M.sum(), 1)
    fio = np.clip(lu / max(HL, 1e-3), .2, 2.6)[..., None] * .95 / K; a, b = (1 - M[..., None]) * .4, M[..., None] * .02; cor = (L / ref / K * a + fio * b) / (a + b); cor[olho] = L[olho] * .42; al = np.where(olho, 1., .8 - .2 * M)
    at = np.zeros((n, n * 2, 4), np.uint8); at[:, :n] = np.dstack([raiz(cor), (al * 255).astype(np.uint8)]); op = O / f'{h}_o.webp'
    if op.exists():
        im = np.asarray(Image.open(op).convert('RGBA').resize((n, n), Image.LANCZOS)).astype(float) / 255; l2 = lin(im[..., :3]) @ LU; q = np.clip(l2 / max(HL, 1e-3), .25, 2.6) * .95 / K; at[:, n:] = np.dstack([raiz(np.repeat(q[..., None], 3, 2)), (np.clip(im[..., 3] * 1.15, 0, 1) * .6 * 255).astype(np.uint8)])
    else: at = at[:, :n]
    Image.fromarray(at, 'RGBA').save(D / f'{h}.png', optimize=True); print(h, 'pele', ref.round(3), 'fio', round(HL, 4), 'mascara', bool(hp))
