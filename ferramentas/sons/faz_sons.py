#!/usr/bin/env python3
"""Monta os sons de ambiente. Uso: faz_sons.py <pasta public/sounds do pacote game-sound-effects> <raiz do repositorio>
Gravacoes CC0 (Kenney, OpenGameArt e Freesound), reunidas no pacote npm game-sound-effects. O "uuh" da torcida e sintetizado aqui."""
import os, subprocess, sys, wave
import numpy as np
from scipy.signal import butter, sosfilt
P, R = sys.argv[1], sys.argv[2]
A = os.path.join(R, 'platform/android/app/src/main/assets')
W, M = os.path.join(A, 'carreira/sons'), os.path.join(A, 'media/sounds')
os.makedirs(W, exist_ok=True)
SR = 32000
rng = np.random.default_rng(7)
onde = {f[:-4]: os.path.join(d, f) for d, _, l in os.walk(P) for f in l if f.endswith('.mp3')}

def le(n, sr=SR):
    f = onde.get(n, n)
    return np.frombuffer(subprocess.check_output(['ffmpeg', '-loglevel', 'error', '-i', f, '-ac', '1', '-ar', str(sr), '-f', 'f32le', '-']), np.float32).astype(np.float64)
def filtra(x, tipo, f, sr=SR): return sosfilt(butter(2, f, tipo, fs=sr, output='sos'), x)
def nivel(x, db):
    x = x * 10 ** (db / 20) / (np.sqrt(np.mean(x ** 2)) + 1e-9)
    return np.tanh(x * 1.0) if np.abs(x).max() > .97 else x
def laco(x, sr=SR, junta=1.2, corta=.35):
    """emenda o fim no comeco, sem estalo"""
    x = x[int(corta * sr):len(x) - int(corta * sr)]; n = int(junta * sr); t = np.linspace(0, np.pi / 2, n)
    r = x[:-n].copy(); r[:n] = r[:n] * np.sin(t) + x[-n:] * np.cos(t); return r
def ajusta(x, n): return np.resize(x, n)
def soma(*l):
    n = max(len(x) for x, _ in l); return sum(ajusta(x, n) * g for x, g in l)
def ogg(nome, x, q=1):
    f = os.path.join(W, nome + '.ogg')
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'libvorbis', '-q:a', str(q), '-map_metadata', '-1', f], input=x.astype(np.float32).tobytes(), check=True)
    print(f'{nome:12} {len(x) / SR:5.1f}s {os.path.getsize(f) // 1024:4d} KB')
def wav(nome, x, sr=22050):
    f = os.path.join(M, nome + '.wav'); x = np.clip(x, -1, 1); d = np.repeat((x * 32000).astype('<i2'), 2)
    with wave.open(f, 'wb') as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(sr); w.writeframes(d.tobytes())
    print(f'{nome:12} {len(x) / sr:5.1f}s {os.path.getsize(f) // 1024:4d} KB (campo)')

# ---- cidade e lugares: fundos continuos ----
rua = laco(le('traffic-1')); rua = filtra(rua, 'lowpass', 3200)
ogg('rua', nivel(rua, -24))
ogg('vozes', nivel(laco(le('crowd-1')), -23))
ogg('passaros', nivel(filtra(laco(le('forest-3')), 'highpass', 350), -26))
ogg('grilos', nivel(laco(le('crickets-2')), -29))
ogg('vento', nivel(laco(le('wind-4')), -26))
ogg('motor', nivel(filtra(laco(le('fridge-3')), 'highpass', 60), -28))      # geladeira, balcao refrigerado
ogg('ar', nivel(filtra(laco(le('fridge-1')), 'lowpass', 900), -30))         # ar condicionado
ogg('fritura', nivel(laco(le('frying_sizzle-4')), -28))
ogg('agua', nivel(laco(le('water_flow-2'), junta=.8), -26))
ogg('diesel', nivel(filtra(laco(le('generator-2')), 'lowpass', 1400), -26)) # onibus parado
# ---- toques avulsos ----
for nome, orig in {'louca': ['dishes-1', 'dishes-2', 'dishes-3', 'dishes-4'], 'caixa': ['cash-1'], 'porta': ['doorbell-1'], 'ferro': ['clang-1', 'clang-2', 'clang-3'], 'telefone': ['phone_ring-3'], 'teclado': ['typing-1'], 'sino': ['bell-1', 'bell-3'], 'pagina': ['page_turn-1', 'page_turn-4'], 'riso': ['laugh-1', 'laugh-2'], 'pingo': ['drip-3', 'drip-4'], 'tesoura': ['scissors-1', 'scissors-2', 'scissors-3'], 'cao': ['dog-1', 'dog-3'], 'buzina': ['car_horn-1'], 'campainha': ['bicycle_bell-1'], 'passaro': ['bird-1', 'bird-2', 'bird-4'], 'relogio': ['clock_tick-2'], 'aviso': ['chime-1', 'chime-3'], 'gole': ['drink-1'], 'mastiga': ['eat-1', 'eat-4']}.items():
    for i, o in enumerate(orig):
        x = le(o)[:int(5 * SR)]; f = int(.03 * SR); x[-f:] *= np.linspace(1, 0, f); ogg(nome + str(i), x * .7 / (np.abs(x).max() + 1e-9))

