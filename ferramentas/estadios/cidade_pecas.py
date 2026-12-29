# Le o pacote da cidade para aproveitar casas, arvores e predios ao longe nos cenarios de futebol
import numpy as np, struct
A='platform/android/app/src/main/assets/media/'
def le():
    d=open(A+'cidade/cidade.bin','rb').read(); nm=struct.unpack_from('<i',d,4)[0]; nomes=[d[8+16*i:24+16*i].split(b'\0')[0].decode() for i in range(nm)]; p=8+16*nm; ns=struct.unpack_from('<i',d,p)[0]; p+=4; S=np.frombuffer(d,'<f4',ns*5,p).reshape(-1,5); p+=20*ns; n=struct.unpack_from('<i',d,p)[0]; p+=4; R=[]
    for k in range(n):
        nv,ni,nf,tipo=struct.unpack_from('<4i',d,p); p+=16; fx=np.frombuffer(d,'<i4',nf*3,p).reshape(-1,3); p+=12*nf; v=np.frombuffer(d,'u1',nv*32,p).reshape(-1,32); p+=32*nv; id_=np.frombuffer(d,'<u4',ni,p); p+=4*ni
        for m,i,q in fx: R.append((tipo,nomes[m],v,id_[i:i+q].reshape(-1,3).astype(int)))
    return nomes,S,R
def xyz(v): return v[:,:12].copy().view('<f4').reshape(-1,3)
