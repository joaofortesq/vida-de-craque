# Biblioteca de materiais da cidade: fotos CC0 do Poly Haven viram texturas de 512 pontos ja comprimidas (ETC2).
#   python3 ferramentas/cidade/materiais.py [pasta das fotos]      (baixa sozinho o que faltar)
# Cada material sai em dois arquivos: NOME.etc (cor) e NOME_n.etc (relevo em RG, aspereza em B). Um JPG de 256 pontos
# fica ao lado como reserva, para o aparelho que nao aceitar ETC2 ou se o arquivo estiver estragado.
import numpy as np, os, struct, sys, json, glob, urllib.request
from PIL import Image, ImageDraw, ImageFilter
import etcpak
R=os.path.abspath(os.path.join(os.path.dirname(__file__),'../..'))+'/'; CID=R+'platform/android/app/src/main/assets/media/cidade/'; SAI=CID+'mat/'
SRC=(sys.argv[1] if len(sys.argv)>1 else '/tmp/ph/src').rstrip('/')+'/'; os.makedirs(SRC,exist_ok=True); os.makedirs(SAI,exist_ok=True)
URL='https://raw.githubusercontent.com/zuujis-cc0/polyhaven-textures-%s/HEAD/%s/1k/%s_%s_1k.jpg'
DE={'painted_plaster_wall':'concrete-2','white_plaster_02':'concrete-3','white_stucco_02':'concrete-3','peeling_painted_wall':'concrete-2','scuffed_cement':'concrete-3','concrete_wall_008':'concrete','concrete_wall_007':'concrete','brushed_concrete':'concrete',
 'painted_brick':'brick-and-block-3','red_brick':'brick-and-block-3','large_red_bricks':'brick-and-block-2','clay_plaster':'concrete','clay_roof_tiles':'ceramic','clay_roof_tiles_02':'ceramic','asbestos_sheet_02':'concrete','box_profile_metal_sheet':'metal',
 'painted_metal_shutter':'metal','concrete_pavement':'brick-and-block-2','hexagonal_concrete_paving':'brick-and-block-2','asphalt_04':'asphalt-and-bitumen','wood_shutter':'wood-4','cotton_jersey':'textiles-and-leather','rough_linen':'textiles-and-leather-2',
 'blue_metal_plate':'metal','green_metal_rust':'metal','weathered_pvc_tank':'plastic-and-rubber','long_white_tiles':'ceramic'}
def foto(n,m):
    f=f'{SRC}{n}_{m}.jpg'
    if not os.path.exists(f):
        try: urllib.request.urlretrieve(URL%(DE[n],n,n,m),f)
        except Exception as e: print('sem',n,m,e); return None
    im=Image.open(f).convert('RGB'); return np.asarray(im.resize((1024,1024),Image.LANCZOS) if im.size!=(1024,1024) else im,float)/255
lin=lambda c: np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4); lum=lambda c: c@np.array([.2126,.7152,.0722])
def baixa(a,s): # borra dando a volta: a emenda continua certa
    k=np.fft.fftfreq(a.shape[0])[:,None]**2+np.fft.fftfreq(a.shape[1])[None]**2; g=np.exp(-2*(np.pi*s)**2*k)
    return np.real(np.fft.ifft2(np.fft.fft2(a,axes=(0,1))*(g[...,None] if a.ndim==3 else g),axes=(0,1)))
