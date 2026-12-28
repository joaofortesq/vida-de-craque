import numpy as np, json, struct
from PIL import Image
G='/home/claude/conv4/gente/'; D='/home/claude/vida-de-craque-repo/platform/android/app/src/main/assets/media/cidade/'
j=json.load(open(G+'j.json')); f=lambda n,t,k: np.fromfile(G+n,t).reshape(-1,k)
xyz=lambda a: np.stack([a[:,0],-a[:,2],a[:,1]],1).astype('<f4'); R=np.array([[1,0,0,0],[0,0,-1,0],[0,1,0,0],[0,0,0,1]],float)
b=b'VDP4'+struct.pack('<i',2)
for m in range(2):
    P,N,U,J,W=f(f'm{m}.P','f4',3),f(f'm{m}.N','f4',3),f(f'm{m}.U','f4',2),f(f'm{m}.J','f4',3),f(f'm{m}.W','f4',3); I=np.fromfile(G+f'm{m}.I','<u4')
    print(P.min(0),P.max(0)); b+=struct.pack('<ii',len(P),len(I))+np.concatenate([xyz(P),xyz(N),U.astype('<f4'),J.astype('<f4'),W.astype('<f4')],1).astype('<f4').tobytes()+I.tobytes()
nb=len(j['pai']); b+=struct.pack('<i',nb)+np.array(j['pai'],'<i4').tobytes()+xyz(np.array(j['loc'])).tobytes()
for m in j['inv']: M=np.array(m,float).reshape(4,4).T; b+=(R@M@R.T).astype('<f4').tobytes()   # por linhas
b+=np.array([j['esc'][0],j['esc'][2],j['esc'][1]],'<f4').tobytes()
nomes=['parado','anda','trota','corre','dispara']; b+=struct.pack('<i',5)
for n in nomes:
    c=f('c_'+n,'f4',99); q=c[:,:96].reshape(-1,24,4)
    if n=='parado': # emenda o fim no começo
        k=16; w=np.linspace(0,1,k)[:,None,None]; a=q[-k:]; z=q[:k]; s=np.sign((a*z).sum(-1,keepdims=True)); m=a*(1-w)+z*s*w; m/=np.linalg.norm(m,axis=-1,keepdims=True); q=np.concatenate([m,q[k:-k]]); h=np.concatenate([c[-k:,96:]*(1-w[:,0])+c[:k,96:]*w[:,0],c[k:-k,96:]])
    else: h=c[:,96:]
    q=np.stack([q[...,0],-q[...,2],q[...,1],q[...,3]],-1); b+=struct.pack('<i',len(q))+np.concatenate([q.reshape(len(q),96),xyz(h)],1).astype('<f4').tobytes()
open(D+'pessoa.bin','wb').write(b); print(len(b))
for t,n in ((0,'corpo'),(1,'cabeca')):
    a=np.fromfile(G+f't{t}.raw',np.uint8).reshape(1024,1024,4).astype(float)/255; cor=a[...,:3]*(a[...,3:]>.5); pe=(a[...,3:]>.5)*1.
    for _ in range(10):
        V=((1,0),(-1,0),(0,1),(0,-1)); cb=sum(np.roll(cor,v,(0,1)) for v in V); pb=sum(np.roll(pe,v,(0,1)) for v in V); k=(pe<.5)&(pb>0); cor=np.where(k,cb/np.maximum(pb,1),cor); pe=np.where(k,1,pe)
    Image.fromarray((np.clip(cor,0,1)*255+.5).astype('u1')).save(D+n+'.jpg',quality=92)
