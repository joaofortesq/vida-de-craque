import numpy as np, json, struct
from PIL import Image
G='/home/claude/conv4/gente/'; D='/home/claude/vida-de-craque-repo/platform/android/app/src/main/assets/media/cidade/'
j=json.load(open(G+'j.json')); f=lambda n,t,k: np.fromfile(G+n,t).reshape(-1,k)
xyz=lambda a: np.stack([a[:,0],-a[:,2],a[:,1]],1).astype('<f4'); R=np.array([[1,0,0,0],[0,0,-1,0],[0,1,0,0],[0,0,0,1]],float); nome16=lambda s: s.encode().ljust(24,b'\0')
b=b'VDP6'; nomes=['parado','anda','trota','corre','dispara','bike','sentado','fala','f_parado','f_anda','f_fala','supino']; b+=struct.pack('<ii',24,len(nomes))+np.array(j['pai'],'<i4').tobytes()
for n in nomes:
    c=f('c_'+n,'f4',99); q=c[:,:96].reshape(-1,24,4); h=c[:,96:]
    if len(q)>32: # emenda o fim no começo
        k=16; w=np.linspace(0,1,k)[:,None,None]; a=q[-k:]; z=q[:k]; s=np.sign((a*z).sum(-1,keepdims=True)); m=a*(1-w)+z*s*w; m/=np.linalg.norm(m,axis=-1,keepdims=True); q=np.concatenate([m,q[k:-k]]); h=np.concatenate([h[-k:]*(1-w[:,0])+h[:k]*w[:,0],h[k:-k]])
    q=np.stack([q[...,0],-q[...,2],q[...,1],q[...,3]],-1); b+=struct.pack('<i',len(q))+np.concatenate([q.reshape(len(q),96),xyz(h)],1).astype('<f4').tobytes()
b+=struct.pack('<i',len(j['gente']))
for g in j['gente']:
    loc=np.array(g['loc']); b+=nome16(g['nome'])+struct.pack('<if',int('Female' in g['nome']),loc[1,1])+np.array([g['esc'][0],g['esc'][2],g['esc'][1]],'<f4').tobytes()+xyz(loc).tobytes()
    for m in g['inv']: b+=(R@np.array(m,float).reshape(4,4).T@R.T).astype('<f4').tobytes()
    b+=struct.pack('<i',len(g['malhas']))
    for m in g['malhas']:
        i=m['id']; P,N,U,J,W=f(i+'.P','f4',3),f(i+'.N','f4',3),f(i+'.U','f4',2),f(i+'.J','f4',3),f(i+'.W','f4',3); I=np.fromfile(G+i+'.I','<u4')[m['ini']:m['ini']+m['n']]; u,I=np.unique(I,return_inverse=True)
        a=np.fromfile(G+m['tex']+'.raw',np.uint8).reshape(1024,1024,4).astype(float)/255; eu=g['nome']=='eu'; al=m['alfa']; lim=.4 if al else .5; cor=a[...,:3]*(a[...,3:]>lim); pe=(a[...,3:]>lim)*1.
        for _ in range(10):
            V=((1,0),(-1,0),(0,1),(0,-1)); cb=sum(np.roll(cor,v,(0,1)) for v in V); pb=sum(np.roll(pe,v,(0,1)) for v in V); k=(pe<.5)&(pb>0); cor=np.where(k,cb/np.maximum(pb,1),cor); pe=np.where(k,1,pe)
        q=(np.clip(cor,0,1)*255+.5).astype('u1'); arq='g_'+i+('_fio.png' if al else '.jpg')
        if al: im=Image.fromarray(np.concatenate([q,(np.clip(a[...,3:],0,1)*255).astype('u1')],2),'RGBA').resize((512,512),Image.BOX)
        else: im=Image.fromarray(q); im=im if eu else im.resize((512,512),Image.LANCZOS)
        im.save(D+arq,**({} if al else dict(quality=90)))
        I=I.reshape(-1,3); I2=np.concatenate([I,I[:,[0,2,1]]]) if al else I
        b+=arq.encode().ljust(160,b'\0')+struct.pack('<ii',len(u),I2.size)+np.concatenate([xyz(P[u]),xyz(N[u]),U[u].astype('<f4'),J[u].astype('<f4'),W[u].astype('<f4')],1).astype('<f4').tobytes()+I2.reshape(-1).astype('<u4').tobytes()
open(D+'gente.bin','wb').write(b); print(len(b))
