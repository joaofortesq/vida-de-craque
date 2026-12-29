# Torcida: a partir dos moradores da cidade (gente.bin, Microsoft Rocketbox, MIT) gera
#   media/estadios/publico.png    folha com 16 pessoas em 8 poses, vistas de frente (torcedor de longe: 2 triangulos)
#   media/estadios/publico_m.png  mascara: R tom da camisa, G pele, B tom da calca (as cores entram por torcedor)
#   media/estadios/publico3d.png  texturas reduzidas de 8 pessoas (torcedor de perto)
#   media/estadios/publico.bin    malhas simples dessas 8 pessoas, sentadas e em pe, com as poses de festa e palmas
# uso, na raiz do repositorio: python3 ferramentas/estadios/publico.py
import numpy as np, struct
from PIL import Image
A='platform/android/app/src/main/assets/media/'; D=A+'estadios/'
f=open(A+'cidade/gente.bin','rb').read(); o=4
def I():
    global o; o+=4; return struct.unpack_from('<i',f,o-4)[0]
def V(n,t='<f4'):
    global o; o+=4*n; return np.frombuffer(f,t,n,o-4*n)
no,nc=I(),I(); pai=V(no,'<i4'); clip=[]
for c in range(nc): n=I(); clip.append(V(n*(no*4+3)).reshape(n,-1))
G={}
for g in range(I()):
    nome=f[o:o+24].split(b'\0')[0].decode(); o+=24; mul=I(); x=V(4+no*3); inv=V(no*16).reshape(no,4,4); ms=[]
    for m in range(I()):
        tex=f[o:o+160].split(b'\0')[0].decode(); o+=160; nv,ni=I(),I(); v=V(nv*14).reshape(nv,14); ms.append((tex,v,V(ni,'<u4').reshape(-1,3).astype(int)))
    G[nome]=dict(mul=mul,quad=x[0],esc=x[1:4],loc=x[4:].reshape(no,3),inv=inv,ms=ms)
f2=open(A+'cidade/gente_longe.bin','rb').read(); o2=4
for nome in G:
    L=[]
    for m in G[nome]['ms']: n=struct.unpack_from('<i',f2,o2)[0]; L.append(np.frombuffer(f2,'<u4',n,o2+4).reshape(-1,3).astype(int)); o2+=4+4*n
    G[nome]['longe']=L
def qm(a,b): x,y,z,w=a; X,Y,Z,W=b; return np.array([w*X+x*W+y*Z-z*Y,w*Y-x*Z+y*W+z*X,w*Z+x*Y-y*X+z*W,w*W-x*X-y*Y-z*Z])
def mat(q): x,y,z,w=q; return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
def entre(a,b): a=a/np.linalg.norm(a); b=b/np.linalg.norm(b); q=np.append(np.cross(a,b),1+a@b); return q/np.linalg.norm(q)
SENT,PAR,FPAR=6,0,8
# braco: direcoes do braco e do antebraco (x para fora, y negativo para a frente, z para cima)
POSES=[('sentado',None),('empe',None),('palmasA',((.35,-.55,-.75),(-.55,-.75,.45))),('palmasB',((.62,-.45,-.62),(.05,-.85,.5))),('bracosA',((.55,-.1,.85),(.12,-.12,1))),('bracosB',((.85,-.15,.45),(-.15,-.2,1))),('cabeca',((.85,-.25,.35),(-.75,-.15,.45))),('cruzados',((.28,-.35,-.9),(-.95,-.45,.12)))]
def poe(g,pose,quadro=0,sentado=False):
    p=g; c=clip[SENT if pose=='sentado' or sentado else FPAR if p['mul'] else PAR]; k=c[quadro%len(c)]; dirs=dict(POSES)[pose]; q=[None]*no; P=[None]*no; M=[]
    for i in range(no):
        l=k[i*4:i*4+4]/np.linalg.norm(k[i*4:i*4+4]); d=k[no*4:]*p['quad'] if i==1 else p['loc'][i]; a=pai[i]; q[i]=l if a<0 else qm(q[a],l)
        P[i]=d if a<0 else P[a]+mat(q[a])@d
        if dirs and i in (9,10,13,14):   # osso aponta para o filho
            s=1 if p['loc'][9][0]>0 or P[i][0]>0 else -1; s=1 if P[9 if i<12 else 13][0]>0 else -1; w=np.array(dirs[0 if i in (9,13) else 1])*[s,1,1]; q[i]=qm(entre(mat(q[i])@p['loc'][i+1],w),q[i])
        T=np.eye(4); T[:3,:3]=mat(q[i]); T[:3,3]=P[i]; M.append(T@p['inv'][i])
    M=np.array(M); M[:,:3,:]*=p['esc'][None,:,None]; return M,k[no*4+2]*p['quad']*p['esc'][2]
