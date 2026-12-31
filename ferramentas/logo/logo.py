"""Logo do Vida de Craque: o garoto de costas entre a cidade e o estadio. Desenho proprio, GPL v3.
python3 ferramentas/logo/logo.py    (precisa de rsvg-convert e Pillow) refaz os icones do Android, do PC e da tela inicial"""
import math,subprocess
N,A,O,C,V,T='#0f2a6e','#1746b5','#ffc928','#fff8e4','#1f8a4c','#e8742c'
def bola(x,y,r,cor=C,lin=N,w=None):
    w=w or r*.07; p=lambda q,a:(x+q*math.cos(a),y+q*math.sin(a)); s=f'<circle cx="{x}" cy="{y}" r="{r}" fill="{cor}"/><clipPath id="b{int(x)}{int(y)}"><circle cx="{x}" cy="{y}" r="{r}"/></clipPath><g clip-path="url(#b{int(x)}{int(y)})" stroke="{lin}" stroke-width="{w}" stroke-linejoin="round">'
    c=[p(r*.36,-math.pi/2+k*math.tau/5) for k in range(5)]
    P=lambda l:'<polygon points="'+' '.join(f'{a:.1f},{b:.1f}' for a,b in l)+f'" fill="{lin}"/>'
    s+=P(c)
    for k in range(5):
        a=-math.pi/2+k*math.tau/5; q=p(r*.72,a); s+=f'<line x1="{c[k][0]:.1f}" y1="{c[k][1]:.1f}" x2="{q[0]:.1f}" y2="{q[1]:.1f}"/>'
        s+=P([q,p(r*.9,a-.36),p(r*1.2,a-.64),p(r*1.2,a+.64),p(r*.9,a+.36)])
        n=a+math.tau/5; s+='<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f"/>'%(*p(r*.92,a+.36),*p(r*.92,n-.36))
    return s+f'</g><circle cx="{x}" cy="{y}" r="{r-w/2}" fill="none" stroke="{lin}" stroke-width="{w}"/>'
def predios(base,cor,jan,l):
    s=''
    for x,w,h,js in l:
        s+=f'<rect x="{x}" y="{base-h}" width="{w}" height="{h+4}" fill="{cor}"/>'
        for i,j in js: s+=f'<rect x="{x+w*(.2+.36*i)}" y="{base-h+18+j*30}" width="{w*.24}" height="15" fill="{jan}"/>'
    return s
def refletor(x,y,h,cor,e=1):
    return f'<path d="M{x-5*e} {y}L{x-3*e} {y-h}H{x+3*e}L{x+5*e} {y}Z" fill="{cor}"/><rect x="{x-24*e}" y="{y-h-26*e}" width="{48*e}" height="{28*e}" rx="4" fill="{cor}"/>'+''.join(f'<circle cx="{x+(i-1)*14*e}" cy="{y-h-12*e}" r="{5*e}" fill="{O}"/>' for i in range(3))
W=[(0,0),(1,1),(0,2)]
# 2. O garoto de costas, bola debaixo do braco, entre a cidade e o estadio
b=f'<linearGradient id="d" x2="0" y2="1"><stop offset="0" stop-color="{N}"/><stop offset=".45" stop-color="#5b3f8f"/><stop offset=".8" stop-color="{T}"/></linearGradient><rect x="-140" y="-140" width="792" height="792" fill="url(#d)"/><circle cx="256" cy="250" r="168" fill="{C}" opacity=".32"/>'
b+=predios(400,A,O,[(-140,72,230,[]),(-64,66,150,[]),(0,60,190,W),(54,56,128,[(0,0),(1,1)]),(104,48,84,[(1,0)])])
b+=f'<path d="M338 400V326Q430 286 512 300L652 340V400Z" fill="{A}"/><path d="M338 344Q430 306 512 318L652 356V368L512 330Q430 318 338 356Z" fill="{O}"/>'+refletor(372,330,96,A,.9)+refletor(470,310,120,A,1)
b+=f'<rect x="-140" y="398" width="792" height="254" fill="{V}"/><path d="M-140 398H652V410H-140Z" fill="{C}" opacity=".85"/>'
b+=f'''<path d="M212 384L199 652H243L257 420L271 652H315L302 384Z" fill="#7a4a2c"/><path d="M190 350H324L330 452H266L257 410L248 452H184Z" fill="{N}"/>
<path d="M186 196Q152 206 144 246L128 346L160 354L184 276ZM328 196Q360 206 368 246L382 326L350 334L330 276Z" fill="#7a4a2c"/>
<path d="M222 180L176 200Q150 212 144 250L138 282L178 292L188 262L186 372H328L326 262L336 292L376 282L370 250Q364 212 338 200L292 180Q257 200 222 180Z" fill="{O}"/><path d="M222 180Q257 202 292 180L298 184Q257 214 216 184Z" fill="{N}"/>
<ellipse cx="143" cy="356" rx="19" ry="23" fill="#7a4a2c"/><ellipse cx="210" cy="120" rx="10" ry="15" fill="#7a4a2c"/><ellipse cx="304" cy="120" rx="10" ry="15" fill="#7a4a2c"/><rect x="238" y="140" width="38" height="50" rx="10" fill="#6b3f25"/><ellipse cx="257" cy="112" rx="45" ry="50" fill="#7a4a2c"/><path d="M208 118Q200 48 257 46Q314 48 306 118Q300 148 280 150H234Q214 148 208 118Z" fill="#17110d"/>'''
b+=f'<text x="257" y="330" font-family="Archivo Black" font-size="112" text-anchor="middle" fill="{N}">10</text>'+bola(372,346,50)+f'<path d="M352 300Q392 290 400 318L398 372L382 376L378 330Q366 318 350 326Z" fill="#7a4a2c"/>'


from PIL import Image, ImageDraw
import pathlib, tempfile
R = pathlib.Path(__file__).resolve().parents[2]; RES = R / 'platform/android/app/src/main/res'
def tira(vb):  # vb: quadrado do desenho
    with tempfile.TemporaryDirectory() as t:
        open(t + '/a.svg', 'w').write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{vb}">{b}</svg>'); subprocess.run(['rsvg-convert', '-w', '1536', t + '/a.svg', '-o', t + '/a.png'], check=True); return Image.open(t + '/a.png').convert('RGBA')
cheia = tira('0 0 512 512'); m = Image.new('L', cheia.size); ImageDraw.Draw(m).rounded_rectangle([0, 0, 1535, 1535], 330, fill=255); redonda = cheia.copy(); redonda.putalpha(m)
r = lambda im, t: im.resize((t, t), Image.LANCZOS)
folga = tira('-128 -128 768 768')  # o Android recorta o icone: sobra desenho em volta
for d, t in dict(mdpi=48, hdpi=72, xhdpi=96, xxhdpi=144, xxxhdpi=192).items():
    r(redonda, t).save(RES / f'mipmap-{d}/ic_launcher.png'); r(folga, t * 108 // 48).convert('RGB').save(RES / f'mipmap-{d}/ic_fundo.png')
r(redonda, 256).save(RES / 'drawable/logo.png'); r(redonda, 512).save(R / 'platform/pc/app/icone.png')
redonda.resize((256, 256), Image.LANCZOS).save(R / 'platform/pc/app/icone.ico', sizes=[(x, x) for x in (16, 24, 32, 48, 64, 128, 256)])
r(redonda, 420).save(R / 'platform/android/app/src/main/assets/carreira/logo.webp', quality=88)
