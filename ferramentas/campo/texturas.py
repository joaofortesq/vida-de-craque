# Texturas do campo feitas aqui, sem foto nem marca de terceiros. Uso: python3 ferramentas/campo/texturas.py
#   grama.png  512x512, emenda em volta, 1,92 m: R claridade da grama, G inclinacao da folha, B claridade da terra, A tufo ou falha
#   bola.png   768x512, seis faces de cubo de 256: 12 pentagonos e 20 hexagonos; bola_n.png: relevo das costuras
import numpy as np, math
from PIL import Image, ImageDraw
SAI='platform/android/app/src/main/assets/media/campo/'
rng=np.random.default_rng(6)
def borra(a,s):
    n=a.shape[0]; f=np.fft.fftfreq(n)[:,None]; g=np.fft.fftfreq(a.shape[1])[None]; return np.real(np.fft.ifft2(np.fft.fft2(a)*np.exp(-2*(math.pi*s)**2*(f*f+g*g))))
def nivela(a,s=36,dp=.17): a=a-borra(a,s); return np.clip(.5+a/a.std()*dp,0,1)
def grama(N=512):
    S=2; M=N*S; cla=Image.new('L',(M,M),60); inc=Image.new('L',(M,M),128); d,e=ImageDraw.Draw(cla),ImageDraw.Draw(inc); q=30000
    for i in range(q):
        k=i/q; x,y=rng.random(2)*M; a=rng.normal(.5*math.pi,.75)+(math.pi if rng.random()<.5 else 0); c=rng.uniform(12,34)*S*.62; cv=rng.normal(0,.35); v=int(np.clip(52+k*120+rng.normal(0,20),15,255)); w=int(rng.integers(2,5)); g=int(np.clip(128+math.cos(a)*70,0,255))
        p=[(x,y),(x+math.cos(a)*c*.5,y+math.sin(a)*c*.5),(x+math.cos(a+cv)*c,y+math.sin(a+cv)*c)]
        for ox in ([0]+([M] if x<80 else [])+([-M] if x>M-80 else [])):
            for oy in ([0]+([M] if y<80 else [])+([-M] if y>M-80 else [])):
                t=[(u+ox,z+oy) for u,z in p]; d.line(t[:2],fill=int(v*.72),width=w); d.line(t[1:],fill=v,width=max(1,w-1)); e.line(t,fill=g,width=w)
    f=lambda im: np.asarray(im.resize((N,N),Image.LANCZOS),float)/255
    R=nivela(f(cla)); G=np.clip(.5+(f(inc)-.5)*.9,0,1); G=G-G.mean()+.5
    ruido=sum(borra(rng.normal(size=(N,N)),s)*s*p for s,p in ((.8,1),(2,.9),(6,.8),(14,.5))); pedra=Image.new('L',(N,N),0); d=ImageDraw.Draw(pedra)
    for _ in range(420):
        x,y=rng.random(2)*(N-14)+7; r=rng.exponential(1.1)+.7; r=min(r,5); d.ellipse((x-r,y-r*.8,x+r,y+r*.8),fill=int(rng.uniform(90,255)))
    p=np.asarray(pedra,float)/255; B=nivela(ruido/ruido.std()*.10+p*.30-np.roll(p,(2,1),(0,1))*.22,60,.13)
    A=nivela(sum(borra(rng.normal(size=(N,N)),s)*s*p for s,p in ((2.5,.6),(7,1),(15,.9)))/3+(R-.5)*.05,80,.22)
    Image.fromarray((np.dstack([R,G,B,A])*255+.5).astype(np.uint8),'RGBA').save(SAI+'grama.png',optimize=True); print('grama',[round(float(x.mean()),3) for x in (R,G,B,A)])
