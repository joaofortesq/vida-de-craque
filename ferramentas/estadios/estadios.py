# Cenarios de futebol: campo de bairro, estadio municipal, grande estadio e centro de treinamento.
# Grava media/estadios/{bairro,municipal,grande,ct}.bin, lidos por game/onthepitch/cenario.cpp
# uso, na raiz do repositorio: python3 ferramentas/estadios/estadios.py
import numpy as np, struct, math, sys, os
sys.path.insert(0,os.path.dirname(__file__))
from PIL import Image
from cidade_pecas import le, xyz
from placas import R as PL
A='platform/android/app/src/main/assets/media/'; D=A+'estadios/'
lin=lambda c: c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4
def hexa(h): return np.array([lin(int(h[i:i+2],16)/255) for i in (1,3,5)])
_m={}
def media(n):   # tom medio da textura, em cor linear: a tinta sai igual ao pedido
    if n not in _m:
        if n in ('liso','placas','grade') or n[0]=='x': _m[n]=np.ones(3)
        else: a=np.asarray(Image.open((D+n+'.png') if n=='cadeiras' else A+f'cidade/{n}.jpg').convert('RGB')).astype(float)/255; _m[n]=(a*a).mean((0,1))
    return _m[n]
CID=None
def cidade():
    global CID
    if CID is None: CID=le()
    return CID