def altura(g,n):   # escala para a altura de verdade
    M,_=poe(g,'empe'); z=np.concatenate([pele(v,M)[0][:,2] for _,v,_ in g['ms']]); return (1.40 if 'Child' in n else 1.66 if g['mul'] else 1.76)/(z.max()-z.min())
def pele(v,M):
    J=np.rint(v[:,8:11]).astype(int); W=v[:,11:14]/np.maximum(v[:,11:14].sum(1,keepdims=True),1e-6); S=(M[J]*W[...,None,None]).sum(1)
    return np.einsum('nij,nj->ni',S[:,:3,:3],v[:,:3])+S[:,:3,3], np.einsum('nij,nj->ni',S[:,:3,:3],v[:,3:6])
img={}
def tex(n):
    if n not in img: img[n]=np.asarray(Image.open(A+'cidade/'+n).convert('RGBA')).astype(np.float32)/255
    return img[n]
def cor(n,uv): t=tex(n); h,w=t.shape[:2]; return t[np.clip((uv[:,1]*h).astype(int),0,h-1),np.clip((uv[:,0]*w).astype(int),0,w-1)]
def tompele(g):   # cor da mao
    t,v,_=g['ms'][0]; k=np.isin(np.rint(v[:,8]),(11,15)); return np.median(cor(t,v[k,6:8])[:,:3],0)
def ehpele(c,ref): a=c/np.maximum(c.sum(-1,keepdims=True),.05); b=ref/ref.sum(); return (np.abs(a-b).sum(-1)<.075)&(np.abs(c.mean(-1)-ref.mean())<.27)
def grupo(v): b=np.rint(v[:,8]).astype(int); return np.where(np.isin(b,(2,3,4,8,9,10,12,13,14)),1,np.where(np.isin(b,(1,16,17,20,21)),2,0))  # 1 camisa, 2 calca
LW,LH,SS=64,128,4; MW,MH=1.24,2.48   # celula em metros
def desenha(g,pose,quadro,giro,esc):
    W,H=LW*SS,LH*SS; Z=np.full((H,W),1e9,np.float32); C=np.zeros((H,W,3),np.float32); K=np.zeros((H,W,3),np.float32); M,hq=poe(g,pose,quadro); ref=tompele(g); r=np.radians(giro); R=np.array([[np.cos(r),-np.sin(r),0],[np.sin(r),np.cos(r),0],[0,0,1]]); chao=None
    for m,(t,v,ids) in enumerate(g['ms']):
        fio='_fio' in t; X,N=pele(v,M); X=X@R.T*esc; N=N@R.T; chao=X[:,2].min() if chao is None else chao; x=(X[:,0]/MW+.5)*W; y=(1-(X[:,2]-chao)/MH)*H-SS; z=X[:,1]; uv=v[:,6:8]; gr=grupo(v) if m==0 else np.zeros(len(v),int); T=tex(t); th,tw=T.shape[:2]
        for a,b,c in ids:
            d=(x[b]-x[a])*(y[c]-y[a])-(x[c]-x[a])*(y[b]-y[a])
            if abs(d)<1e-6: continue
            x0,x1=max(0,int(min(x[a],x[b],x[c]))),min(W-1,int(max(x[a],x[b],x[c]))+1); y0,y1=max(0,int(min(y[a],y[b],y[c]))),min(H-1,int(max(y[a],y[b],y[c]))+1)
            if x1<x0 or y1<y0: continue
            gx,gy=np.meshgrid(np.arange(x0,x1+1)+.5,np.arange(y0,y1+1)+.5); w1=((gx-x[a])*(y[c]-y[a])-(x[c]-x[a])*(gy-y[a]))/d; w2=((x[b]-x[a])*(gy-y[a])-(gx-x[a])*(y[b]-y[a]))/d; w0=1-w1-w2; ok=(w0>=-1e-4)&(w1>=-1e-4)&(w2>=-1e-4)
            if not ok.any(): continue
            zz=w0*z[a]+w1*z[b]+w2*z[c]; Zs=Z[y0:y1+1,x0:x1+1]; ok&=zz<Zs
            if not ok.any(): continue
            U=w0*uv[a,0]+w1*uv[b,0]+w2*uv[c,0]; Vv=w0*uv[a,1]+w1*uv[b,1]+w2*uv[c,1]; s=T[np.clip((Vv*th).astype(int),0,th-1),np.clip((U*tw).astype(int),0,tw-1)]
            if fio: ok&=s[...,3]>.4
            n=w0[...,None]*N[a]+w1[...,None]*N[b]+w2[...,None]*N[c]; n/=np.maximum(np.linalg.norm(n,axis=-1,keepdims=True),1e-6); luz=.70+.34*np.clip(n@np.array([.15,-.45,.88]),-.3,1); q=s[...,:3]; sk=ehpele(q,ref); L=q.mean(-1); gg=gr[a]; k=np.zeros(q.shape,np.float32)
            k[...,1]=sk; k[...,0]=np.where((gg==1)&~sk,.02+L,0); k[...,2]=np.where((gg==2)&~sk,.02+L,0); k[...,0]*=luz; k[...,2]*=luz
            Zs[ok]=zz[ok]; C[y0:y1+1,x0:x1+1][ok]=(q*luz[...,None])[ok]; K[y0:y1+1,x0:x1+1][ok]=k[ok]
    a=(Z<1e8).astype(np.float32); red=lambda q: q.reshape(LH,SS,LW,SS,-1).mean((1,3)); al=red(a[...,None]); return red(C)/np.maximum(al,1e-3),red(K)/np.maximum(al,1e-3),al