# ---- campo: torcida e treino ----
S2 = 22050
def camadas(x, n, seg, sr=S2):
    """muita gente: a mesma gravacao em varias alturas e tempos"""
    N = int(seg * sr); r = np.zeros(N)
    for k in range(n):
        v = rng.uniform(.8, 1.25); y = np.interp(np.arange(0, len(x) - 1, v), np.arange(len(x)), x); r += np.roll(ajusta(y, N), rng.integers(N)) * rng.uniform(.6, 1)
    return r
vozes = laco(le('crowd-1', S2), S2)
gente = camadas(vozes, 14, 11)
wav('estadio', nivel(laco(filtra(gente, 'lowpass', 3800, S2), S2, .9, .05), -19))                   # murmurio de estadio cheio
wav('varzea', nivel(laco(soma((nivel(ajusta(vozes, 11 * S2), -24), 1), (nivel(ajusta(laco(le('wind-4', S2), S2), 11 * S2), -27), 1)), S2, .9, .05), -21))
wav('treino', nivel(filtra(laco(le('wind-4', S2), S2), 'highpass', 90, S2), -27))
def env(n, sobe, fica, desce, sr=S2):
    t = np.arange(n) / sr; return np.clip(t / sobe, 0, 1) ** .7 * np.where(t < fica, 1, np.exp(-(t - fica) / desce))
n = int(6.5 * S2); palmas = le('applause-1', S2); antigo = le(os.path.join(M, 'crowd02.wav'), S2)
grito = nivel(ajusta(antigo, n), -14) + nivel(camadas(vozes, 20, 6.5), -17) + nivel(filtra(ajusta(palmas, n), 'highpass', 500, S2), -22)
g = grito * env(n, .16, 2.6, 1.3); g[-2205:] *= np.linspace(1, 0, 2205); wav('grito', np.tanh(g * 1.25) * .95)
def coro(f1, f2, formantes, seg, gentes=70):
    """vogal cantada por muita gente ao mesmo tempo, com a altura caindo"""
    N = int(seg * S2); r = np.zeros(N); t = np.arange(N) / S2
    for k in range(gentes):
        a = rng.uniform(0, .16); d = rng.uniform(.75, 1.25); alt = rng.choice([1, 1, 1, 1.9]) * rng.uniform(.82, 1.2)
        f = alt * (f1 + (f2 - f1) * np.clip((t - a) / d, 0, 1) ** 1.3) * (1 + .012 * np.sin(2 * np.pi * rng.uniform(4, 7) * t + rng.uniform(0, 6)))
        fase = 2 * np.pi * np.cumsum(f) / S2; v = sum(np.sin(h * fase + rng.uniform(0, 6)) / h for h in range(1, 14)) + rng.normal(0, .35, N)
        r += v * np.clip((t - a) / .09, 0, 1) * np.exp(-np.maximum(0, t - a - d * .55) / .32)
    return sum(filtra(r, 'bandpass', [f * .8, f * 1.25], S2) * p for f, p in formantes)
u = coro(235, 150, [(360, 1), (820, .55), (2300, .10)], 2.1); m = nivel(camadas(vozes, 16, 2.1), -26); u = nivel(u, -17) + m * env(len(u), .1, 1.0, .5); u[-2205:] *= np.linspace(1, 0, 2205); wav('uuh', np.tanh(u * 1.1))
p = nivel(ajusta(palmas, int(3.2 * S2)), -20) * env(int(3.2 * S2), .3, 1.4, .8); p[-2205:] *= np.linspace(1, 0, 2205); wav('palmas', p)