Vv=lambda *a: np.array(a,float)
class Cena:
    def __init__(s,semente): s.b={}; s.seats=[]; s.r=np.random.RandomState(semente); s.o=Vv(0,0,0); s.ang=0; s.escala=1; s.piso=1
    # quadro local: u para a direita de quem olha do campo, v para fora, z para cima
    def quadro(s,x,y,ang,z=0): s.o=Vv(x,y,z); s.ang=ang; return s
    def m(s,p): c,q=math.cos(s.ang),math.sin(s.ang); p=np.asarray(p,float); return np.stack([s.o[0]+c*p[...,0]-q*p[...,1],s.o[1]+q*p[...,0]+c*p[...,1],s.o[2]+p[...,2]],-1)
    def bloco(s,c): return int(((math.atan2(c[1]/.7,c[0])+math.pi)/(2*math.pi)*12))%12 + (12 if math.hypot(c[0],c[1])>115 else 0)
    def põe(s,mat,P,N,U,C,E,I):
        # separa por setor do horizonte, para o motor descartar o que esta fora da tela
        P=np.asarray(P,float); c=P[np.asarray(I).reshape(-1,3)].mean(1); k=np.array([s.bloco(q) for q in c]); I=np.asarray(I).reshape(-1,3)
        for j in np.unique(k):
            i=I[k==j]; u,inv=np.unique(i,return_inverse=True); s.b.setdefault((int(j),mat),[]).append((P[u],np.asarray(N,float)[u],np.asarray(U,float)[u],np.asarray(C,float)[u],np.asarray(E,float)[u],inv.reshape(-1,3)))
    # quatro cantos em ordem anti-horaria para quem olha de frente; cor linear; ao: quanto cada canto clareia
    def q(s,a,b,c,d,mat='liso',cor=(1,1,1),ao=(1,1,1,1),rug=.9,met=0,tam=6,uv=None,lampada=0,mundo=False):
        P=np.array([a,b,c,d],float); 
        if not mundo: P=s.m(P)
        n=np.cross(P[1]-P[0],P[2]-P[0]); 
        if np.linalg.norm(n)<1e-9: n=np.cross(P[2]-P[0],P[3]-P[0])
        n/=np.linalg.norm(n); cor=hexa(cor) if isinstance(cor,str) else np.asarray(cor,float); e=1. if uv is not None else 0.
        if uv is None:
            w=np.abs(n); u=np.linalg.norm(P[1]-P[0]); 
            if w[2]>.75: uv=P[:,:2]/tam
            else: t=np.cross((0,0,1),n); t/=np.linalg.norm(t); uv=np.stack([P@t,P[:,2]],1)/tam
        if lampada: e=.5
        C=np.outer(ao,cor/media(mat)); s.põe(mat,P,[n]*4,uv,C,[(rug,met,e)]*4,[[0,1,2],[0,2,3]])
    def placa(s,nome,a,b,c,d,ao=(1,1,1,1),lampada=0,verso=False):
        x,y,w,h=PL[nome]; k=.002; uv=[(x+k,y+h-k),(x+w-k,y+h-k),(x+w-k,y+k),(x+k,y+k)]; s.q(a,b,c,d,'placas',(1,1,1),ao,.75,0,1,uv,lampada)
        if verso: s.q(b,a,d,c,'liso',(.25,.25,.27),ao)
    def caixa(s,x0,y0,z0,x1,y1,z1,mat='liso',cor=(1,1,1),faces='fdetc',rug=.9,met=0,tam=6,ao=1,base=1):
        b=base*ao; q=lambda *p,**k: s.q(*p,mat=mat,cor=cor,rug=rug,met=met,tam=tam,**k)
        if 'f' in faces: q((x1,y0,z0),(x0,y0,z0),(x0,y0,z1),(x1,y0,z1),ao=(b,b,ao,ao)) if False else q((x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1),ao=(b,b,ao,ao))
        if 't' in faces: q((x1,y1,z0),(x0,y1,z0),(x0,y1,z1),(x1,y1,z1),ao=(b,b,ao,ao))
        if 'e' in faces: q((x0,y1,z0),(x0,y0,z0),(x0,y0,z1),(x0,y1,z1),ao=(b,b,ao,ao))
        if 'd' in faces: q((x1,y0,z0),(x1,y1,z0),(x1,y1,z1),(x1,y0,z1),ao=(b,b,ao,ao))
        if 'c' in faces: q((x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1),ao=(ao,)*4)
        if 'b' in faces: q((x0,y1,z0),(x1,y1,z0),(x1,y0,z0),(x0,y0,z0),ao=(b*.5,)*4)
    def tubo(s,a,b,r,n=5,cor=(.5,.5,.5),rug=.5,met=.2,r2=None,ao=1):
        a,b=s.m(np.asarray(a,float)),s.m(np.asarray(b,float)); d=(b-a)/np.linalg.norm(b-a); t=np.cross(d,(0,0,1) if abs(d[2])<.9 else (1,0,0)); t/=np.linalg.norm(t); w=np.cross(d,t); r2=r if r2 is None else r2; cor=hexa(cor) if isinstance(cor,str) else np.asarray(cor,float)
        an=np.arange(n+1)/n*2*math.pi; dir_=np.cos(an)[:,None]*t+np.sin(an)[:,None]*w; P=np.concatenate([a+dir_*r,b+dir_*r2]); I=[]
        for i in range(n): I+=[[i,i+1,n+2+i],[i,n+2+i,n+1+i]]
        s.põe('liso',P,np.concatenate([dir_,dir_]),np.zeros((len(P),2)),np.tile(cor*ao,(len(P),1)),np.tile((rug,met,0),(len(P),1)),I)
    def gente(s,x,y,z,ang,setor=0,empe=0,luz=1,perto=0,mundo=False):
        p=Vv(x,y,z) if mundo else s.m(Vv(x,y,z)); s.seats.append((p[0],p[1],p[2],ang if mundo else ang+s.ang,luz,setor+4*empe,perto))
    # ---- arquibancada ao longo de um caminho: lista de (ponto, normal para fora) ----
    def arquibancada(s,cam,filas,prof,alt,z0,concreto='#9a978f',corredor=2,setor=lambda i,f:0,cadeira=None,luz=lambda f:1.,frente=None,denso=.62,mat='s35',fundo=True,passo_corredor=None,empe=.10,perto=2,muro=.9):
        P=np.array([c[0] for c in cam],float); N=np.array([c[1] for c in cam],float); cc=hexa(concreto); n=len(P)-1
        pt=lambda i,o,z,t=0.: np.append(P[i]*(1-t)+P[i+1]*t+(N[i]*(1-t)+N[i+1]*t)*o,z) if t else np.append(P[i]+N[i]*o,z)
        for i in range(n):
            esc=(i%corredor==0) if passo_corredor is None else i in passo_corredor; L0=np.linalg.norm(P[i+1]-P[i])
            if frente: # mureta da frente
                h=muro; s.q(pt(i,0,z0-frente[1]),pt(i+1,0,z0-frente[1]),pt(i+1,0,z0+h),pt(i,0,z0+h),mat,hexa(frente[0]),(.7,.7,1,1),mundo=True); s.q(pt(i+1,.18,z0),pt(i,.18,z0),pt(i,.18,z0+h),pt(i+1,.18,z0+h),mat,hexa(frente[0])*.8,mundo=True); s.q(pt(i,0,z0+h),pt(i+1,0,z0+h),pt(i+1,.18,z0+h),pt(i,.18,z0+h),mat,hexa(frente[0])*1.05,mundo=True)
            for f in range(filas):
                o,z=f*prof,z0+f*alt; l=luz(f/max(1,filas-1)); L1=np.linalg.norm(P[i+1]+N[i+1]*o-P[i]-N[i]*o); tc=min(.45,1.25/L1) if esc else 0
                s.q(pt(i,o,z),pt(i+1,o,z),pt(i+1,o+prof,z),pt(i,o+prof,z),mat,cc*l,(1,1,.55,.55),mundo=True)
                if f: s.q(pt(i,o,z-alt),pt(i+1,o,z-alt),pt(i+1,o,z),pt(i,o,z),mat,cc*l,(.5,.5,.86,.86),mundo=True)
                if esc: # escada: degraus claros com a beirada pintada
                    a=pt(i,o+.02,z+.015); b=pt(i,o+.02,z+.015,tc); s.q(a,b,pt(i,o+prof*.55,z+.015,tc),pt(i,o+prof*.55,z+.015),'liso',hexa('#d9b23a')*l*.8,mundo=True)
                    if alt>.3: # degrau intermediario
                        s.q(pt(i,o+prof*.52,z),pt(i,o+prof*.52,z,tc),pt(i,o+prof*.52,z+alt*.5,tc),pt(i,o+prof*.52,z+alt*.5),mat,cc*l*1.25,mundo=True); s.q(pt(i,o+prof*.52,z+alt*.5),pt(i,o+prof*.52,z+alt*.5,tc),pt(i,o+prof,z+alt*.5,tc),pt(i,o+prof,z+alt*.5),mat,cc*l*1.3,mundo=True)
                if cadeira:
                    k=cadeira(i,f); 
                    if k is not None:
                        a,b=pt(i,o+prof*.42,z+.06,tc+1e-6),pt(i,o+prof*.42,z+.06,1-1e-6); c,d=pt(i,o+prof*.82,z+.84,1-1e-6),pt(i,o+prof*.82,z+.84,tc+1e-6); m=max(1,round((L1*(1-tc))/2.2)); s.q(a,b,c,d,'cadeiras',hexa(k)*l,(.75,.75,1,1),.55,.05,uv=[(0,.98),(m,.98),(m,.02),(0,.02)],mundo=True)
                x=tc*L1+.35; ang=math.atan2(-(N[i]+N[i+1])[1],-(N[i]+N[i+1])[0])
                while x<L1-.25:
                    t=x/L1; p=pt(i,o+prof*(.55 if cadeira else .45)+(.22 if f==0 and muro>.3 else 0),z,max(t,1e-6)); st=setor(i,f)
                    if st is not None: s.gente(p[0]+s.r.normal()*.03,p[1]+s.r.normal()*.03,z,ang+s.r.normal()*.12,st,int(s.r.rand()<empe),l,(2 if f<perto-1 or f==0 else 1 if f<perto else 0) if perto else 0,True)
                    x+=denso*(1+s.r.normal()*.05)
            if fundo: # costas
                o,z=filas*prof,z0+(filas-1)*alt; s.q(pt(i,o,z),pt(i+1,o,z),pt(i+1,o,z+1.5),pt(i,o,z+1.5),mat,cc*.8*luz(1),(.6,.6,1,1),mundo=True); s.q(pt(i+1,o+.2,0),pt(i,o+.2,0),pt(i,o+.2,z+1.5),pt(i+1,o+.2,z+1.5),mat,cc*.7,(.6,.6,1,1),mundo=True)
        for i,sg in ((0,1),(n,-1)): # tampas laterais em degraus
            if np.linalg.norm(P[0]-P[-1])<.1: break
            for f in range(filas):
                o,z=f*prof,z0+f*alt; a,b,c,d=[np.append(P[i]+N[i]*x,y) for x,y in ((o,min(0,z0)),(o+prof,min(0,z0)),(o+prof,z),(o,z))]; s.q(*((b,a,d,c) if sg>0 else (a,b,c,d)),mat,cc*.75,(.6,.6,1,1),mundo=True)
    def corrimao(s,cam,z,o=0,h=1.0,cor='#c9ccd0',meio=True):
        P=[np.append(np.asarray(p)+np.asarray(n)*o,z) for p,n in cam]; v=s.o,s.ang; s.quadro(0,0,0)
        for i in range(len(P)-1):
            for k in ((h,.52*h) if meio else (h,)): s.tubo(P[i]+[0,0,k],P[i+1]+[0,0,k],.03,3,cor)
            s.tubo(P[i],P[i]+[0,0,h],.035,3,cor)
        s.o,s.ang=v
    def alambrado(s,pts,h,passo=4,cor='#aeb4b8',z=0,base=None):
        v=s.o,s.ang; s.quadro(0,0,0)
        for a,b in zip(pts[:-1],pts[1:]):
            a,b=Vv(*a,z),Vv(*b,z); L=np.linalg.norm(b-a); n=max(1,round(L/passo)); H=Vv(0,0,h)
            for i in range(n+1): p=a+(b-a)*i/n; s.tubo(p,p+H,.045,4,cor)
            for k in (h,h*.5,.06): s.tubo(a+[0,0,k],b+[0,0,k],.028,3,cor)
            for i in range(n): p,q=a+(b-a)*i/n,a+(b-a)*(i+1)/n; w=L/n/1.1; s.q(p,q,q+H,p+H,'grade',(.62,.64,.66),uv=[(0,h/1.1),(w,h/1.1),(w,0),(0,0)],mundo=True)
            if base: t=Vv(*((b-a)[:2][::-1]*[-1,1])/L*.12,0); s.q(a+t,b+t,b+t+[0,0,.45],a+t+[0,0,.45],'s35',base,mundo=True) ; s.q(b-t,a-t,a-t+[0,0,.45],b-t+[0,0,.45],'s35',base,mundo=True); s.q(a-t+[0,0,.45],b-t+[0,0,.45],b+t+[0,0,.45],a+t+[0,0,.45],'s35',base,mundo=True)
        s.o,s.ang=v
    def placas_beira(s,nomes,x,y,h=.95,vao=8.3,lampada=0,lados='nsld'):
        v=s.o,s.ang; k=0
        for lado,(ox,oy,an,L) in dict(n=(0,y,0,2*x),s=(0,-y,math.pi,2*x),l=(x,0,-math.pi/2,2*y),d=(-x,0,math.pi/2,2*y)).items():
            if lado not in lados: continue
            s.quadro(ox,oy,an); n=int((L-1)/vao); w=vao-.25
            for i in range(n):
                u=(i-(n-1)/2)*vao
                s.placa(nomes[k%len(nomes)],(u-w/2,0,.08),(u+w/2,0,.08),(u+w/2,.22,h),(u-w/2,.22,h),lampada=lampada); s.q((u+w/2,.24,.08),(u-w/2,.24,.08),(u-w/2,.24,h),(u+w/2,.24,h),'liso',(.12,.12,.14)); k+=1
        s.o,s.ang=v
    def banco_reservas(s,cor):
        s.caixa(-3.4,.9,0,3.4,1.0,1.9,cor=cor,faces='ftedc'); s.q((-3.4,.0,1.95),(3.4,.0,1.95),(3.4,1.05,2.05),(-3.4,1.05,2.05),'liso',cor); s.q((-3.4,1.05,2.04),(3.4,1.05,2.04),(3.4,.0,1.94),(-3.4,.0,1.94),'liso',hexa(cor)*.4)
        for x in (-3.4,3.35): s.caixa(x,0,0,x+.05,1,2,cor=(.55,.6,.65),faces='edf',rug=.2)
        s.caixa(-3.2,.45,.36,3.2,.85,.46,cor='#e8e8e4')
    def refletor(s,x,y,alt,n=(4,3),cor='#8d949a',mira=(0,0),torre=True):
        v=s.o,s.ang; an=math.atan2(mira[1]-y,mira[0]-x)+math.pi/2+math.pi/1; an=math.atan2(y-mira[1],x-mira[0])-math.pi/2; s.quadro(x,y,an)
        if torre:
            r=.9
            for a,b in ((-r,-r),(r,-r),(r,r),(-r,r)): s.tubo((a,b,0),(a*.45,b*.45,alt),.09,4,cor)
            k=int(alt/3.2)
            for i in range(k):
                z0,z1=alt*i/k,alt*(i+1)/k; f=lambda z: 1-.55*z/alt; g0,g1=f(z0)*r,f(z1)*r
                for (a,b),(c,e) in (((-1,-1),(1,-1)),((1,-1),(1,1)),((1,1),(-1,1)),((-1,1),(-1,-1))): s.tubo((a*g0,b*g0,z0),(c*g1,e*g1,z1),.04,3,cor)
        else: s.tubo((0,0,0),(0,0,alt),.14,6,cor,r2=.09)
        w,h=n[0]*.75,n[1]*.75; s.caixa(-w/2,-.25,alt-.2,w/2,.1,alt+h,cor=(.1,.1,.11),faces='tedcb')
        for i in range(n[0]):
            for j in range(n[1]): a,b=-w/2+(i+.12)*.75,alt-.2+(j+.14)*.75; s.q((a,-.27,b),(a+.57,-.27,b),(a+.57,-.33,b+.57),(a,-.33,b+.57),'liso',(1,.98,.92),lampada=1,rug=.2)
        s.o,s.ang=v
    # ---- pedacos da cidade ----
    def recorta(s,caixa,x,y,ang,esc=1,folga=.8,zmin=.05,so=None,limite=None):
        x0,y0,x1,y1=caixa; c=Vv((x0+x1)/2,(y0+y1)/2,0); co,si=math.cos(ang),math.sin(ang); R_=np.array([[co,-si,0],[si,co,0],[0,0,1]])
        for tipo,mat,v,ids in cidade()[2]:
            if tipo!=1 or mat[0]=='p' or mat[0]=='r' or (so and mat not in so): continue
            P=xyz(v); T=P[ids]; g=T.mean(1); k=(T[:,:,0].min(1)>x0-folga)&(T[:,:,0].max(1)<x1+folga)&(T[:,:,1].min(1)>y0-folga)&(T[:,:,1].max(1)<y1+folga)&(g[:,2]>zmin)
            if so and mat[0]!='x': k&=(np.hypot(g[:,0]-c[0],g[:,1]-c[1])<.8)&(T[:,:,2].max(1)<5)   # da arvore, so o tronco: nada de poste vizinho
            i=ids[k]
            if limite and mat[0]=='x' and len(i)>limite: i=i[s.r.permutation(len(i)//2)[:limite//2].repeat(2)*2+np.tile([0,1],limite//2)]
            if not len(i): continue
            u,inv=np.unique(i,return_inverse=True); b=v[u]; Q=(P[u]-c)*esc@R_.T+[x,y,0]; N=b[:,26:29].copy().view('i1').astype(float)/127@R_.T; U=b[:,12:20].copy().view('<f4').reshape(-1,2); C=b[:,20:26].copy().view('<u2').reshape(-1,3)/65535*4; E=b[:,29:32]/255.
            s.põe(mat,Q,N,U,C,E,inv.reshape(-1,3))
    def predios(s,k=1.,dx=0,dy=0,perto=0): # a mesma linha de predios e morros que se ve da rua; cada predio entra inteiro ou nao entra
        from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components; from scipy import ndimage as nd
        L=[]
        for tipo,mat,v,ids in cidade()[2]:
            if tipo!=0 or mat not in ('liso','s27'): continue
            P=xyz(v)
            if P[ids][:,:,2].max()<9 and mat=='liso': continue   # os fios dos postes das ruas nao entram
            ids=ids[P[ids][:,:,2].max(1)>.5]
            if not len(ids): continue
            _,w=np.unique(np.round(P,1),axis=0,return_inverse=True); w=w.reshape(-1); t=w[ids]; nv=w.max()+1; _,cc=connected_components(coo_matrix((np.ones(len(t)*2),(np.r_[t[:,0],t[:,1]],np.r_[t[:,1],t[:,2]])),(nv,nv)),False); ct=cc[t[:,0]]; T=P[ids]
            lo,hi=np.full((cc.max()+1,2),1e9),np.full((cc.max()+1,2),-1e9); np.minimum.at(lo,ct,T[:,:,:2].min(1)); np.maximum.at(hi,ct,T[:,:,:2].max(1)); L.append((mat,v,P,ids,ct,lo,hi,(hi-lo).max(1)>46))
        G=np.zeros((400,400),bool); cel=lambda q: np.clip(((q+400)/2).astype(int),0,399)
        for mat,v,P,ids,ct,lo,hi,morro in L:
            for c in np.unique(ct):
                if not morro[c]: a,b=cel(lo[c]-1),cel(hi[c]+1); G[a[0]:b[0]+1,a[1]:b[1]+1]=1
        lab,n=nd.label(G); cen=np.array(nd.center_of_mass(G,lab,range(1,n+1)))*2-399; tam=np.array([max(o[0].stop-o[0].start,o[1].stop-o[1].start) for o in nd.find_objects(lab)]); longe=np.r_[False,(np.hypot(cen[:,0],cen[:,1])>perto)&(tam>4)]  # lasca solta de ate 8 m nao e predio
        for mat,v,P,ids,ct,lo,hi,morro in L:
            baixo=np.full(len(lo),1e9); np.minimum.at(baixo,ct,P[ids][:,:,2].min(1)); antena=((hi-lo).max(1)<4)&(baixo>14)   # faixas claras da antena somem no ceu e ela parece aos pedacos
            meio=cel((lo+hi)/2); fica=(morro|longe[lab[meio[:,0],meio[:,1]]])&~antena; i=ids[fica[ct]]
            if not len(i): continue
            u,inv=np.unique(i,return_inverse=True); b=v[u]; s.põe(mat,P[u]*[k,k,1]+[dx,dy,0],b[:,26:29].copy().view('i1').astype(float)/127,b[:,12:20].copy().view('<f4').reshape(-1,2),b[:,20:26].copy().view('<u2').reshape(-1,3)/65535*4,b[:,29:32]/255.,inv.reshape(-1,3))
    ARV=[(-29.0,3.0),]
    def arvore(s,x,y,esc=1,n=170):
        if not hasattr(Cena,'tr'):
            from scipy import ndimage as nd
            Cp=np.concatenate([xyz(v)[i].mean(1) for t,m,v,i in cidade()[2] if t==1 and m=='xt37']); H,_,_=np.histogram2d(Cp[:,0],Cp[:,1],bins=(240,184),range=((-120,120),(-92,92))); l,k=nd.label(H>0); Cena.tr=[]
            for j in range(1,k+1):
                w=np.argwhere(l==j); 
                if 195<=H[l==j].sum()<=225: Cena.tr.append((w[:,0].mean()-119.5,w[:,1].mean()-91.5))
        a,b=Cena.tr[s.r.randint(len(Cena.tr))]; s.recorta((a-2.4,b-2.4,a+2.4,b+2.4),x,y,s.r.rand()*6.28,esc,0,.25,limite=n,so=('xt37','s12','s9','s35'))
    def chao(s,x0,y0,x1,y1,mat,cor,z=-.02,tam=8): s.q((x0,y0,z),(x1,y0,z),(x1,y1,z),(x0,y1,z),mat,cor,tam=tam,mundo=True)
    def entorno(s,mat,cor,tam=9,fora=230,z=-.03):   # chao em volta do gramado, em faixas para cada setor
        for x0,y0,x1,y1 in ((-60,40,60,75),(-60,-75,60,-40),(-95,-75,-60,75),(60,-75,95,75)):
            nx,ny=max(1,round((x1-x0)/24)),max(1,round((y1-y0)/24))
            for i in range(nx):
                for j in range(ny): s.chao(x0+(x1-x0)*i/nx,y0+(y1-y0)*j/ny,x0+(x1-x0)*(i+1)/nx,y0+(y1-y0)*(j+1)/ny,mat,cor,z,tam)
        for x0,y0,x1,y1 in ((-fora,75,fora,fora),(-fora,-fora,fora,-75),(-fora,-75,-95,75),(95,-75,fora,75)): s.chao(x0,y0,x1,y1,mat,cor,z-.02,tam*2)
    def grava(s,nome):
        mats=sorted({m for _,m in s.b}); b=b'VDE1'+struct.pack('<i',len(mats))+b''.join(m.encode().ljust(16,b'\0') for m in mats)+struct.pack('<i',len(s.b)); nt=nv=0
        for (j,m),l in sorted(s.b.items()):
            o=0; P,N,U,C,E,I=[],[],[],[],[],[]
            for p,n,u,c,e,i in l: P.append(p);N.append(n);U.append(u);C.append(c);E.append(e);I.append(i+o); o+=len(p)
            P,N,U,C,E=[np.concatenate(x) for x in (P,N,U,C,E)]; I=np.concatenate(I); N=N/np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-6)
            v=np.concatenate([P.astype('<f4').view('u1').reshape(-1,12),U.astype('<f4').view('u1').reshape(-1,8),np.clip(C/4*65535,0,65535).astype('<u2').view('u1').reshape(-1,6),np.round(N*127).astype('i1').view('u1').reshape(-1,3),np.clip(E*255,0,255).astype('u1')],1)
            b+=struct.pack('<iii',mats.index(m),len(P),I.size)+v.tobytes()+I.astype('<u4').tobytes(); nt+=len(I); nv+=len(P)
        # lugares: blocos de 14 m, os da frente primeiro
        S=np.array(s.seats) if s.seats else np.zeros((0,7)); G={}
        for q in S: G.setdefault((round(q[0]/15),round(q[1]/15),round(q[2]/14)),[]).append(q)
        b+=struct.pack('<i',len(G))
        for k,l in sorted(G.items()): l=np.array(l); l=l[s.r.permutation(len(l))]; l=l[np.argsort(-l[:,6],kind='stable')]; b+=struct.pack('<iii',len(l),int((l[:,6]>1).sum()),int((l[:,6]>0).sum()))+l[:,:6].astype('<f4').tobytes()
        open(D+nome+'.bin','wb').write(b); print(nome,'triangulos',nt,'vertices',nv,'pecas',len(s.b),'materiais',mats,'lugares',len(S),'blocos',len(G),'KB',len(b)//1024)
def reta(x0,y0,x1,y1,n,nx,ny): return [((x0+(x1-x0)*i/n,y0+(y1-y0)*i/n),(nx,ny)) for i in range(n+1)]
def anel(a,b,r,nx,ny,nc):   # retangulo de cantos redondos, sentido em que o lado de fora fica a direita... normal para fora
    c=[]; 
    for (cx,cy),t0 in (((a-r,b-r),0),((-(a-r),b-r),1),((-(a-r),-(b-r)),2),((a-r,-(b-r)),3)):
        n=ny if t0%2==0 else nx
        for i in range(nc): t=(t0+i/nc)*math.pi/2; c.append(((cx+r*math.cos(t),cy+r*math.sin(t)),(math.cos(t),math.sin(t))))
        t=(t0+1)*math.pi/2; n2=nx if t0%2==0 else ny; p=np.array((cx+r*math.cos(t),cy+r*math.sin(t))); q=np.array({0:(-(a-r),b),1:(-a,-(b-r)),2:(a-r,-b),3:(a,b-r)}[t0])
        for i in range(n2): c.append((tuple(p+(q-p)*i/n2),(math.cos(t),math.sin(t))))
    c.append(c[0]); return c[::-1]   # horario visto de cima: quem olha do campo ve da esquerda para a direita
ADS=[f'ad{i}' for i in range(16)]
CASAS=[(-88.3,36.3,-79.7,43.7),(-74.9,37.3,-65.9,44.3),(-89.9,53.7,-80.9,60.7),(-59.9,53.7,-50.9,60.7),(-74.9,-44.3,-65.9,-37.3),(-74.4,-60.7,-66.4,-53.7),(-59.9,-60.7,-50.9,-53.7),(-102.5,79.5,-93.5,86.5),(-88.5,-86.5,-79.5,-79.5),(-74.5,79.5,-65.5,86.5)]

def bairro():
    s=Cena(7); r=s.r; s.entorno('s4','#7d6a3c',10); terra='#a5764a'
    for a in ((-62,40,62,45),(-62,-45,62,-40)): s.chao(*a,'s14',terra,-.012,7)
    for a in ((-66,-45,-60,45),(60,-45,66,45)): s.chao(*a,'s14',terra,-.011,7)
    X,Y=63.4,44.2; s.alambrado([(-X,Y),(-24,Y)],2.6); s.alambrado([(24,Y),(X,Y)],2.6); s.alambrado([(X,Y),(X,-Y)],4.0,5); s.alambrado([(-X,-Y),(-X,Y)],4.0,5); s.alambrado([(X,-Y),(6,-Y)],2.2); s.alambrado([(2,-Y),(-X,-Y)],2.2)
    # arquibancada de cimento, cinco degraus, caiada
    s.arquibancada(reta(-22,45.2,22,45.2,6,0,1),5,.95,.46,.5,'#bdb6a6',3,lambda i,f:0,denso=.95,empe=.22,perto=5,frente=('#d8d3c4',.5),muro=.02); s.quadro(0,0,0)
    for i in range(6): x=-22+i*44/6; s.q((x,45.17,.02),(x+44/6,45.17,.02),(x+44/6,45.17,.30),(x,45.17,.30),'liso','#c23a2c' if i%2 else '#f0ede2')
    s.corrimao([((-22,50.1),(0,1)),((-7,50.1),(0,1)),((8,50.1),(0,1)),((22,50.1),(0,1))],2.4)
    # muro do fundo pintado, com o nome do campo
    s.quadro(0,53.5,0)
    for i in range(-5,6):
        x=i*11.; s.caixa(x-5.5,0,0,x+5.5,.2,2.3,'s9','#e9e2d0' if i%2 else '#dcd4bf','fc',base=.55); s.q((x-5.5,-.01,0),(x+5.5,-.01,0),(x+5.5,-.01,.7),(x-5.5,-.01,.7),'liso','#b9382b' if i%2 else '#23539c',(.7,.7,1,1))
    s.placa('vila',(-6,-.03,.75),(6,-.03,.75),(6,-.03,2.25),(-6,-.03,2.25))
    for i,x in ((0,-33),(4,-22),(1,22),(3,33)): s.placa(f'ad{i}',(x-4,-.03,.9),(x+4,-.03,.9),(x+4,-.03,1.9),(x-4,-.03,1.9))
    # vestiario de tijolo aparente e bar com toldo de zinco
    s.quadro(-41,47.2,0); s.caixa(-6,0,0,6,4.6,2.9,'s42','#a8623f','fted',base=.7); s.q((-6.4,-.7,2.85),(6.4,-.7,2.85),(6.4,5,3.5),(-6.4,5,3.5),'s34','#8b9391',rug=.6); s.q((-6.4,5,3.45),(6.4,5,3.45),(6.4,-.7,2.8),(-6.4,-.7,2.8),'s34','#3a3f3e')
    for x in (-3.6,2.6): s.q((x,-.02,0),(x+1,-.02,0),(x+1,-.02,2.1),(x,-.02,2.1),'s12','#2f5d8a')
    s.placa('vest',(-1.6,-.03,2.2),(1.6,-.03,2.2),(1.6,-.03,2.75),(-1.6,-.03,2.75)); s.caixa(3,1.2,3.2,4.8,3,4.5,cor='#2c62a8',rug=.5); 
    s.quadro(38,47.4,0); s.caixa(-4,0,0,4,4,2.7,'s9','#d9a441','ted',base=.7); s.caixa(-4,0,0,4,.25,1.05,'s9','#b9382b','fc'); s.q((-3.9,.6,1.05),(3.9,.6,1.05),(3.9,.6,2.6),(-3.9,.6,2.6),'liso',(.05,.045,.04)); s.q((-4.6,-1.9,2.35),(4.6,-1.9,2.35),(4.6,4.2,3.0),(-4.6,4.2,3.0),'s34','#a9b0ae',rug=.6); s.q((-4.6,4.2,2.95),(4.6,4.2,2.95),(4.6,-1.9,2.3),(-4.6,-1.9,2.3),'s34','#454b49')
    s.placa('bar',(-2.4,-.05,2.25),(2.4,-.05,2.25),(2.4,-.05,2.95),(-2.4,-.05,2.95))
    for x in (-4.4,4.4): s.tubo((x,-1.8,0),(x,-1.8,2.35),.05,4,'#5d6468')
    for x in (-2.6,1.8): s.caixa(x-.45,-1.3,.68,x+.45,-.4,.74,cor='#e8d23a'); s.tubo((x,-.85,0),(x,-.85,.68),.05,4,'#d8c02c'); [s.caixa(x+d-.2,-1.05,.42,x+d+.2,-.65,.46,cor='#e8d23a') for d in (-.85,.85)]
    for k in range(9): s.gente(r.uniform(-3.8,3.8),r.uniform(-2.4,-.3),0,r.uniform(-2.2,-.9),0,1,1,2)
    # quem ve o jogo no alambrado, em grupinhos
    s.quadro(0,0,0)
    for cx,cy,an,n in ((-50,Y+.9,-1.57,7),(-30,Y+.8,-1.57,5),(27,Y+.8,-1.57,6),(48,Y+.9,-1.57,6),(57,Y+1.2,-1.57,3),(-44,-Y-.8,1.57,6),(-25,-Y-.8,1.57,5),(-8,-Y-.9,1.57,4),(14,-Y-.8,1.57,6),(34,-Y-.8,1.57,5),(52,-Y-.9,1.57,4)):
        for k in range(n): s.gente(cx+(k-n/2)*.85+r.normal()*.15,cy+abs(r.normal())*.35*np.sign(cy),0,an+r.normal()*.25,0,1,1,2)
    for cy in (-24,-9,12,27):
        for sx in (-1,1):
            for k in range(r.randint(2,5)): s.gente(sx*(X+.9+abs(r.normal())*.4),cy+k*.9,0,math.pi if sx>0 else 0,0,1,1,2)
    # barranco gramado de um lado, com gente sentada
    for i in range(9):
        y0,y1=-34+i*7.6,-34+(i+1)*7.6; f=lambda y: 3.4*max(0,math.cos((y)/46*math.pi/2))**.7+.02
        s.q((72,y0,-.02),(72,y1,-.02),(83,y1,f(y1)),(83,y0,f(y0)),'s3','#5d7a35',tam=7,mundo=True) if False else s.q((72,y1,-.02),(72,y0,-.02),(83,y0,f(y0)),(83,y1,f(y1)),'s3','#5d7a35',tam=7,mundo=True); s.q((83,y1,f(y1)),(83,y0,f(y0)),(100,y0,f(y0)),(100,y1,f(y1)),'s4','#7b7440',tam=8,mundo=True)
        for k in range(3): 
            y=r.uniform(y0,y1); t=r.uniform(.25,.95); s.gente(72+11*t,y,f(y)*t-.36,math.pi+r.normal()*.2,0,0,1,2,True)
    # casas da vizinhanca, sem invadir a camera
    for i,x in enumerate(range(-84,90,14)): s.recorta(CASAS[i%len(CASAS)],x+r.uniform(-1,1),62.5+r.uniform(0,2.5),0 if CASAS[i%len(CASAS)][1]>0 else math.pi,limite=60)
    for i,x in enumerate(range(-77,84,14)): s.recorta(CASAS[(i*3+1)%len(CASAS)],x+r.uniform(-1,1),-60-r.uniform(0,3),math.pi if CASAS[(i*3+1)%len(CASAS)][1]>0 else 0,limite=60)
    for i,y in enumerate(range(-42,44,14)): s.recorta(CASAS[(i*7+2)%len(CASAS)],-82-r.uniform(0,3),y,math.pi/2 if CASAS[(i*7+2)%len(CASAS)][1]>0 else -math.pi/2,limite=60)
    for x,y in ((-58,50),(-29,56.5),(30,50.5),(52,50),(60,57),(-68,30),(-70,-14),(-69,-36),(70,-41),(71,42),(-50,-50),(-20,-49),(22,-50),(46,-49),(62,-52)): s.arvore(x,y,r.uniform(.95,1.35))
    for x,y in ((-40,Y+1.6),(40,Y+1.6),(-40,-Y-1.6),(40,-Y-1.6)): s.refletor(x,y,9.5,(2,1),'#6b5a45',torre=False)
    # postes da rua e fios
    for sx in range(-90,91,30): s.quadro(sx,56.8,0); s.tubo((0,0,0),(0,0,8),.14,5,'#8f8a80'); s.caixa(-1,-.05,7.3,1,.05,7.4,cor='#6b5a45'); [s.tubo((d,0,7.45),(d+30,0,7.45),.02,3,(.03,.03,.03)) for d in (-.8,0,.8) if sx<90]
    s.quadro(0,0,0); s.predios(1.25,0,0,150); s.grava('bairro')

def municipal():
    s=Cena(21); r=s.r; s.entorno('s6','#8d8f8b',6); azul,ama,br='#1f4fa8','#f0bb2c','#e9e7de'
    for a in ((-66,40,66,46),(-66,-46,66,-40)): s.chao(*a,'s3','#38602a',-.012,7)
    for a in ((-68,-46,-60,46),(60,-46,68,46)): s.chao(*a,'s3','#38602a',-.011,7)
    s.placas_beira(ADS,61.6,42.4,.9)
    # arquibancada principal: 15 degraus, coberta so no meio
    cores=[azul,ama,azul,br,azul,ama,azul]; N=14; cam=reta(-52,46.8,52,46.8,N,0,1); cob=lambda i: 4<=i<=9
    s.arquibancada(cam,15,.92,.46,1.1,'#a9a69c',2,lambda i,f: 0,cadeira=lambda i,f: ([azul,ama,br][(f//2)%3] if cob(i) else None),luz=lambda t:1.,frente=(azul,1.1),denso=.68,muro=.75)
    for i in range(N): # faixa pintada na mureta
        s.quadro(-52+(i+.5)*104/N,46.77,0); w=104/N/2; s.q((-w,0,1.25),(w,0,1.25),(w,0,1.6),(-w,0,1.6),'liso',ama)
    s.corrimao([((-52+i*104/14,46.9),(0,1)) for i in range(15)],1.85,0,.55,meio=False)
    s.quadro(0,0,0)
    # cobertura parcial: pilares, tesouras e telha metalica
    xs=np.linspace(-22.3,22.3,7); y0,y1=46.5,61.2
    for x in xs:
        s.tubo((x,59.6,7),(x,59.6,13.4),.2,6,'#dfe3e4'); s.tubo((x,59.6,11.4),(x,y0+1,13.0),.10,4,'#dfe3e4'); s.tubo((x,59.6,13.3),(x,y0+.2,14.3),.13,4,'#dfe3e4'); 
        for k in range(4): a=y0+1+k*3.3; s.tubo((x,a,13.0-(a-y0-1)*.125),(x,a+1.6,14.1-(a-y0)*.06),.05,3,'#dfe3e4')
    for a,b in zip(xs[:-1],xs[1:]):
        s.q((a,y0,14.4),(b,y0,14.4),(b,y1,13.3),(a,y1,13.3),'s34','#c9d2d6',rug=.55); s.q((a,y1,13.24),(b,y1,13.24),(b,y0,14.34),(a,y0,14.34),'s34','#6d777c'); s.q((a,y0-.02,13.9),(b,y0-.02,13.9),(b,y0-.02,14.55),(a,y0-.02,14.55),'liso',azul)
    s.placa('municipal',(-17,y0-.06,13.86),(17,y0-.06,13.86),(17,y0-.06,15.4),(-17,y0-.06,15.4),verso=True)
    # cabine de imprensa sob a cobertura
    s.quadro(0,60.7,8.0); s.caixa(-9,0,.4,9,2.6,3.6,'s9',br,'fted'); s.q((-8.6,-.02,1.2),(8.6,-.02,1.2),(8.6,-.02,2.7),(-8.6,-.02,2.7),'liso',(.05,.07,.09),rug=.12,met=.1); [s.q((x-.06,-.04,1.2),(x+.06,-.04,1.2),(x+.06,-.04,2.7),(x-.06,-.04,2.7),'liso',br) for x in (-5.7,-2.9,0,2.9,5.7)]
    # lado oposto: degraus baixos e descobertos, com a torcida visitante numa ponta
    s.quadro(0,0,0); cam=reta(50,-46.8,-50,-46.8,12,0,-1); s.arquibancada(cam,9,.92,.42,.9,'#b3afa4',2,lambda i,f: None if i==2 else (1 if i<2 else 0),frente=(br,.9),denso=.70,muro=.8,luz=lambda t:1.); s.alambrado([(50-100/12*2-1,-46.9),(50-100/12*2-1,-55)],2.2,3,z=1.3); s.alambrado([(50-100/12*3+1,-46.9),(50-100/12*3+1,-55)],2.2,3,z=1.3)
    # atras de um gol, geral em curva; do outro, muro pintado com o nome do estadio
    cam=reta(68.5,33,68.5,-33,8,1,0); s.arquibancada(cam,9,.92,.44,1.0,'#a9a69c',2,lambda i,f: 0,frente=(azul,1.0),denso=.70,muro=.8,empe=.5)
    for k,(y,n) in enumerate(((20,'faixa0'),(0,'faixa1'),(-20,'faixa2'))): s.quadro(68.45,y,-math.pi/2); s.placa(n,(-5,-.03,.45),(5,-.03,.45),(5,-.03,1.7),(-5,-.03,1.7))
    s.quadro(-70,0,math.pi/2)
    for i in range(-5,6): s.caixa(i*8-4,0,0,i*8+4,.3,3.4,'s9',br,'ftc',base=.6); s.q((i*8-4,-.02,0),(i*8+4,-.02,0),(i*8+4,-.02,1),(i*8-4,-.02,1),'liso',azul if i%2 else ama,(.75,.75,1,1))
    s.placa('municipal',(-14,-.05,1.15),(14,-.05,1.15),(14,-.05,3.2),(-14,-.05,3.2))
    s.quadro(-73,0,math.pi/2); s.caixa(-6,0,5.2,6,.8,9.8,cor=(.03,.035,.04),faces='ftedc'); s.placa('telao',(-5.6,-.03,5.6),(5.6,-.03,5.6),(5.6,-.03,9.4),(-5.6,-.03,9.4),lampada=1); [s.tubo((x,.4,0),(x,.4,5.2),.2,6,'#8d949a') for x in (-4,4)]
    # entrada dos times, bancos, torres, alambrado
    s.quadro(-7,46.6,0); s.caixa(-2.2,-.6,0,2.2,.4,2.5,'liso',azul,'ftedc'); s.q((-1.6,-.62,0),(1.6,-.62,0),(1.6,-.62,2.1),(-1.6,-.62,2.1),'liso',(.02,.02,.025)); s.placa('entra',(-1.6,-.64,2.1),(1.6,-.64,2.1),(1.6,-.64,2.48),(-1.6,-.64,2.48))
    for x in (-14,10): s.quadro(x,44.0,0); s.banco_reservas(azul if x<0 else '#8f959a')
    for x,y in ((-66,50),(66,50),(-66,-50),(66,-50)): s.refletor(x,y,24,(4,4))
    for x,n in ((-40,'setor'),(38,'setor')): s.quadro(x,61.2,0); s.placa(n,(-3,.0,8.4),(3,.0,8.4),(3,.0,9.4),(-3,.0,9.4),verso=True)
    s.quadro(0,0,0)
    for i,x in enumerate(range(-88,92,14)): s.recorta(CASAS[i%len(CASAS)],x,-72-r.uniform(0,3),math.pi if CASAS[i%len(CASAS)][1]>0 else 0,limite=60)
    for i,y in enumerate(range(-30,34,14)): s.recorta(CASAS[(i*3)%len(CASAS)],-92,y,math.pi/2 if CASAS[(i*3)%len(CASAS)][1]>0 else -math.pi/2,limite=60)
    for x,y in ((-60,56),(60,56),(-76,38),(-77,-26),(-78,16),(-58,-60),(58,-60),(-30,-62),(20,-62),(84,30),(85,-10),(84,-34)): s.arvore(x,y,r.uniform(1.1,1.6))
    s.predios(1.12,0,0,110); s.grava('municipal')

def grande():
    s=Cena(33); r=s.r; s.entorno('s6','#5e646a',6); ver,cin,esc='#17548f','#cfd6da','#23292f'
    for a in ((-66,40,66,45),(-66,-45,66,-40)): s.chao(*a,'liso','#24482c',-.012)
    for a in ((-67,-45,-60,45),(60,-45,67,45)): s.chao(*a,'liso','#24482c',-.011)
    s.placas_beira([ADS[i] for i in (8,9,10,11,15,1,5,13)],61.4,42.0,1.0,8.3,1)
    a0,b0=66.0,46.2; cam=anel(a0,b0,9,10,7,3); n=len(cam)-1; f1,p1,h1,z1=18,.86,.40,1.0
    vis=lambda i: cam[i][0][0]>58 and cam[i][0][1]<-22 or (cam[i][0][0]>40 and cam[i][0][1]<-46)
    sep=[i for i in range(n) if vis(i)]; borda={sep[0]-1,sep[-1]+1} if sep else set()
    setor=lambda i,f: None if i in borda and f%3 else (1 if vis(i) else 0)
    faixa=lambda i,f: cin if (f//3)%6==2 or i%7==3 and f>9 else ver
    s.arquibancada(cam,f1,p1,h1,z1,'#7d8286',2,setor,cadeira=faixa,luz=lambda t:1-.30*max(0,t-.55)/.45,frente=('#1b2530',1.0),denso=.80,muro=.85,fundo=False,empe=.12)
    s.corrimao(cam,z1+.85,.1,.45,'#d7dbde',False)
    # parede entre os aneis: camarotes de vidro, vomitorios e placa de luz
    o1=f1*p1; zt=z1+(f1-1)*h1; P=[(np.array(p),np.array(q)) for p,q in cam]; pt=lambda i,o,z: np.append(P[i][0]+P[i][1]*o,z)
    z2=zt+4.3; f2,p2,h2=15,.84,.56; rec=1.6
    for i in range(n):
        a,b=lambda o,z: pt(i,o,z),lambda o,z: pt(i+1,o,z)
        s.q(a(o1,zt-.02),b(o1,zt-.02),b(o1+3.4,zt-.02),a(o1+3.4,zt-.02),'s35','#6b7075',(.6,.6,.35,.35),mundo=True)
        s.q(a(o1+3.4,zt),b(o1+3.4,zt),b(o1+3.4,z2),a(o1+3.4,z2),'liso',(.10,.13,.17) if i%2 else (.03,.03,.035),(.8,.8,.5,.5),.15 if i%2 else .9,.15 if i%2 else 0,mundo=True)
        if i%2: s.q(a(o1+3.35,zt+2.5),b(o1+3.35,zt+2.5),b(o1+3.35,zt+2.75),a(o1+3.35,zt+2.75),'liso',(1,.86,.62),lampada=1,mundo=True)
        s.q(a(o1-rec,z2-.95),b(o1-rec,z2-.95),b(o1-rec,z2+.15),a(o1-rec,z2+.15),'liso','#e8edf0',mundo=True); s.q(a(o1-rec-.02,z2-.62),b(o1-rec-.02,z2-.62),b(o1-rec-.02,z2-.18),a(o1-rec-.02,z2-.18),'liso',(.10,.38,.85) if (i//2)%2 else (.85,.9,.95),lampada=1,mundo=True)
        s.q(b(o1-rec,z2-.95),a(o1-rec,z2-.95),a(o1+3.4,z2-.6),b(o1+3.4,z2-.6),'s35','#4a4f54',(.5,.5,.3,.3),mundo=True)
    cam2=[(tuple(p+q*(o1-rec)),tuple(q)) for p,q in P]
    s.arquibancada(cam2,f2,p2,h2,z2+.15,'#74797d',2,setor,cadeira=lambda i,f: cin if (f//3)%4==1 else ver,luz=lambda t:.78-.26*t,frente=('#e8edf0',.02),denso=.84,muro=.75,empe=.10,perto=0)
    # cobertura em anel, com trelicas, pilares atras e refletores na borda
    ob,of=o1-rec+f2*p2+1.8,o1-6.5; zb,zf=z2+f2*h2+6.0,z2+f2*h2+8.6
    for i in range(n):
        a,b=lambda o,z: pt(i,o,z),lambda o,z: pt(i+1,o,z)
        s.q(a(of,zf),b(of,zf),b(ob,zb),a(ob,zb),'s34','#dfe5e8',rug=.5,mundo=True); s.q(b(of,zf-.35),a(of,zf-.35),a(ob,zb-.35),b(ob,zb-.35),'s34','#8e979c',(.9,.9,.5,.5),mundo=True) if False else s.q(a(ob,zb-.35),b(ob,zb-.35),b(of,zf-.35),a(of,zf-.35),'s34','#8e979c',(.5,.5,.9,.9),mundo=True)
        s.q(a(of,zf-1.1),b(of,zf-1.1),b(of,zf+.25),a(of,zf+.25),'liso','#f2f5f6',mundo=True); s.q(b(of+.1,zf-1.1),a(of+.1,zf-1.1),a(of+.1,zf),b(of+.1,zf),'liso','#7d868b',mundo=True)
        s.q(b(ob+.3,0),a(ob+.3,0),a(ob+.3,zb),b(ob+.3,zb),'s34','#aeb8bd',(.6,.6,1,1),mundo=True)
        v=s.o,s.ang; s.quadro(0,0,0); m=lambda t: (zf-.4)*(1-t)+(zb-.4)*t; O=lambda t: of*(1-t)+ob*t
        s.tubo(a(O(0),zf-1.6),a(O(1),zb-2.0),.13,4,'#e6eaec'); 
        for k in range(5): s.tubo(a(O(k/5),m(k/5)),a(O((k+.5)/5),m((k+.5)/5)-1.4),.06,3,'#e6eaec'); s.tubo(a(O((k+.5)/5),m((k+.5)/5)-1.4),a(O((k+1)/5),m((k+1)/5)),.06,3,'#e6eaec')
        s.tubo(a(ob-.6,z2+f2*h2-1),a(ob-.6,zb),.28,6,'#e6eaec'); s.o,s.ang=v
        if i%2==0:
            for k in range(3): t0,t1=(k+.15)/3,(k+.8)/3; p=lambda t,z,o: np.append((P[i][0]*(1-t)+P[i+1][0]*t)+(P[i][1]*(1-t)+P[i+1][1]*t)*o,z); s.q(p(t0,zf-.95,of-.25),p(t1,zf-.95,of-.25),p(t1,zf-.25,of-.02),p(t0,zf-.25,of-.02),'liso',(1,.98,.93),lampada=1,rug=.2,mundo=True)
    for sx,an in ((1,-math.pi/2),(-1,math.pi/2)):
        s.quadro(sx*(a0+of+1.5),0,an); s.caixa(-9,.3,zf-9,9,1.0,zf-2.4,cor=(.03,.035,.04),faces='ftedcb'); s.placa('telao',(-8.7,.27,zf-8.7),(8.7,.27,zf-8.7),(8.7,.27,zf-2.7),(-8.7,.27,zf-2.7),lampada=1)
    for y,an in ((b0+o1-rec,0),(-(b0+o1-rec),math.pi)): s.quadro(0,y,an); s.placa('arena',(-15,-.05,z2-.93),(15,-.05,z2-.93),(15,-.05,z2+.13),(-15,-.05,z2+.13))
    for x,nm in ((-30,'faixa3'),(30,'faixa3')): s.quadro(x,b0,0); s.placa(nm,(-6,-.04,.35),(6,-.04,.35),(6,-.04,1.7),(-6,-.04,1.7))
    s.quadro(-8,46.1,0); s.caixa(-3,-1.4,0,3,.3,2.7,cor='#e8edf0',faces='fedc'); s.q((-2.3,-1.42,0),(2.3,-1.42,0),(2.3,-1.42,2.2),(-2.3,-1.42,2.2),'liso',(.015,.015,.02))
    for x in (-18,10): s.quadro(x,43.9,0); s.banco_reservas('#17548f' if x<0 else '#7d8286')
    s.quadro(0,0,0); s.grava('grande')

def ct():
    s=Cena(5); r=s.r; s.entorno('s3','#3c652c',9); azul,ama='#1f4fa8','#f0bb2c'
    for a in ((-70,42,70,47),(-70,-47,70,-42)): s.chao(*a,'s6','#a3a5a0',-.012,5)
    X,Y=66.5,48.5; s.alambrado([(-X,Y),(X,Y)],1.2,5); s.alambrado([(X,Y),(X,-Y)],5.2,6); s.alambrado([(-X,-Y),(-X,Y)],5.2,6); s.alambrado([(X,-Y),(-X,-Y)],1.2,5)
    # predio do CT: terreo de vidro, varanda e letreiro
    s.quadro(-14,58,0); s.caixa(-26,0,0,26,11,3.6,'s9','#e9e7de','ted'); s.caixa(-26,2.6,3.6,26,11,7.4,'s9','#e9e7de','ftedc'); s.q((-26,.0,3.45),(26,.0,3.45),(26,2.6,3.45),(-26,2.6,3.45),'s35','#b8b6ae'); s.q((-26,2.6,3.2),(26,2.6,3.2),(26,-1.4,3.2),(-26,-1.4,3.2),'s35','#77766f') ; s.q((-26,-1.4,3.2),(26,-1.4,3.2),(26,-1.4,3.7),(-26,-1.4,3.7),'liso',azul); s.q((-26,-1.4,3.7),(26,-1.4,3.7),(26,2.6,3.7),(-26,2.6,3.7),'s6','#a9aaa5',tam=5)
    for i in range(13):
        x=-26+i*4; s.q((x+.12,1.0,.25),(x+3.88,1.0,.25),(x+3.88,1.0,3.0),(x+.12,1.0,3.0),'liso',(.07,.11,.15),rug=.10,met=.12); s.caixa(x-.12,.9,0,x+.12,1.1,3.2,cor='#d7dbde',faces='fed'); s.tubo((x,-1.2,0),(x,-1.2,3.2),.09,5,'#e9e7de')
        s.q((x+.5,2.58,4.7),(x+3.5,2.58,4.7),(x+3.5,2.58,6.5),(x+.5,2.58,6.5),'liso',(.06,.09,.13),rug=.12,met=.1)
    s.q((-26,1.05,0),(26,1.05,0),(26,1.05,.25),(-26,1.05,.25),'liso',azul); s.placa('ct',(-9,2.5,7.0),(9,2.5,7.0),(9,2.5,8.9),(-9,2.5,8.9),verso=True); s.corrimao([((-14-26+i*4.,56.7),(0,1)) for i in range(14)],3.7,0,1.0)
    # galpao da academia com telha metalica
    s.quadro(34,58,0); s.caixa(-14,0,0,14,12,5,'s34','#c3cbd0','fted',tam=5); s.q((-14.5,-.6,5),(14.5,-.6,5),(14.5,6,6.8),(-14.5,6,6.8),'s34',azul,rug=.55); s.q((14.5,12.6,5),(-14.5,12.6,5),(-14.5,6,6.8),(14.5,6,6.8),'s34',azul,rug=.55); [s.q((x,-.03,.2),(x+5,-.03,.2),(x+5,-.03,3.6),(x,-.03,3.6),'liso',(.06,.09,.12),rug=.15,met=.1) for x in (-12,-3,6)]
    # campo ao lado, com as linhas
    s.quadro(0,0,0); s.chao(-50,-118,50,-58,'s2','#467334',-.01,9)
    for x0,y0,x1,y1 in ((-50,-58.12,50,-58),(-50,-118,50,-117.88),(-50,-118,-49.88,-58),(49.88,-118,50,-58),(-.06,-118,.06,-58),(-50,-72,-34,-71.88),(-50,-104,-34,-103.88),(-34.12,-104,-34,-72),(34,-104,34.12,-72),(34,-72,50,-71.88),(34,-104,50,-103.88)): s.chao(x0,y0,x1,y1,'liso',(.75,.78,.72),.0)
    def trave(x,y,an,w=5.,h=2.1):
        s.quadro(x,y,an); [s.tubo((q,0,0),(q,0,h),.05,5,(.85,.86,.86)) for q in (-w/2,w/2)]; s.tubo((-w/2,0,h),(w/2,0,h),.05,5,(.85,.86,.86)); [s.tubo((q,0,h),(q,1.3,0),.03,4,(.6,.62,.64)) for q in (-w/2,w/2)]; s.tubo((-w/2,1.3,0),(w/2,1.3,0),.03,4,(.6,.62,.64)); s.q((-w/2,1.3,0),(w/2,1.3,0),(w/2,0,h),(-w/2,0,h),'grade',(.85,.86,.88),uv=[(0,2),(w,2),(w,0),(0,0)])
    trave(-50,-88,math.pi/2,7.3,2.44); trave(50,-88,-math.pi/2,7.3,2.44); trave(-30,45,0); trave(-22,45,0); trave(38,45,0)
    # apoio: bancos, bonecos de barreira, cones, bolas, bebedouro
    for x in (-8,8): s.quadro(x,44.4,0); s.banco_reservas(azul)
    for k in range(6): s.quadro(20+k*.75,44.8,0); s.tubo((0,0,.12),(0,0,1.25),.17,7,ama,r2=.23); s.tubo((0,0,1.25),(0,0,1.42),.23,7,ama,r2=.08); s.tubo((0,0,1.42),(0,0,1.74),.11,7,ama,r2=.10); s.caixa(-.28,-.2,0,.28,.2,.12,cor=(.05,.05,.06))
    for k in range(10): s.quadro(28+k*.42,44.6+(k%2)*.4,0); s.tubo((0,0,0),(0,0,.32),.14,7,'#f06a1e',r2=.025)
    s.quadro(-16,45,0); s.caixa(-1.1,-.4,.35,1.1,.4,.42,cor='#8d949a'); [s.tubo((x,-.35,0),(x,-.35,1.0),.03,3,'#8d949a') for x in (-1.1,1.1)]; [s.tubo((x-.105,y-.0,.53),(x+.105,y,.53),.07,6,(.9,.9,.88),r2=.07) for x in (-.8,-.5,-.2,.1,.4,.7) for y in (-.18,.12)]
    for k,n in enumerate(('ad9','ad14','ad2','ad8')): s.quadro(-45+k*30,-Y+.2,math.pi); s.placa(n,(-4,0,.1),(4,0,.1),(4,0,1.1),(-4,0,1.1),verso=True)
    for x,y in ((-66,52),(66,52),(-66,-52),(66,-52)): s.refletor(x,y,14,(3,2),torre=False)
    s.quadro(0,0,0)
    for i in range(20): s.arvore(-95+i*10+r.uniform(-2,2),82+r.uniform(-3,3),r.uniform(1.2,1.8),130)
    for sx in (-1,1):
        for i in range(10): s.arvore(sx*(77+r.uniform(0,5)),-54+i*12,r.uniform(1.2,1.7),130)
    s.predios(1.35,0,0,170); s.grava('ct')
if __name__=='__main__':
    for f in (bairro,municipal,grande,ct):
        if len(sys.argv)<2 or f.__name__ in sys.argv[1:]: f()
