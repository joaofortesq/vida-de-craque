import numpy as np, json, struct, os, sys
from PIL import Image
S='/home/claude/conv4/saida/'; T='/home/claude/conv4/tex/'; D='/home/claude/vida-de-craque-repo/platform/android/app/src/main/assets/media/cidade/'
os.makedirs(D,exist_ok=True)
def le(k):
    f=lambda e,t,n: np.fromfile(S+k+'.'+e,t).reshape(-1,n) if n>1 else np.fromfile(S+k+'.'+e,t)
    return dict(P=f('P','f4',3),N=f('N','f4',3),C=f('C','f4',3),S=np.rint(f('S','f4',1)).astype(int),U=f('U','f4',2),I=f('I','u4',3))
lin=lambda c: np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4)
PAP=json.load(open(S+'papeis.json')); ruaK=[k for k in PAP if k.startswith('st')][0]; folK=[k for k in PAP if k.startswith('xt')]; plaK,lojK=(lambda l:(l[-1],l[0]))(sorted([k for k in PAP if k.startswith('pt')],key=lambda k:int(k[2:]))); murK=sorted([k[1:] for k in PAP if k.startswith('dq')]); objK=sorted([k for k in PAP if k.startswith('obj')]); print(ruaK,folK,plaK,len(murK),objK)
g=le('cor'); fio=le('fio'); st=le(ruaK)
# ruas e meios-fios vêm de um modelo com paleta: a cor da paleta vira cor do vértice
pal=np.asarray(Image.open(S+ruaK[1:]+'.png').convert('RGB'))/255.; h,w=pal.shape[:2]
st['C']=lin(pal[np.clip((st['U'][:,1]%1*h).astype(int),0,h-1),np.clip((st['U'][:,0]%1*w).astype(int),0,w-1)]).astype('f4')
def junta(l):
    o={k:[] for k in 'PNCSUI'}; b=0
    for x in l:
        for k in 'PNCSU': o[k].append(x[k])
        o['I'].append(x['I']+b); b+=len(x['P'])
    return {k:np.concatenate(v) for k,v in o.items()}
fora_n=len(g['P'])+len(fio['P'])+len(st['P']); dentro=le('dcor'); peq=[le(f'carro{i}') for i in range(11)]+[le('bike')]+[le(k) for k in objK]
partes=[g,fio,st,dentro]+peq; dono=np.concatenate([np.full(len(x['P']),d) for x,d in zip(partes,[0,0,0,1]+[10+i for i in range(11)]+[30]+[40+int(k[3:]) for k in objK])]); g=junta(partes)
print('superficies das ruas',np.unique(st['S'],return_counts=True))
TEX=[1,2,3,4,5,6,7,8,9,10,11,12,14,15,16,17,18,21,22,23,24,27,28,29,34,35,42]; TAM={27:(5.4,6),8:(8,8),28:(40/5.2/2,6/2.6*2)}
# superfícies sem desenho próprio: só rugosidade e brilho
LISO={0:(.9,0),13:(.8,0),19:(.8,0),20:(.92,0),25:(.35,.12),26:(.42,.5),36:(.26,.28),37:(.06,.5),38:(.82,0),39:(.3,.7),40:(.1,.3),41:(.15,0)}
FIXA={1,2,3,21,8,10,18,23,28}
P,N,C,Sf,I=g['P'],g['N'],g['C'],g['S'],g['I']
# descarta o que está longe demais
cen=P[I].mean(1); I=I[(dono[I[:,0]]>0)|((np.abs(cen[:,0])<260)&(np.abs(cen[:,2])<230)&(cen[:,0]<300))]
ar=np.linalg.norm(np.cross(P[I[:,1]]-P[I[:,0]],P[I[:,2]]-P[I[:,0]]),axis=1); I=I[ar>1e-6]
fn=np.cross(P[I[:,1]]-P[I[:,0]],P[I[:,2]]-P[I[:,0]]); vira=(fn*N[I].sum(1)).sum(1)<0; I[vira]=I[vira][:,[0,2,1]]
sup=Sf[I[:,0]]; na=np.abs(N[I].mean(1)); eixo=np.where(na[:,1]>np.maximum(na[:,0],na[:,2])*.9,0,np.where(na[:,0]>na[:,2],1,2))
usa=sorted(set(sup.tolist())); print('usadas',{s:int((sup==s).sum()) for s in usa})
mats=[]; ntex={}; medio={}
for s in TEX:
    if s not in usa: continue
    a=[np.fromfile(f'{T}{s}_{w}.raw',np.uint8).reshape(1024,1024,4)[...,:3]/255. for w in range(3)]
    v=np.unique(I[sup==s]); tt=np.clip(C[v].mean(0),.03,1) if s not in FIXA else np.ones(3); medio[s]=tt
    c=a[0]**2+2*a[1]**2*tt; mt=max(1.,float(np.percentile(c,99.9))); c=np.clip(c/mt,0,1); medio[s]=tt/mt
    if s in FIXA: medio[s]=np.ones(3)/mt
    red=lambda x: x.reshape(512,2,512,2,3).mean((1,3))
    Image.fromarray((np.sqrt(red(c))*255+.5).astype('u1')).save(f'{D}s{s}.jpg',quality=88); Image.fromarray((red(a[2])*255+.5).astype('u1')).save(f'{D}n{s}.jpg',quality=90,subsampling=0)
