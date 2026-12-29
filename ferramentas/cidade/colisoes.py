# Acha o que esta desenhado na rua, na altura do corpo, e ainda nao tem colisao. Grava media/cidade/moveis_rua.txt e confere se todas as portas seguem livres.
# Uso, na raiz do repositorio: python3 ferramentas/cidade/colisoes.py platform/android/app/src/main/assets/media/cidade/moveis_rua.txt
import sys, numpy as np
import struct,json,collections
A='platform/android/app/src/main/assets/'
d=open(A+'media/cidade/cidade.bin','rb').read(); nm=struct.unpack_from('<i',d,4)[0]; p=8+16*nm; ns=struct.unpack_from('<i',d,p)[0]; p+=4
S=[struct.unpack_from('<5f',d,p+20*i) for i in range(ns)]
t=open(A+'carreira/js/mapa.js').read(); m,_=json.JSONDecoder().raw_decode(t[t.index('{'):])
bate=lambda x,y,r=.32: [tuple(round(v,2) for v in s) for s in S if x+r>s[0] and x-r<s[2] and y+r>s[1] and y-r<s[3]]
def anda(x,y,lim=1200):
    v={(0,0)}; f=collections.deque(v)
    while f and len(v)<lim:
        a,b=f.popleft()
        for q in((a+1,b),(a-1,b),(a,b+1),(a,b-1)):
            if q not in v and not bate(x+q[0]*.4,y+q[1]*.4): v.add(q); f.append(q)
    return len(v)
q=p+20*ns; np_=struct.unpack_from('<i',d,q)[0]; q+=4; T=[]
for k in range(np_):
    nv,ni,nf,tipo=struct.unpack_from('<4i',d,q); q+=16; fx=np.frombuffer(d,'<i4',nf*3,q).reshape(-1,3); q+=12*nf
    v=np.frombuffer(d,np.uint8,nv*32,q).reshape(-1,32); q+=32*nv; idx=np.frombuffer(d,'<u4',ni,q); q+=4*ni
    if tipo not in (0,1): continue
    P=v[:,:12].copy().view('<f4').reshape(-1,3)[idx].reshape(-1,3,3); T.append(P)
T=np.concatenate(T); T=T[(T[:,:,2].max(1)>.45)&(T[:,:,2].min(1)<1.5)&(np.abs(T[:,:,0]).max(1)<119)&(np.abs(T[:,:,1]).max(1)<91)]
G=np.zeros((184*4,240*4),bool)
for w in np.random.RandomState(0).dirichlet((1,1,1),60):
    c=(T*w[None,:,None]).sum(1); c=c[(c[:,2]>.4)&(c[:,2]<1.5)]; G[((c[:,1]+92)*4).astype(int),((c[:,0]+120)*4).astype(int)]=1
B=np.zeros_like(G)
for s in S:
    if s[0]>200: continue
    x0,x1=[int(np.clip((a+120)*4,0,959)) for a in (s[0]-.3,s[2]+.3)]; y0,y1=[int(np.clip((a+92)*4,0,735)) for a in (s[1]-.3,s[3]+.3)]; B[y0:y1+1,x0:x1+1]=1
F=G&~B
from scipy import ndimage as nd
l,n=nd.label(nd.binary_dilation(F,iterations=2)); print('blocos desenhados sem colisao',n)
for i,o in enumerate(nd.find_objects(l)):
    a=(F&(l==i+1)).sum()
    if a>=3: print(int(a),'x %.1f..%.1f y %.1f..%.1f'%(o[1].start/4-120,o[1].stop/4-120,o[0].start/4-92,o[0].stop/4-92))
# caixas: celulas desenhadas e sem colisao viram retangulos
R=[]; M=nd.binary_closing(F,iterations=1)|F; lab,n=nd.label(nd.binary_dilation(F,iterations=2)); keep=np.zeros_like(M)
for i in range(1,n+1):
    k=F&(lab==i)
    if k.sum()>=3: keep|=M&(lab==i)
U=keep.copy()
for y,x in zip(*np.nonzero(keep)):
    if not U[y,x]: continue
    x1=x
    while x1+1<960 and U[y,x1+1]: x1+=1
    y1=y
    while y1+1<736 and U[y1+1,x:x1+1].all(): y1+=1
    U[y:y1+1,x:x1+1]=0; R.append((x/4-120,y/4-92,(x1+1)/4-120,(y1+1)/4-92))
sai=[(l['x'],-(l['z']+f*(l.get('s') or 1))) for l in m['locais'].values() for f in (0,.6,.8)]
R=[r for r in R if not any(r[0]-1<a<r[2]+1 and r[1]-1<b<r[3]+1 for a,b in sai)]
print('caixas',len(R)); open(sys.argv[1],'w').write(''.join('%.2f %.2f %.2f %.2f\n'%r for r in R))
S+= [r+(0.,) for r in R]
grid=np.zeros((736,960),bool)
for s in S:
    if s[0]>200: continue
    x0,x1=[int(np.clip(np.floor((a+120)*4),0,959)) for a in (s[0]-.32,s[2]+.32)]; y0,y1=[int(np.clip(np.floor((a+92)*4),0,735)) for a in (s[1]-.32,s[3]+.32)]; grid[y0:y1+1,x0:x1+1]=1
L,_=nd.label(~grid); casa=L[int((-32.6+92)*4),int((-84+120)*4)]; casa=L[int((32.6*-1+92)*4),int(36*4)]
for k,l in m['locais'].items():
    s=l.get('s') or 1; print(k,'alcanca' if L[int((-(l['z']+.8*s)+92)*4),int((l['x']+120)*4)]==casa else 'NAO')
