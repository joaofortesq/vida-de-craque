# Veste a cidade com os materiais: le media/cidade/cidade.bin (a cidade de sempre, que continua valendo como reserva)
# e grava media/cidade/cidade_tex.bin. Nenhum vertice muda de lugar e nenhum triangulo entra ou sai: so textura, tinta e aspereza.
#   python3 ferramentas/cidade/texturiza.py [--mede]        --mede so conta as superficies lisas dos dois arquivos
import numpy as np, struct, sys, os, json, collections
R=os.path.abspath(os.path.join(os.path.dirname(__file__),'../..'))+'/'; CID=R+'platform/android/app/src/main/assets/media/cidade/'; INF=json.load(open(R+'ferramentas/cidade/materiais.json'))
DT=np.dtype([('p','<f4',3),('uv','<f4',2),('c','<u2',3),('n','i1',3),('e','u1',3)])
def le(f):
    d=open(f,'rb').read(); assert d[:4]==b'VDC5'; nm=struct.unpack_from('<i',d,4)[0]; nomes=[d[8+16*i:24+16*i].split(b'\0')[0].decode() for i in range(nm)]; p=8+16*nm; ns=struct.unpack_from('<i',d,p)[0]; sol=d[p:p+4+20*ns]; p+=4+20*ns; n=struct.unpack_from('<i',d,p)[0]; p+=4; P=[]
    for k in range(n):
        nv,ni,nf,tipo=struct.unpack_from('<4i',d,p); p+=16; fx=np.frombuffer(d,'<i4',nf*3,p).reshape(-1,3).copy(); p+=12*nf; v=np.frombuffer(d,DT,nv,p).copy(); p+=32*nv; i=np.frombuffer(d,'<u4',ni,p).reshape(-1,3).astype(np.int64); p+=4*ni; m=np.zeros(len(i),int)
        for a,b,c in fx: m[b//3:(b+c)//3]=a
        P.append([tipo,v,i,m])
    return nomes,sol,P
def mede(f):
    nomes,_,P=le(f); tot=collections.Counter(); li=collections.Counter()
    for tipo,v,i,m in P:
        k='rua' if tipo==1 else 'longe' if tipo==0 else 'salas' if tipo==2 else 'moveis'; liso=np.isin(m,[q for q,n in enumerate(nomes) if n in('liso','detalhe')])&((v['e'][i[:,0],2]==0)|(v['e'][i[:,0],2]>=64)); tot[k]+=len(i); li[k]+=int(liso.sum())
    print(os.path.basename(f)); [print(f'  {k:7s} {tot[k]:7d} triangulos, {tot[k]-li[k]:7d} com textura, {li[k]:7d} lisos = {100*li[k]/tot[k]:.1f}%') for k in tot]; t=sum(tot.values()); l=sum(li.values()); print(f'  TOTAL   {t:7d} triangulos, {t-l:7d} com textura, {l:7d} lisos = {100*l/t:.1f}%')
if '--mede' in sys.argv: mede(CID+'cidade.bin'); mede(CID+'cidade_tex.bin'); sys.exit()

nomes,sol,PE=le(CID+'cidade.bin'); novos=[n for n in INF if n.startswith('m_')]; N2=['detalhe']+nomes[1:]+novos; ID={n:k for k,n in enumerate(N2)}; lum=lambda c: c@np.array([.2126,.7152,.0722])
from PIL import Image
MED={n:(np.asarray(Image.open(CID+n+'.jpg').convert('RGB'),float)/255)**2 for n in nomes if n[0]=='s'}; MED={n:x.mean((0,1)) for n,x in MED.items()}; MED['liso']=np.ones(3)
# sorteio fixo pela posicao: a mesma casa recebe sempre o mesmo acabamento
sorte=lambda *a: (np.sin(sum(x*y for x,y in zip(a,(12.9898,78.233,37.719,4.581)))) * 43758.5453)%1
def ameniza(e,sat=.72,teto=.60): l=lum(e); e=l+(e-l)*sat; return e*min(1,teto/max(lum(e),1e-3))
conta=collections.Counter()

class Peca:
    def __init__(s,tipo,v,i,m):
        s.tipo,s.v,s.i=tipo,v,i; s.m0=m; s.m=np.array([ID.get(nomes[q],0) for q in range(len(nomes))])[m]; s.novo=v.copy()
        # quadrados: dois triangulos seguidos com dois cantos em comum
        q=np.zeros(len(i),int); k=-1; a=0
        while a<len(i):
            k+=1; q[a]=k
            if a+1<len(i) and m[a]==m[a+1] and len(set(i[a])&set(i[a+1]))==2: q[a+1]=k; a+=1
            a+=1
        s.q=q; s.nq=k+1; P=v['p'][i]; ord_=np.argsort(q,kind='stable'); ini=np.searchsorted(q[ord_],np.arange(k+1)); mi=np.minimum.reduceat(P.min(1)[ord_],ini); ma=np.maximum.reduceat(P.max(1)[ord_],ini); s.mi,s.ma=mi,ma; s.prim=ini
        nn=v['n'][i].astype(float).mean(1)/127; s.n=nn[ini]; s.mat=np.array(nomes)[m][ini]; s.e=v['e'][i[ini,0]]; s.cor=v['c'][i[ini,0]]/65535*4.; s.ef=np.array([c*MED.get(t,np.ones(3)) for c,t in zip(s.cor,s.mat)])
        s.tris=[[] for _ in range(s.nq)]; [s.tris[b].append(a) for a,b in enumerate(q)]
    def veste(s,k,nome,cor,uv=None,tam=None,cod=255,rug=None,met=None,escala=1.,giro=0.):
        # cor: quanto de luz a superficie devolve, em media; a tinta do vertice sai dai
        t=s.tris[k]; vs=np.unique(s.i[t]); w=s.novo; med=np.array(INF[nome]['media']) if nome in INF else np.ones(3); tam=tam or INF.get(nome,{}).get('tam',6); w['c'][vs]=np.clip(np.asarray(cor)/med/4*65535,0,65535).astype('<u2'); s.m[t]=ID[nome]
        if rug is not None: w['e'][vs,0]=int(rug*255)
        if met is not None: w['e'][vs,1]=int(met*255)
        w['e'][vs,2]=cod
        if uv is None:
            P=s.v['p'][vs].astype(float); n=s.n[k]; a=np.abs(n)
            if a[2]>.985*np.linalg.norm(n): U=np.stack([P[:,0],-P[:,1]],1)*[1,1]; U[:,1]=-U[:,1] if giro else U[:,1]
            elif a[2]>.3: d=n[:2]/np.linalg.norm(n[:2]); desce=np.linalg.norm(n)/a[2]; U=np.stack([P[:,0]*-d[1]+P[:,1]*d[0],-(P[:,:2]@d)*desce],1)
            else: U=np.stack([P[:,1] if a[0]>a[1] else P[:,0],P[:,2]],1)
            uv=U/tam/escala; uv=uv-np.floor(uv.min(0)/2)*2
        w['uv'][vs]=uv
    def local(s,k): # coordenada de 0 a 1 dentro do quadrado, na horizontal do mundo e na altura
        vs=np.unique(s.i[s.tris[k]]); P=s.v['p'][vs].astype(float); a=np.abs(s.n[k]); h=P[:,1] if a[0]>a[1] else P[:,0]; z=P[:,2]
        if a[2]>max(a[0],a[1]): h,z=P[:,0],P[:,1]
        return vs,np.stack([(h-h.min())/max(1e-4,np.ptp(h)),(z-z.min())/max(1e-4,np.ptp(z))],1)
PE=[Peca(*x) for x in PE]

# ---------- Cada casa e uma pintura: junta paredes da mesma cor que se encostam ----------
par=[(a,k) for a,p in enumerate(PE) if p.tipo==1 for k in np.nonzero(np.isin(p.mat,['s9','s16','s42','s10']))[0]]
mi=np.array([PE[a].mi[k] for a,k in par]); ma=np.array([PE[a].ma[k] for a,k in par]); ef=np.array([PE[a].ef[k] for a,k in par]); mt=np.array([PE[a].mat[k] for a,k in par]); chave=np.round(ef*60).astype(int); pai=np.arange(len(par))
def raiz(x):
    while pai[x]!=x: pai[x]=pai[pai[x]]; x=pai[x]
    return x
cel=collections.defaultdict(list)
for q in range(len(par)):
    for x in range(int((mi[q,0]-.2)//6),int((ma[q,0]+.2)//6)+1):
        for y in range(int((mi[q,1]-.2)//6),int((ma[q,1]+.2)//6)+1): cel[(x,y,tuple(chave[q]),mt[q])].append(q)
for l in cel.values():
    l=np.array(l)
    for c,q in enumerate(l):
        o=l[c+1:]; t=o[((mi[o]-.2<ma[q])&(ma[o]+.2>mi[q])).all(1)]
        for b in t: x,y=raiz(q),raiz(b); pai[max(x,y)]=min(x,y)
gr=collections.defaultdict(list); [gr[raiz(q)].append(q) for q in range(len(par))]; print('construcoes e muros:',len(gr))
CRU=np.array([.36,.335,.295]); BLO=np.array([.33,.32,.295]); BAI=np.array([.40,.20,.125]); TIJ=np.array([.33,.155,.09])
for g in gr.values():
    a0,b0=mi[g].min(0),ma[g].max(0); cx,cy=(a0[:2]+b0[:2])/2; alto=b0[2]-max(a0[2],0); larg=(b0-a0)[:2]; s1,s2,s3=sorte(cx,cy),sorte(cy,cx,alto),sorte(cx+cy,alto); area=sum(np.prod(np.sort(ma[q]-mi[q])[1:]) for q in g); e0=ef[g[0]]; tip=mt[g[0]]
    sat=(e0.max()-e0.min())/max(e0.max(),.01); muro=alto<2.9 and min(larg)<.6 and max(larg)>2
    if tip=='s42': ac='m_tijolo'
    elif tip=='s10': ac='m_baiano'
    elif area<1.2 or alto<.7: ac='m_liso'
    elif tip=='s16': ac='m_liso' if s1<.5 else 'm_velho'
    elif muro: ac='m_bloco' if s1<.22 else 'm_cru' if s1<.42 else 'm_baiano' if s1<.52 else 'm_casca' if s1<.62 else 'm_tijpin' if s1<.74 else 'm_velho'
    elif max(larg)>16.5 or alto>3 and sat>.9: ac='m_liso' if s1<.6 else 'm_velho'     # escola, sede e estadio: pintura cuidada
    else: ac='m_liso' if s1<.34 else 'm_velho' if s1<.60 else 'm_grosso' if s1<.84 else 'm_tijpin'
    lado='' if muro or tip!='s9' or max(larg)>16.5 or area<30 else 'm_cru' if s2<.20 else 'm_bloco' if s2<.32 else 'm_baiano' if s2<.44 else 'm_velho' if s2<.6 else ''
    tinta=ameniza(e0)*(.93+.12*s3); conta[ac+(' (muro)' if muro else '')]+=1
    # lado cego: parede inteira sem janela, encostada no vizinho. Ali o brasileiro economiza a massa
    com=collections.Counter()
    for q in g: n=PE[par[q][0]].n[par[q][1]]; com[(round(n[0]),round(n[1]))]+=1
    cego={d for d in com if com[d]<=3 and d!=(0,0)}
    if lado and cego and lado!=ac: conta['empena '+lado]+=1
    for q in g:
        p=PE[par[q][0]]; k=par[q][1]; n=p.n[k]; t=ma[q]-mi[q]; nome,cor=ac,tinta; d=(round(n[0]),round(n[1])); grande=max(t[0],t[1])>3.5 and t[2]>2
        if lado and d in cego and grande and len(com)>2: nome=lado
        if nome in('m_cru','m_bloco','m_baiano'): cor={'m_cru':CRU,'m_bloco':BLO,'m_baiano':BAI}[nome]*(.88+.24*s3)
        if nome=='m_tijolo': cor=TIJ*(.85+.3*s3)*(.7+.3*e0/max(lum(e0),1e-3)*lum(TIJ)/TIJ.clip(.05))
        vao=min(t[0]+t[1],t[2])<.5 and max(t[0],t[1])<=.5 and .1<max(t[0],t[1])      # beirada de janela e porta: sombra do recuo
        teto=abs(n[2])>.9 and min(t[0],t[1])<.5
        if vao: cor=cor*.72
        if teto: cor=cor*(.45 if n[2]<0 else .9)
        p.veste(k,nome,cor)
# ---------- Telhados ----------
tel=[(a,k) for a,p in enumerate(PE) if p.tipo==1 for k in np.nonzero(p.mat=='s11')[0]]
for a,k in tel:
    p=PE[a]; c=(p.mi[k]+p.ma[k])/2; viz=[(b,j) for b,j in tel if np.abs((PE[b].mi[j]+PE[b].ma[j])/2-c)[:2].max()<9 and (PE[b].mi[j]-.15<p.ma[k]).all() and (PE[b].ma[j]+.15>p.mi[k]).all()]; m=np.array([PE[b].mi[j] for b,j in viz]).min(0); s=sorte(round(float(m[0]),1),round(float(m[1]),1)); nome='m_telha' if s<.46 else 'm_telhavelha' if s<.70 else 'm_fibro' if s<.90 else 'm_zinco'
    p.veste(k,nome,{'m_telha':np.array([.30,.115,.055]),'m_telhavelha':np.array([.17,.075,.042]),'m_fibro':np.array([.27,.25,.225]),'m_zinco':np.array([.33,.35,.36])}[nome]*(.9+.2*sorte(m[1],m[0])),rug=1,met=0); conta['agua de '+nome]+=1
# ---------- Vidros ----------
nj=0
# o que cada vitrine mostra: 0 prateleira, 1 roupa, 2 balcao de comida, 3 sala com persiana. Nos lugares do jogo, o que combina; no resto, sorteio
LUG=[(-28,33.4,2),(-14,33.4,1),(0,33.4,3),(14,33.4,3),(63,33.6,3),(-14,64.6,3),(0,64.6,0),(42,-33.4,2),(56,-33.4,1),(84,-33.4,3),(42,-64.6,0),(56,-64.6,3),(70,11.6,3)]
def vitrine(c):
    x,y,q=min(LUG,key=lambda l: abs(l[0]-c[0])+abs(l[1]-c[1])); return q if abs(x-c[0])<7.2 and abs(y-c[1])<8 else int(sorte(round(float(c[0])/7),round(float(c[1])/7))*3)
for p in PE:
    if p.tipo!=1: continue
    for k in np.nonzero(p.mat=='s23')[0]:
        t=p.ma[k]-p.mi[k]; c=(p.ma[k]+p.mi[k])/2; w=max(t[0],t[1])
        if abs(p.n[k][2])>.5 or w<.5 or t[2]<.7 or np.linalg.norm(p.cor[k])<.01: continue
        vs,L=p.local(k); s=sorte(c[0],c[1],c[2]); q=int(sorte(c[1],c[2],c[0])*16); acesa=s<.34; p.veste(k,'m_janela',INF['m_janela']['media'],uv=(np.array([q%4,q//4])+.004+L*.992)/4,cod=18 if acesa else 17,rug=.05,met=.42); nj+=1
    for k in np.nonzero(p.mat=='s28')[0]:
        t=p.ma[k]-p.mi[k]; c=(p.ma[k]+p.mi[k])/2; vs,L=p.local(k); q=vitrine(c); w=max(t[0],t[1]); h0=(p.mi[k][2]-.1)/3.; h1=min(1.,(p.ma[k][2]-.1)/3.); x0=sorte(c[0],3)*max(0,1-w/12); L=np.stack([x0+L[:,0]*w/12,h0+L[:,1]*(h1-h0)],1); p.veste(k,'m_vitrine',np.array(INF['m_vitrine']['media'])*1.15,uv=np.stack([L[:,0],(q+.006+L[:,1]*.988)/4],1),cod=19,rug=.05,met=.22)
print('janelas',nj)
for p in PE:
    if p.tipo!=0: continue
    for k in np.nonzero(p.mat=='s27')[0]:
        vs=np.unique(p.i[p.tris[k]]); P=p.v['p'][vs].astype(float); a=np.abs(p.n[k]); e=ameniza(p.ef[k]*1.5,.55,.46)
        if a[2]>.5: p.veste(k,'m_concreto',np.array([.25,.24,.22]),tam=12); continue
        U=np.stack([(P[:,1] if a[0]>a[1] else P[:,0])/10.8,P[:,2]/12.],1); U=U-np.floor(U.min(0)); U[:,0]+=int(sorte(P[0,0],P[0,1])*4)/4; p.veste(k,'m_predio',e,uv=U,cod=20)
# ---------- Resto da rua ----------
for p in PE:
    if p.tipo in(0,2): continue
    for k in range(p.nq):
        m,e=p.mat[k],p.ef[k]
        if m=='s34': p.veste(k,'m_enrolar',ameniza(e,.8,.5),rug=.8,met=.05)
        elif m=='s12': p.veste(k,'m_madeira',e)
        elif m=='s35': p.veste(k,'m_concreto',ameniza(e,.8,.45))
        elif m=='s29': p.veste(k,'m_azulejo',ameniza(e,.8,.5),rug=.7)
        elif m=='s6': p.veste(k,'m_calcada',np.array([.27,.255,.23])*np.clip(lum(e)/.25,.8,1.25))
        elif m=='s7': p.veste(k,'m_hexa',np.array([.30,.265,.22]))
        elif m=='s5': w=p.novo; vs=np.unique(p.i[p.tris[k]]); p.m[p.tris[k]]=ID['m_asfalto']; w['c'][vs]=np.clip(p.v['c'][vs]*(MED['s5']/np.array(INF['m_asfalto']['media'])),0,65535).astype('<u2')
# ---------- Peças pequenas: o mosaico de 16 materiais ----------
TILE=dict(pintado=1,ferro=2,plastico=3,madeira=4,tecido=5,dentro=6,folha=7,concreto=8,embalagem=9,couro=10,inox=11,papelao=12,linho=13,azulejo=14,terra=15,livro=16)
def qual(p,k):
    r,b=p.e[k][0],p.e[k][1]; e=np.clip(p.ef[k],1e-4,None)**(1/2.2); t=np.sort(p.ma[k]-p.mi[k]); g=t[2]; mx,mn=e.max(),e.min(); sat=(mx-mn)/mx; R_,G,B=e; dentro=p.tipo==2; carro=p.tipo>=10
    if r==107: return 'ferro' if sat<.25 and mx<.45 else 'inox' if sat<.12 else 'pintado'          # metal
    if r in(66,89,15,38,25,76): return None                                                       # lataria, vidro, cromo e lampada sao lisos de verdade
    if r==209 and not carro and dentro: return 'couro'
    if r==209: return None if carro or g<.12 else 'ferro'                                          # borracha, fio
    if r==234: return 'dentro'
    if not dentro and G>R_*1.12 and G>B*1.12 and mx<.62 and g<1.2: return 'folha'
    if r==204 and not dentro: return 'folha' if G>=R_ else 'concreto'
    if r==204: return 'folha'
    if R_>G*1.12 and G>B*1.1 and mx<.80 and (B<.42): return 'madeira' if mx<.72 else 'papelao'
    if dentro and sat>.35 and t[1]>.05 and g<.45 and round((p.mi[k][0]-400)/60) in(1,2,4,11): return 'embalagem'   # padaria, loja, clinica e mercado
    if dentro and sat>.3: return 'linho' if g>.5 else 'plastico'
    if sat<.3 and .3<mx<.80 and not dentro and not carro: return 'concreto'
    if not dentro and not carro and g>.6 and t[0]<.35 and p.ma[k][2]>1.8 and (sat>.35 or mx>.85): return 'linho'   # toldo
    if sat<.2 and .3<mx<.78: return 'plastico'
    if sat>.45: return 'pintado'
    return 'plastico' if g<1.5 else 'pintado'
from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
TAMD={'folha':.9,'concreto':1.6,'pintado':1.6,'dentro':2.2,'ferro':1.1,'madeira':1.1}
for p in PE:
    if p.tipo==0: continue
    ks=[k for k in range(p.nq) if p.mat[k]=='liso' and p.e[k][2]==0]
    if not ks: continue
    # pecas que dividem vertices (carros, bancos) recebem um material so: o ponto comum nao pode ter dois
    t=np.array([(a,b) for k in ks for q in p.tris[k] for a,b in ((p.i[q][0],p.i[q][1]),(p.i[q][1],p.i[q][2]))]); _,cc=connected_components(coo_matrix((np.ones(len(t)),(t[:,0],t[:,1])),(len(p.v),)*2),False); G=collections.defaultdict(list); [G[cc[p.i[p.tris[k][0]][0]]].append(k) for k in ks]
    for g in G.values():
        v=collections.Counter()
        for k in g: v[qual(p,k)]+=len(p.tris[k])
        t=v.most_common(1)[0][0]; n=sum(v.values())
        if not t: conta['liso de verdade']+=n; continue
        c=TILE[t]; conta['peca '+t]+=n; vs=np.unique(p.i[[q for k in g for q in p.tris[k]]]); w=p.novo; w['c'][vs]=np.clip(p.v['c'][vs]/.62*(1.15 if t=='folha' else 1),0,65535).astype('<u2'); w['e'][vs,2]=c   # cada ponto guarda a propria cor
        for k in g:
            p.m[p.tris[k]]=ID['detalhe']; vk=np.unique(p.i[p.tris[k]])
            if t=='embalagem' and len(g)==1: w['uv'][vk]=.02+p.local(k)[1]*.96; continue
            P=p.v['p'][vk].astype(float); a=np.abs(p.v['uv'][vk]*6-P[:,[0,1]]*[1,-1]).max(); d=np.abs(p.v['uv'][vk]*6-np.stack([-P[:,1],P[:,2]],1)).max()   # o eixo que o ponto ja usava: x e y no chao, y e z ou x e z na parede
            U=np.stack([P[:,0],-P[:,1]],1) if a<.01 else np.stack([P[:,1],P[:,2]],1) if d<.01 else np.stack([P[:,0],P[:,2]],1); w['uv'][vk]=U/TAMD.get(t,.7)
# ---------- Grava ----------
o=[b'VDC5'+struct.pack('<i',len(N2))]+[n.encode().ljust(16,b'\0') for n in N2]+[sol,struct.pack('<i',len(PE))]; nf=0; nf0=0
for p in PE:
    k=np.argsort(p.m,kind='stable'); m=p.m[k]; fx=[(int(q),int(np.searchsorted(m,q)*3),int((m==q).sum()*3)) for q in np.unique(m)]; nf+=len(fx); nf0+=len(np.unique(p.m0)); o.append(struct.pack('<4i',len(p.novo),len(k)*3,len(fx),p.tipo)+b''.join(struct.pack('<iii',*f) for f in fx)+p.novo.tobytes()+p.i[k].astype('<u4').tobytes())
    assert (p.novo['p']==p.v['p']).all()
open(CID+'cidade_tex.bin','wb').write(b''.join(o)+b'FIMC'); print(dict(conta)); print('faixas (chamadas de desenho na cidade inteira):',nf0,'->',nf); mede(CID+'cidade.bin'); mede(CID+'cidade_tex.bin')