def bola(F=256):
    f=(1+5**.5)/2; pent=np.array([(0,a,b*f) for a in(-1,1) for b in(-1,1)]+[(a,b*f,0) for a in(-1,1) for b in(-1,1)]+[(b*f,0,a) for a in(-1,1) for b in(-1,1)],float); pent/=np.linalg.norm(pent,axis=1)[:,None]
    lado=min(np.linalg.norm(pent[0]-x) for x in pent[1:])*1.01; hexa=[pent[i]+pent[j]+pent[k] for i in range(12) for j in range(i) for k in range(j) if max(np.linalg.norm(pent[i]-pent[j]),np.linalg.norm(pent[j]-pent[k]),np.linalg.norm(pent[i]-pent[k]))<lado]; hexa=np.array(hexa); hexa/=np.linalg.norm(hexa,axis=1)[:,None]; assert len(hexa)==20
    c=np.vstack([pent,hexa]); h=np.array([2.32744]*12+[2.26728]*20)/2.47802
    def campo(d): v=d@c.T/h; o=np.argsort(v,-1); m=o[...,-1]; return m,np.take_along_axis(v,o[...,-1:],-1)[...,0]-np.take_along_axis(v,o[...,-2:-1],-1)[...,0]
    # cada face: normal, eixo u, eixo v. A mesma tabela esta em acabamento.cpp
    faces=[((1,0,0),(0,1,0),(0,0,1)),((-1,0,0),(0,-1,0),(0,0,1)),((0,1,0),(-1,0,0),(0,0,1)),((0,-1,0),(1,0,0),(0,0,1)),((0,0,1),(0,1,0),(-1,0,0)),((0,0,-1),(0,1,0),(1,0,0))]
    C=np.zeros((2*F,3*F,3)); H=np.zeros((2*F,3*F,3)); borda=4; ss=3
    for k,(n,u,v) in enumerate(faces):
        n,u,v=map(np.array,(n,u,v)); n=n.astype(float); t=((np.arange(F*ss)+.5)/ss-borda)/(F-2*borda)*2-1; T=np.tan(t*math.pi/4); U,V=np.meshgrid(T,-T); d=n+U[...,None]*u+V[...,None]*v; d/=np.linalg.norm(d,axis=-1)[...,None]
        m,s=campo(d); cost=np.clip(1-s/.012,0,1); cor=np.where((m<12)[...,None],np.array([.12,.19,.46]),np.array([.89,.89,.87])); marca=np.zeros_like(s)
        for i in range(12,32): # friso laranja em volta de metade dos gomos branco, para o giro aparecer
            w=(m==i); marca[w]=((s[w]>.030)&(s[w]<.052)&(i%2==0)).astype(float)
        cor=cor*(1-marca[...,None])+np.array([.88,.50,.05])*marca[...,None]; cor=cor*(1-.62*np.clip(cost*1.3,0,1)[...,None]); cor*=(.985+.03*rng.random(s.shape))[...,None]
        alt=np.clip(s/.020,0,1)**.5; esc=(F-2*borda)*ss/2.*4/math.pi; gx=np.gradient(alt,axis=1)*esc*.020*.55; gy=-np.gradient(alt,axis=0)*esc*.020*.55; N=np.dstack([-gx,-gy,np.ones_like(gx)]); N/=np.linalg.norm(N,axis=-1)[...,None]
        r=lambda a:a.reshape(F,ss,F,ss,3).mean((1,3)); y,x=(k//3)*F,(k%3)*F; C[y:y+F,x:x+F]=r(cor); H[y:y+F,x:x+F]=r(N*.5+.5)
    Image.fromarray((np.clip(C,0,1)**2.0*255+.5).astype(np.uint8)).save(SAI+'bola.png',optimize=True); Image.fromarray((H*255+.5).astype(np.uint8)).save(SAI+'bola_n.png',optimize=True)
def treino(): # paleta do material de treino (game/onthepitch/treinocampo.cpp): laranja, branco, ouro, azul, cinza, vermelho, limao, preto
    p=[(228,66,6),(238,238,232),(250,170,8),(28,92,214),(150,154,160),(214,40,34),(176,222,34),(34,36,40)]; Image.fromarray(np.repeat(np.repeat(np.array(p,np.uint8)[None],16,0),16,1)).save(SAI+'treino.png',optimize=True)
grama(); bola(); treino()