Image.new('RGB',(8,8),(255,255,255)).save(D+'liso.png'); Image.new('RGB',(8,8),(128,128,255)).save(D+'lison.png')
# sombra de contato do chão + manchas grandes
ao=np.fromfile(S+'ao.r',np.uint8).reshape(552,720); r=np.random.RandomState(5); m=sum(np.asarray(Image.fromarray((r.rand(f,f)*255).astype('u1')).resize((512,512),Image.BICUBIC),float)*k for f,k in ((9,.45),(23,.35),(60,.2)))
A=np.zeros((512,512,3),'u1'); A[...,0]=np.asarray(Image.fromarray(ao).resize((512,512),Image.BOX)); A[...,1]=np.clip(m,0,255); Image.fromarray(A).save(D+'chao.png')
cat=[s if s in TEX else 0 for s in range(64)]
chx=np.clip(((P[I].mean(1)[:,0]+120)//40).astype(int),-1,6); chz=np.clip(((P[I].mean(1)[:,2]+100)//40).astype(int),-1,5); longe=(chx<0)|(chx>5)|(chz<0)|(chz>4); ch=np.where(longe,1000+(chx>2)*1+(chz>2)*2,chz*6+chx); fioT=(sup==38)&(np.linalg.norm(np.ptp(P[I],axis=1)*[1,0,1],axis=1)>0)&np.isclose(np.ptp(P[I],axis=1).min(1),0)&(C[I[:,0]].max(1)<.031)&(C[I[:,0]].min(1)>.029)&(np.abs(N[I[:,0],1]-1)<1e-4); print('fios',fioT.sum()); ch[(sup==27)]=1000+((chx>2)*1+(chz>2)*2)[sup==27]; ch[fioT]=1010; dn=dono[I[:,0]]; ch=np.where(dn==1,2000+np.rint((P[I].mean(1)[:,0]-400)/60).astype(int),np.where(dn>=10,3000+dn,ch))
mid={0:0}; lst=['liso']
for s in TEX:
    if s in usa: mid[s]=len(lst); lst.append(f's{s}')
matt=np.array([mid[cat[s]] for s in sup])
pecas=[]
def empac(V,Nn,UV,Co,Ex,Id,faixas,sombra=1):
    # posição f4x3, normal i1x3+0, uv f4x2, cor u2x3 (x/2), extra u1x2 (rugosidade, metal), 
    cc=np.clip(Co/4*65535,0,65535).astype('<u2'); ee=np.clip(Ex*255,0,255).astype('u1'); e=np.zeros((len(V),20+12),'u1')
    b=np.concatenate([V.astype('<f4').view('u1').reshape(-1,12),UV.astype('<f4').view('u1').reshape(-1,8),cc.view('u1').reshape(-1,6),np.round(Nn*127).astype('i1').view('u1').reshape(-1,3),ee.reshape(-1,3)],1); assert b.shape[1]==32
    return struct.pack('<iiii',len(V),len(Id),len(faixas),sombra)+b''.join(struct.pack('<iii',*f) for f in faixas)+b.tobytes()+Id.astype('<u4').tobytes()
xyz=lambda a: np.stack([a[:,0],-a[:,2],a[:,1]],1)
for c in sorted(set(ch.tolist())):
    k=ch==c; i=I[k]; e=eixo[k]; mm=matt[k]; o=np.argsort(mm,kind='stable'); i,e,mm=i[o],e[o],mm[o]
    chv=i.astype(np.int64)*3+e[:,None]; u,inv=np.unique(chv.reshape(-1),return_inverse=True); vi=(u//3).astype(int); ax=u%3
    p=P[vi]; s=Sf[vi]; uv=np.where((ax==0)[:,None],p[:,[0,2]],np.where((ax==1)[:,None],p[:,[2,1]],p[:,[0,1]]))
    t=np.array([TAM.get(x,(6,6)) for x in s]); uv=uv/t; co=C[vi].copy()
    for q in np.unique(s):
        if q in medio: co[s==q]=np.ones((int((s==q).sum()),3))/medio[q] if q in FIXA else C[vi][s==q]/medio[q]
    ex=np.array([LISO.get(x,(1,0)) for x in s]); ex=np.concatenate([ex,((s==8)*1.+(s==40)*.5)[:,None]],1)
    fx=[]; 
    for q in np.unique(mm): w=np.nonzero(mm==q)[0]; fx.append((int(q),int(w[0]*3),int(len(w)*3)))
    pecas.append(empac(xyz(p),xyz(N[vi]),uv,co,ex,inv.reshape(-1),fx,1 if c<1000 else 0 if c<2000 else 2 if c<3000 else int(c-3000)))
nc=len(pecas); print('blocos',nc,'faixas',sum(struct.unpack_from('<iiii',x)[2] for x in pecas),'vertices',sum(struct.unpack_from('<i',x)[0] for x in pecas))
# recortes: folhas e placas
for k,t in (('xt37',folK[0]),('xt38',folK[1]),('pt40',plaK),('pt36',lojK)):
    q=le(t); im=Image.open(S+t[1:]+'.png').convert('RGBA'); a=np.asarray(im).astype(float)/255; 
    if k[:2]!='pt': # sangra a cor para fora da folha
        from PIL import ImageFilter
        cor=a[...,:3]*a[...,3:]; pe=a[...,3:].copy()
        for _ in range(12): 
            cb=sum(np.roll(cor,s_,(0,1)) for s_ in ((1,0),(-1,0),(0,1),(0,-1))); pb=sum(np.roll(pe,s_,(0,1)) for s_ in ((1,0),(-1,0),(0,1),(0,-1))); f=pe<.5; cor=np.where(f,cor+cb*.25,cor); pe=np.where(f,pe+pb*.25,pe)
        a[...,:3]=cor/np.maximum(pe,1e-3)
    im=Image.fromarray((np.clip(a,0,1)*255).astype('u1')); im=im.resize((1024,1024),Image.LANCZOS) if k[:2]=='pt' else im; im=im.transpose(Image.FLIP_TOP_BOTTOM); im.save(D+k+'.png'); m_=len(lst); lst.append(k)
    p=q['P'];i=q['I']; ct=p[i].mean(1); cx=np.clip((ct[:,0]+120)//40,0,5); cz=np.clip((ct[:,2]+100)//40,0,4); c=cz*6+cx if k=='xt37' else np.zeros(len(i))
    y=p[:,1]; co=q['C'].copy()
    if k[:2]!='pt': s_=np.clip((y-1.4)/2.8,0,1); co*=(s_*s_*(3-2*s_)*.5+.5)[:,None]
    for z in np.unique(c): j=i[c==z]; u,inv=np.unique(j.reshape(-1),return_inverse=True); pecas.append(empac(xyz(p[u]),xyz(q['N'][u]),q['U'][u],co[u],np.tile([.85,0,0.],(len(u),1)),inv.reshape(-1),[(m_,0,len(j)*3)],1))
# quadros, placas e portas das salas: um mural so
its=[(k,Image.open(f'{S}{k}.png').convert('RGB')) for k in murK]; its.sort(key=lambda x:-x[1].height)
ESC=.5; AT=Image.new('RGB',(2048,2048)); x=y=h_=0; onde={}
for k,im in its:
    im=im.resize((max(8,int(im.width*ESC)),max(8,int(im.height*ESC))),Image.LANCZOS)
    if x+im.width+8>2048: x=0; y+=h_; h_=0
    AT.paste(im.resize((im.width+8,im.height+8)),(x,y)); AT.paste(im,(x+4,y+4)); onde[k]=(x+4,y+4,im.width,im.height); x+=im.width+8; h_=max(h_,im.height+8)
print('mural ate',y+h_); assert y+h_<=2048; AT.transpose(Image.FLIP_TOP_BOTTOM).save(D+'salas.jpg',quality=90); m_=len(lst); lst.append('rsalas')
Q=[]
for k in onde:
    q=le(f'd{k}'); a=onde[k]; u=np.stack([(a[0]+np.clip(q['U'][:,0],0,1)*a[2])/2048,1-(a[1]+(1-np.clip(q['U'][:,1],0,1))*a[3])/2048],1); q['U']=u; Q.append(q)
q=junta(Q); r=np.rint((q['P'][q['I']].mean(1)[:,0]-400)/60).astype(int)
for z in np.unique(r): j=q['I'][r==z]; u,inv=np.unique(j.reshape(-1),return_inverse=True); pecas.append(empac(xyz(q['P'][u]),xyz(q['N'][u]),q['U'][u],np.ones((len(u),3)),np.tile([.7,0,0.],(len(u),1)),inv.reshape(-1),[(m_,0,len(j)*3)],2))
sol=np.array([s[:5] if len(s)>4 else s+[0] for s in json.load(open(S+'solidos.json'))],float); sol=np.stack([sol[:,0],-sol[:,3],sol[:,2],-sol[:,1],sol[:,4]],1).astype('<f4')
with open(D+'cidade.bin','wb') as f:
    f.write(b'VDC5'+struct.pack('<i',len(lst))); [f.write(n.encode().ljust(16,b'\0')) for n in lst]
    f.write(struct.pack('<i',len(sol))+sol.tobytes()+struct.pack('<i',len(pecas))); [f.write(x) for x in pecas]
print(len(pecas),lst); os.system('du -sh '+D+'; ls -la '+D+'cidade.bin')

L=json.load(open(S+'lugares.json')); o=[]
for k,a in L['areas'].items():
    l=L['locais'][a['loc']]; o.append('|'.join(['sala',k,a['n']]+[f'{v:.3f}' for v in (a['x'],-a['z'],a['w'],a['d'],a['entra']['x'],-a['entra']['z'],a['saida']['x'],-a['saida']['z'],l['x'],-l['z'],l.get('s',1))]))
for c in L['carros']: o.append('carro|'+'|'.join(f'{v:.3f}' for v in [c['i'],c['t'],c['vm']]+[z for p in c['rota'] for z in (p[0],-p[1])]))
tx=lambda c:(c-8)*14; tz=lambda r:(r-6)*14
for c in [[tx(5)+8.2,tz(4)-8,tx(10)-8.2,tz(4)-8],[tx(1)+8.4,tz(4)-8,tx(5)-8.4,tz(4)-8],[tx(10)+8.3,tz(4)-8,tx(15)-8.3,tz(4)-8],[-88,1.2,-51,1.2],[-69,18,-69,4],[tx(5)+8,tz(8)-7.4,tx(10)-8,tz(8)-7.4],[tx(10)+8,tz(8)+7.8,tx(15)-8,tz(8)+7.8]]: o.append('calcada|'+'|'.join(f'{v:.2f}' for v in (c[0],-c[1],c[2],-c[3])))
PO=open('/home/claude/conv7/postes.txt').read().split('\n'); o+=[p for p in PO if p]
open(D+'lugares.txt','w').write('\n'.join(o)+'\n'); print(len(o),'linhas')