red=lambda x,n: x.reshape(n,x.shape[0]//n,n,x.shape[1]//n,-1).mean((1,3))
def etc(nome,a,reserva=True):
    # linha 0 do arquivo = parte de baixo da parede
    a=np.clip(a,0,1)[::-1]; n=[]; h,w=a.shape[:2]; b=a
    while True:
        x=(b*255+.5).astype('u1'); x=np.dstack([x,np.full(x.shape[:2],255,'u1')]); hh,ww=x.shape[:2]
        y=np.pad(x,((0,max(0,4-hh)),(0,max(0,4-ww)),(0,0)),mode='edge'); n.append(etcpak.compress_etc2_rgb(y.copy(order='C').tobytes(),y.shape[1],y.shape[0]))
        if hh==1 and ww==1: break
        b=b.reshape(max(1,hh//2),2 if hh>1 else 1,max(1,ww//2),2 if ww>1 else 1,3).mean((1,3))
    open(SAI+nome+'.etc','wb').write(b'VDT1'+struct.pack('<iii',w,h,len(n))+b''.join(struct.pack('<i',len(q))+q for q in n))
    if reserva: Image.fromarray((red(a,min(256,h))*255+.5).astype('u1')).save(SAI+nome+'.jpg',quality=82)
info={}
def grava(nome,c,rel,rug,tam,cor=None):
    # c: cor linear 1024x1024x3; guarda a raiz, com o ponto mais claro em 1. O jogo multiplica pela tinta que vem no vertice
    c=red(np.clip(c,0,None),512); mt=np.percentile(c,99.7); c=np.clip(c/mt,0,1); r=red(np.dstack([rel[...,0],rel[...,1],rug]),512)
    etc(nome,np.sqrt(c)); etc(nome+'_n',r); info[nome]=dict(media=[round(float(x),4) for x in c.mean((0,1))],tam=tam,cor=[round(float(x),4) for x in (cor if cor is not None else c.mean((0,1))*mt)]); print(nome,info[nome])
def mapa(n):
    d=lin(foto(n,'diff')); g=foto(n,'nor_gl'); r=foto(n,'rough'); a=foto(n,'ao'); a=np.ones((1024,1024)) if a is None else a[...,0]
    return d*(.35+.65*a[...,None]),g,r[...,0]
def tinta(c,forca=1.,croma=.35,chapa=.6):
    # vira base clara para receber a cor da parede: tira a cor media e a mancha larga demais, que denuncia a repeticao
    m=c.mean((0,1)); q=c/m; larga=baixa(q,120); q=q/(1+(larga-1)*chapa); l=lum(c)/lum(m[None])[0]; l=l/(1+(baixa(l,120)-1)*chapa); q=l[...,None]*(1-croma)+q*croma; return np.clip(1+(q-1)*forca,.05,None)
def plano(c,chapa=.6): m=c.mean((0,1)); return c/(1+(baixa(c/m,120)-1)*chapa)
def ruido(f,s=0):
    r=np.random.RandomState(s).rand(1024,1024); k=baixa(r,1024/f/6); return (k-k.mean())/k.std()
def normal(h,k=1.): gx=(np.roll(h,-1,1)-np.roll(h,1,1))*k; gy=(np.roll(h,1,0)-np.roll(h,-1,0))*k; n=1/np.sqrt(1+gx*gx+gy*gy); return np.dstack([-gx*n*.5+.5,-gy*n*.5+.5,n])
def soma(a,b): return np.clip(a+b-.5,0,1)

def tudo():
    for nome,f,forca,croma,tam in (('m_liso','painted_plaster_wall',.75,.3,2.6),('m_velho','white_plaster_02',.6,.45,3.2),('m_grosso','white_stucco_02',.85,.4,1.9),('m_tijpin','painted_brick',.75,.12,2.2),('m_enrolar','painted_metal_shutter',.8,.3,2.2)):
        c,g,r=mapa(f); grava(nome,tinta(c,forca,croma),g,r,tam)
    c,g,r=mapa('peeling_painted_wall'); m=np.array([.27,.10,.085]); v=np.abs(c/lum(c)[...,None]-m/lum(m[None])[0]).sum(2); v=np.clip((baixa(v,2)-.55)/.5,0,1)[...,None]  # so a tinta recebe a cor; o buraco fica cimento
    grava('m_casca',tinta(c,1.1,.15,.3)*(1-v)+v*np.array([.62,.58,.50])*(lum(c)/lum(c).mean())[...,None],g,r,3.4)
    c,g,r=mapa('scuffed_cement'); grava('m_cru',plano(c,.4),g,r,3.0)
    c,g,r=mapa('concrete_wall_008'); grava('m_concreto',tinta(c,.9,.4,.5),g,r,3.0)
    c,g,r=mapa('red_brick'); grava('m_tijolo',plano(c),g,r,1.9)
    c,g,r=mapa('clay_roof_tiles_02'); grava('m_telha',plano(c,.4)*np.array([.86,.9,.95]),g,r,3.4)
    c,g,r=mapa('clay_roof_tiles'); grava('m_telhavelha',plano(c,.4)*1.35,g,r,3.4)
    c,g,r=mapa('asbestos_sheet_02'); grava('m_fibro',plano(c,.3)*1.35,g,r,2.4)
    c,g,r=mapa('box_profile_metal_sheet'); grava('m_zinco',tinta(c,.9,.1),g,r,2.6)
    c,g,r=mapa('concrete_pavement'); grava('m_calcada',plano(c,.5),g,r,2.4)
    c,g,r=mapa('hexagonal_concrete_paving'); grava('m_hexa',plano(c,.5),g,r,1.9)
    c,g,r=mapa('wood_shutter'); grava('m_madeira',tinta(c,.95,.45),g,r,1.5)
    c,g,r=mapa('long_white_tiles'); grava('m_azulejo',tinta(c,1.,.5),g,r,1.3)
    # asfalto: o desenho que ja existia (trinca, remendo, bueiro) com o grao da foto por cima
    v=np.asarray(Image.open(CID+'s5.jpg').convert('RGB').resize((1024,1024),Image.BICUBIC),float)[::-1]/255; vn=np.asarray(Image.open(CID+'n5.jpg').convert('RGB').resize((1024,1024),Image.BICUBIC),float)[::-1]/255
    c,g,r=mapa('asphalt_04'); q=lambda a: np.tile(a[::2,::2],(2,2,1) if a.ndim==3 else (2,2)); k=q(tinta(c,.95,.2,.9)); grava('m_asfalto',v**2*k,soma(vn[...,:2]*.6+.2,(q(g)[...,:2]-.5)*.8+.5),np.clip(vn[...,2]*.5+q(r)*.5,0,1),6)
    # bloco de concreto e tijolo baiano: juntas desenhadas na medida brasileira, materia tirada das fotos
    def assenta(L,H,j,nx,ny):  # 1024 pontos = nx pecas por ny fiadas
        y,x=np.mgrid[0:1024,0:1024]; on=ruido(26,3)*1.6; on2=ruido(26,4)*1.6; fy=(y+on)/1024*ny; li=np.floor(fy); fx=((x+on2)/1024*nx+(li%2)*.5); co=np.floor(fx); dx=np.abs(fx-co-.5)*2; dy=np.abs(fy-li-.5)*2
        b=np.minimum((1-dx)*L/2,(1-dy)*H/2); pe=np.clip((b-j)/.004+.5,0,1); id_=((co%nx)*7.13+(li%ny)*3.71); sorte=np.modf(np.abs(np.sin(id_*12.9898)*43758.5453))[0]; return pe,sorte,fy-li,fx-co
    c,g,r=mapa('brushed_concrete'); pe,so,fy,fx=assenta(.39,.19,.006,6,12); base=plano(c)/c.mean((0,1)); mas=ruido(60,6); al=baixa(pe,2.2)
    cor=base*(np.array([.36,.35,.32])*(.82+so[...,None]*.36))*pe[...,None]+(1-pe[...,None])*np.array([.46,.44,.40])*(1+mas[...,None]*.07); grava('m_bloco',cor*(.8+.2*al[...,None]),soma(normal(al,1.6)[...,:2],(g[...,:2]-.5)*.7+.5),np.clip(r*.4+.6,0,1),2.4)
    c,g,r=mapa('clay_plaster'); pe,so,fy,fx=assenta(.29,.19,.009,8,12); base=tinta(c,1.6,.3); fr=.5+.5*np.cos(fy*2*np.pi*6); mas=ruido(40,8); falha=np.clip(mas-1.9,0,1)
    cor=base*(np.array([.46,.175,.085])*(.72+so[...,None]*.56))*(.8+.2*fr[...,None])*pe[...,None]+(1-pe[...,None])*np.array([.42,.39,.35])*(1+ruido(70,9)[...,None]*.09); cor=cor*(1-falha[...,None])+falha[...,None]*np.array([.40,.37,.33])
    al=baixa(pe*(.8+.2*fr)+(1-pe)*np.clip(.45+mas*.25,0,1.3),1.6); grava('m_baiano',cor,soma(normal(al,1.5)[...,:2],(g[...,:2]-.5)*.6+.5),np.full((1024,1024),.94),2.28)
    detalhe(); janelas(); vitrines(); predio(); chao()

# ---------- Mosaico de 16 materiais para as pecas pequenas: um desenho so, nenhuma troca de textura a mais ----------
# 1 metal pintado, 2 ferro gasto, 3 plastico, 4 madeira, 5 tecido, 6 parede de dentro, 7 folha, 8 concreto, 9 embalagem, 10 couro, 11 inox, 12 papelao, 13 linho, 14 azulejo, 15 terra, 16 livro
def detalhe():
    C=np.ones((1024,1024,3))*.6; N=np.dstack([np.full((1024,1024),.5)]*2+[np.full((1024,1024),.9)]); pq=lambda a: red(a,256) if a.ndim==3 else red(a,256)[...,0]
    def poe(i,c,g,r): i-=1; y,x=(3-i//4)*256,(i%4)*256; c=pq(c); C[y:y+256,x:x+256]=np.clip(c/c.mean((0,1))*.62,0,1); N[y:y+256,x:x+256]=np.dstack([pq(g)[...,:2],np.clip(pq(r)/pq(r).mean()*.94,0,1)])   # a aspereza da peca vem do vertice; aqui so a variacao
    um=np.full((1024,1024),1.)
    for i,f,forca,cr,rr in ((1,'blue_metal_plate',.28,.1,None),(2,'green_metal_rust',.8,.6,None),(3,'painted_plaster_wall',.5,.2,None),(4,'wood_shutter',.9,.5,None),(5,'cotton_jersey',2.2,.3,None),(6,'painted_plaster_wall',.35,.1,None),(8,'brushed_concrete',1.1,.3,None),(13,'rough_linen',2.2,.3,None),(14,'long_white_tiles',1.,.4,None),(15,'clay_plaster',1.6,.4,None)):
        c,g,r=mapa(f); poe(i,tinta(c,forca,cr),g,r)
    y,x=np.mgrid[0:1024,0:1024]/1024.; gr=lambda a: np.dstack([a]*3)
    im=Image.new('L',(1024,1024),70); d=ImageDraw.Draw(im); rs=np.random.RandomState(2)       # folhas amontoadas
    for k in range(5200):
        a,b=rs.rand(2)*1024; t=rs.rand()*6.28; s=22+rs.rand()*22; v=int(60+190*(k/5200)**1.2*rs.uniform(.65,1)); p=[(np.cos(t)*u*s-np.sin(t)*w*s*.42,np.sin(t)*u*s+np.cos(t)*w*s*.42) for u,w in ((-1,0),(-.4,1),(.4,.8),(1,0),(.4,-.8),(-.4,-1))]
        for ox in (-1024,0,1024):
            for oy in (-1024,0,1024):
                if -60<a+ox<1084 and -60<b+oy<1084: d.polygon([(a+ox+q,b+oy+z) for q,z in p],fill=v)
    f=np.asarray(im,float)/255; poe(7,gr(f**1.3)*np.array([1.0,1.02,.9]),normal(baixa(f,2),5),um*.85)
    e=np.ones((1024,1024,3))*.9; e[(y>.24)&(y<.62)]=[1.25,1.2,1.1]; e[(y>.30)&(y<.40)&(x>.14)&(x<.86)]=[.42,.4,.42]; e[(y>.45)&(y<.48)&(x>.2)&(x<.8)]=[.6,.58,.58]; e[(y>.52)&(y<.55)&(x>.28)&(x<.72)]=[.6,.58,.58]; e[(y>.8)&(y<.9)&(x>.62)&(x<.88)&((x*60).astype(int)%2==0)]=[.3]*3; e[(y>.78)&(y<.92)&(x<.4)&(x>.1)]=[1.1,.75,.5]; bd=np.minimum(np.minimum(x,1-x),np.minimum(y,1-y)); e*=(.75+.25*np.clip(bd/.03,0,1))[...,None]; poe(9,e,normal(np.clip(bd/.02,0,1),2),um*.45)
    n=ruido(60,11); q=ruido(200,12); poe(10,gr(1+.10*n+.07*q),normal(baixa(q,1),1.2),um*.55)
    ri=baixa(np.random.RandomState(4).rand(1024,1024),1.2); ri=np.real(np.fft.ifft2(np.fft.fft2(ri)*np.exp(-2*(np.pi*90)**2*np.fft.fftfreq(1024)[None]**2))); ri=(ri-ri.mean())/ri.std(); poe(11,gr(1+.05*ri+.04*ruido(8,13)),normal(ri,.12),um*.32+.05*ri)
    on=.5+.5*np.cos(x*2*np.pi*36); poe(12,gr(1+.05*on+.05*ruido(120,14)+.05*ruido(10,15)),normal(baixa(on,2),2.),um*.95)
    lo=np.zeros((1024,1024,3)); X=0; rs=np.random.RandomState(7)
    while X<1024:
        w=int(rs.uniform(34,74)); h=rs.uniform(.72,.98); cc=np.clip(np.array([1.]*3)*rs.uniform(.45,1.35)+rs.uniform(-.25,.25,3),.1,1.6); lo[:,X:X+w]=.12; lo[int((1-h)*1024):,X+2:X+w-2]=cc; lo[int((1-h*.75)*1024):int((1-h*.68)*1024),X+4:X+w-4]=cc*1.5+.2; X+=w
    poe(16,lo,normal(baixa(lum(lo),2),2.),um*.7)
    etc('detalhe',np.sqrt(C)); etc('detalhe_n',N); info['detalhe']=dict(media=[.62]*3,tam=1.2)

# ---------- O que se ve atras do vidro: 16 comodos e 4 vitrines ----------
def janelas():
    A=np.zeros((1024,1024,3))
    for i in range(16):
        rs=np.random.RandomState(40+i); im=Image.new('RGB',(256,256)); d=ImageDraw.Draw(im); par=[(74,66,54),(58,66,70),(78,70,50),(62,58,62),(70,76,66)][rs.randint(5)]
        for y in range(256): f=.45+.55*(1-abs(y-60)/200); d.line([(0,y),(255,y)],fill=tuple(int(c*f) for c in par))
        d.rectangle([0,208,255,255],fill=(34,28,22)); x=int(rs.randint(20,150))
        if i%4!=1: d.rectangle([x,140,x+80,214],fill=(46,34,24)); d.rectangle([x+4,122,x+76,146],fill=tuple(rs.randint(40,90,3)))
        x=int(rs.randint(20,190)); d.rectangle([x,60,x+42,96],fill=(26,24,22)); d.rectangle([x+3,63,x+39,93],fill=tuple(int(v) for v in rs.randint(60,130,3)))
        if i%5==2: d.rectangle([100,96,190,150],fill=(20,22,26)); d.rectangle([104,100,186,146],fill=(50,74,96))
        d.ellipse([112,8,144,30],fill=(190,170,120)); im=im.filter(ImageFilter.GaussianBlur(2.2)); d=ImageDraw.Draw(im); t=i%8; cor=np.array([(176,166,146),(150,158,162),(170,142,110),(140,150,132),(184,176,164),(160,128,120)][rs.randint(6)])
        def pano(a,b,y1=256):
            for q in range(a,b): f=.62+.3*np.sin(q*.42+i)+.08*np.sin(q*1.3); d.line([(q,0),(q,y1)],fill=tuple(int(v*max(f,.3)) for v in cor))
        if t in(0,5): pano(0,70); pano(186,256)
        elif t==1: pano(0,256)
        elif t==2: pano(0,110)
        elif t==3:
            for y in range(0,256,9): d.rectangle([0,y,255,y+6],fill=tuple(int(v*(.55+.25*(y%27==0))) for v in cor)); 
        elif t==4: pano(0,256,118)
        elif t==6: pano(150,256)
        A[(3-i//4)*256:(4-i//4)*256,(i%4)*256:(i%4+1)*256]=np.asarray(im.filter(ImageFilter.GaussianBlur(.8)),float)/255
    A=lin(A); info['m_janela']=dict(media=[round(float(v),4) for v in A.mean((0,1))],tam=1); etc('m_janela',np.sqrt(A)); etc('m_janela_n',np.dstack([np.full((1024,1024),.5)]*2+[np.full((1024,1024),1.)])[::4,::4],False); Image.new('RGB',(8,8),(128,128,255)).save(SAI+'m_janela_n.jpg')
def vitrines():
    A=np.zeros((1024,1024,3))
    for i in range(4):
        rs=np.random.RandomState(90+i); im=Image.new('RGB',(1024,256)); d=ImageDraw.Draw(im); par=[(92,86,74),(84,80,78),(96,84,62),(74,84,88)][i]
        for y in range(256): f=.5+.5*(1-y/256); d.line([(0,y),(1023,y)],fill=tuple(int(c*f) for c in par))
        d.rectangle([0,214,1023,255],fill=(52,46,40))
        for x in range(40,1024,170): d.rectangle([x,6,x+90,13],fill=(236,230,208))
        tom=lambda s=1.: tuple(int(np.clip(v,20,215)) for v in (rs.randint(40,190,3)*.55+rs.randint(60,150)*.45)*s)
        if i==0: # mercadinho e farmacia
            for x in range(0,1024,204):
                d.rectangle([x+6,40,x+194,222],fill=(58,52,46))
                for k,y in enumerate((78,120,162,206)):
                    d.rectangle([x+8,y,x+192,y+4],fill=(150,146,136)); q=x+12
                    while q<x+184: w=int(rs.randint(7,17)); h=int(rs.randint(16,32)); n=int(rs.randint(1,4)); c=tom(); [d.rectangle([q+w*j,y-h,q+w*j+w-2,y-1],fill=c) for j in range(n) if q+w*j<x+186]; [d.rectangle([q+w*j+1,y-h//2-3,q+w*j+w-3,y-h//2+2],fill=(200,196,184)) for j in range(n) if q+w*j<x+186]; q+=w*n+2
        elif i==1: # roupa
            for x in range(30,1024,250):
                d.line([(x,86),(x+170,86)],fill=(180,180,180),width=3); q=x+6
                while q<x+160: w=int(rs.randint(11,18)); d.polygon([(q+w//2,88),(q,98),(q+1,int(rs.randint(150,176))),(q+w,int(rs.randint(150,176))),(q+w,98)],fill=tom(.9)); q+=w+1
                m=x+205; c=tom(); d.ellipse([m-8,58,m+8,78],fill=(188,176,160)); d.polygon([(m-20,86),(m+20,86),(m+14,142),(m-14,142)],fill=c); d.rectangle([m-13,142,m-2,216],fill=(48,52,70)); d.rectangle([m+2,142,m+13,216],fill=(48,52,70))
        elif i==2: # balcao de comida, mesas
            d.rectangle([60,146,560,222],fill=(96,66,42)); d.rectangle([60,120,560,146],fill=(150,164,166)); 
            for q in range(70,548,17): d.ellipse([q,128,q+14,142],fill=(int(rs.randint(150,205)),int(rs.randint(96,140)),60))
            d.rectangle([90,40,330,88],fill=(34,44,38)); [d.line([(104,52+k*9),(int(rs.randint(190,316)),52+k*9)],fill=(190,190,176),width=2) for k in range(4)]
            for x in (640,780,920): d.rectangle([x,168,x+80,174],fill=(140,104,70)); d.rectangle([x+36,174,x+44,220],fill=(60,56,52)); d.rectangle([x-16,150,x-10,218],fill=(110,60,40)); d.rectangle([x+90,150,x+96,218],fill=(110,60,40))
        else: # sala com persiana
            for y in range(0,150,7): d.rectangle([0,y,1023,y+4],fill=(150,150,142))
            for x in (90,420,760): d.rectangle([x,170,x+150,178],fill=(130,108,82)); d.rectangle([x+8,178,x+16,222],fill=(80,70,60)); d.rectangle([x+134,178,x+142,222],fill=(80,70,60)); d.rectangle([x+50,146,x+90,170],fill=(30,32,36))
        A[(3-i)*256:(4-i)*256]=np.asarray(im.filter(ImageFilter.GaussianBlur(1.3)),float)/255
    A=lin(A); info['m_vitrine']=dict(media=[round(float(v),4) for v in A.mean((0,1))],tam=1); etc('m_vitrine',np.sqrt(A)); etc('m_vitrine_n',np.dstack([np.full((256,256),.5)]*2+[np.full((256,256),1.)]),False); Image.new('RGB',(8,8),(128,128,255)).save(SAI+'m_vitrine_n.jpg')
def predio(): # predios ao longe: quatro por quatro janelas de 2,7 x 3 m, com vidro, cortina, sacada e ar. Aspereza 0,1 = janela que acende a noite
    c,g,r=mapa('white_plaster_02'); C=tinta(c,.7,.3)[::1]*np.ones(3)*.8; B=np.full((1024,1024),.9); rs=np.random.RandomState(31); px=1024/10.8; pz=1024/12.
    def q(x0,z0,x1,z1,cor,rug=None):
        a,b,e,f=int(x0*px),int(x1*px),int(1024-z1*pz),int(1024-z0*pz); C[max(e,0):f,max(a,0):b]=C[max(e,0):f,max(a,0):b]*0+np.array(cor); 
        if rug is not None: B[max(e,0):f,max(a,0):b]=rug
    for z in range(4):
        C[int(1024-(z*3+.12)*pz):int(1024-(z*3)*pz)]*=.72
        for x in range(4):
            X,Z=x*2.7,z*3.; ac=rs.rand()<.33; ru=.1 if ac else .5; v=rs.uniform(.03,.075); q(X+.52,Z+.84,X+2.18,Z+2.26,[.62]*3); q(X+.6,Z+.92,X+2.1,Z+2.18,[v*.8,v,v*1.15],ru)
            if rs.rand()<.55: k=rs.uniform(.2,1.1); t=rs.uniform(.16,.34); q(X+.6 if rs.rand()<.5 else X+2.1-k,Z+.92,X+.6+k if False else X+2.1,Z+2.18,[t,t*.95,t*.85],ru) if k>.9 else q(X+.6,Z+.92,X+.6+k,Z+2.18,[t,t*.95,t*.85],ru)
            q(X+.6,Z+2.02,X+2.1,Z+2.18,[v*.4]*3,ru); q(X+1.33,Z+.92,X+1.38,Z+2.18,[.55]*3); q(X+.46,Z+.76,X+2.24,Z+.84,[.7]*3)
            if rs.rand()<.22: q(X+2.24,Z+.5,X+2.62,Z+.9,[.5]*3); q(X+2.28,Z+.54,X+2.58,Z+.8,[.3]*3)
    grava('m_predio',C,g*.4+.3,B,10.8)
def chao(): # R: sombra de contato (igual a antiga); G: manchas largas que emendam; B: escorrido fino de chuva
    v=np.asarray(Image.open(CID+'chao.png').convert('RGB')).copy(); g=ruido(9,21)*.5+ruido(24,22)*.35+ruido(70,23)*.25; e=ruido(90,24)*.6+ruido(30,25)*.5; f=lambda a: np.clip(red((a/a.std()*.17+.5)[...,None],512)[...,0]*255,0,255).astype('u1'); v[...,1]=f(g); v[...,2]=f(e); Image.fromarray(v).save(SAI+'chao.png')

if __name__=='__main__':
    tudo()
    for f in sorted(glob.glob(CID+'[sn][0-9]*.jpg')+glob.glob(CID+'g_*_[01].jpg')+[CID+'salas.jpg']): # o que ja existia tambem ganha a versao comprimida
        n=os.path.basename(f)[:-4]
        if n[:4]=='g_eu' or n in('s24','n24'): continue  # piso claro e quase liso: a compressao aparecia como mancha; segue o JPG
        a=np.asarray(Image.open(f).convert('RGB'),float)[::-1]/255
        etc(n,a,False)
    json.dump(info,open(os.path.dirname(os.path.abspath(__file__))+'/materiais.json','w'),indent=0,sort_keys=True); os.system(f'du -sh {SAI}; ls {SAI} | wc -l')