def sangra(c,al,n=6):
    p=(al>.05).astype(np.float32); c=c*p
    for _ in range(n):
        S=((1,0),(-1,0),(0,1),(0,-1)); cb=sum(np.roll(c,s,(0,1)) for s in S); pb=sum(np.roll(p,s,(0,1)) for s in S); k=(p<.5)&(pb>0); c=np.where(k,cb/np.maximum(pb,1),c); p=np.where(k,1,p)
    return c
if __name__=='__main__':
    lista=['Male_Adult_05','Female_Adult_09','Male_Adult_13','Business_Male_05','Male_Adult_01','Female_Adult_12','Male_Adult_17','Sports_Female_02','Male_Adult_12','Female_Adult_03','Male_Child_02','Male_Adult_20','Female_Adult_17','Male_Adult_04','Male_Adult_16','Female_Adult_08']
    F=np.zeros((LH*8,LW*16,4),np.float32); K=np.zeros((LH*8,LW*16,3),np.float32)
    for i,n in enumerate(lista):
        res=[desenha(G[n],p,17*i+j*5,(-14,10,-6,18,0,-20,8,14)[(i*3)%8],altura(G[n],n)) for j,(p,_) in enumerate(POSES)]
        # tom medio da roupa em 0,5: a cor do torcedor multiplica
        for ch in (0,2):
            z=np.concatenate([k[...,ch][(k[...,ch]>.02)&(a[...,0]>.9)] for _,k,a in res]); mt=np.median(z) if len(z) else 1
            for _,k,_ in res: k[...,ch]=np.where(k[...,ch]>.01,np.clip(k[...,ch]/mt*.5,.09,1),0)
        for j,(c,k,a) in enumerate(res):
            s=(slice(j*LH,(j+1)*LH),slice(i*LW,(i+1)*LW)); F[s]=np.concatenate([sangra(c,a),a],2); K[s]=sangra(k,a)
        print(n,flush=True)
    Image.fromarray((np.clip(F,0,1)*255+.5).astype('u1'),'RGBA').save(D+'publico.png',optimize=True); Image.fromarray((np.clip(K,0,1)*255+.5).astype('u1')).save(D+'publico_m.png',optimize=True)
    # ---- torcedor de perto ----
    import subprocess, sys, os, tempfile
    perto=['Male_Adult_05','Female_Adult_09','Male_Adult_13','Male_Adult_01','Male_Adult_17','Female_Adult_12','Male_Child_02','Male_Adult_16','Female_Adult_17','Male_Adult_12']
    AT=np.zeros((1024,1024,4),np.float32); AT[...,3]=1; nb=nh=0; tmp=tempfile.mkdtemp(); q=[]
    for i,n in enumerate(perto):
        g=G[n]; esc=altura(g,n); par=[]
        for m,(t,v,_) in enumerate(g['ms']):
            if m==0: cx,cy,l=nb%4*256,nb//4*256,256; nb+=1
            else: cx,cy,l=nh%8*128,768+nh//8*128,128; nh+=1; assert nh<=16
            T=np.asarray(Image.fromarray((tex(t)*255).astype('u1'),'RGBA').resize((l,l),Image.LANCZOS)).astype(np.float32)/255; AT[cy:cy+l,cx:cx+l]=T
            uv=(np.clip(v[:,6:8],.004,.996)*l+[cx,cy])/1024; ids=g['ms'][m][2]
            if '_fio' in t: ids=ids[:len(ids)//2]
            ref=tompele(g); fl=((grupo(v)==1)&~ehpele(cor(t,v[:,6:8])[:,:3],ref)).astype(np.float32) if m==0 else np.zeros(len(v),np.float32); par.append((v,uv,fl,ids))
        base=0; I3=[]; 
        for v,uv,fl,ids in par: I3.append(ids+base); base+=len(v)
        I3=np.concatenate(I3); U3=np.concatenate([p[1] for p in par]); F3=np.concatenate([p[2] for p in par]); pos={}
        for nome_,pose,sent in (('S','sentado',False),('E','empe',False),('F','bracosA',False),('P','palmasA',False),('Q','palmasA',True)):
            M,_q=poe(g,pose,17*i,sent); X=[pele(p[0],M) for p in par]; P_=np.concatenate([x[0] for x in X])*esc; N_=np.concatenate([x[1] for x in X]); P_[:,2]-=P_[:,2].min(); pos[nome_]=(P_,N_/np.maximum(np.linalg.norm(N_,axis=1,keepdims=True),1e-6))
        pos['E'][0].astype('<f4').tofile(f'{tmp}/{i}.p'); U3.astype('<f4').tofile(f'{tmp}/{i}.u'); I3.astype('<u4').tofile(f'{tmp}/{i}.i'); q.append((n,pos,U3,F3))
    open(tmp+'/s.mjs','w').write('''import fs from 'fs'; import {createRequire} from 'module'; const req=createRequire(process.argv[2]),{MeshoptSimplifier:M}=await import(req.resolve('meshoptimizer')); await M.ready; const f=(a,T)=>{const b=fs.readFileSync(a);return new T(b.buffer.slice(b.byteOffset,b.byteOffset+b.length));};
for(let i=0;i<%d;i++){const p=f(process.argv[3]+'/'+i+'.p',Float32Array),u=f(process.argv[3]+'/'+i+'.u',Float32Array),id=f(process.argv[3]+'/'+i+'.i',Uint32Array);const r=M.simplifySloppy?0:0;let o=M.simplifyWithAttributes(id,p,3,u,2,[.25,.25],null,330*3,.6,['Permissive'].filter(()=>false))[0];console.log(i,id.length/3,'->',o.length/3);fs.writeFileSync(process.argv[3]+'/'+i+'.o',Buffer.from(Uint32Array.from(o).buffer));}'''%len(perto))
    print(subprocess.run(['node',tmp+'/s.mjs',sys.argv[1] if len(sys.argv)>1 else '/home/claude/npm/x.js',tmp],capture_output=True,text=True))
    b=b'VDT1'+struct.pack('<i',len(q))
    for i,(n,pos,U3,F3) in enumerate(q):
        id_=np.fromfile(f'{tmp}/{i}.o','<u4'); u,id2=np.unique(id_,return_inverse=True); b+=struct.pack('<ii',len(u),len(id2))+id2.astype('<u4').tobytes()+U3[u].astype('<f4').tobytes()+F3[u].astype('<f4').tobytes()
        for a,fe,pa in (('S','F','Q'),('E','F','P')): b+=b''.join(x[u].astype('<f4').tobytes() for x in (pos[a][0],pos[a][1],pos[fe][0]-pos[a][0],pos[pa][0]-pos[a][0]))
    open(D+'publico.bin','wb').write(b); Image.fromarray((np.clip(AT,0,1)*255+.5).astype('u1'),'RGBA').save(D+'publico3d.png',optimize=True); print('publico.bin',len(b))
