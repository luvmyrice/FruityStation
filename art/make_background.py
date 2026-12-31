from PIL import Image, ImageFilter, ImageChops
src=Image.open('art/mascot.png').convert('RGB'); print(src.size)
W,H=3840,2160; k=W/src.size[0]; sc=.82; big=src.resize((int(src.size[0]*k*sc),int(src.size[1]*k*sc)),Image.LANCZOS); w,h=big.size; x0=190
im=Image.new('RGB',(W,H)); L=big.crop((0,0,6,h)).resize((x0+4,h)); im.paste(L.filter(ImageFilter.GaussianBlur(20)),(0,0))
R=big.crop((w-6,0,w,h)).resize((1,h)).resize((W-x0-w+8,h)).filter(ImageFilter.GaussianBlur(24)); im.paste(R,(x0+w-8,0))
m=Image.new('L',(w,1),255)
for i in range(160): m.putpixel((i,0),int(255*i/160)); m.putpixel((w-1-i,0),int(255*i/160))
base=im.copy(); base.paste(big.crop((0,0,w,h)),(x0,0)); 
bg=im.copy(); bg.paste(L.resize((w//2,h)),(x0,0)); bg.paste(R.resize((w-w//2,h)),(x0+w//2,0)); im=bg; im.paste(big,(x0,0),m.resize((w,h)))
f=Image.new('L',(1,H))
for y in range(H): t=min(1,max(0,(y/H-.5)/.31)); f.putpixel((0,y),int(255*t*t*(3-2*t)))
im.paste(Image.new('RGB',(W,H),(9,7,24)),(0,0),f.resize((W,H)))
im.resize((1920,1080),Image.LANCZOS).save('art/background.png')
# The PS5's own format: 3840x2160, BC7 (mode 6, opaque) in a DX10 DDS. Kept compressed; app/make_app.py unpacks it.
import numpy as np, struct, zlib
a=np.asarray(im,dtype=np.float32); b=a.reshape(H//4,4,W//4,4,3).transpose(0,2,1,3,4).reshape(-1,16,3)
mean=b.mean(1,keepdims=True); c=b-mean; cov=np.einsum('nki,nkj->nij',c,c); v=np.ones((len(b),3),np.float32)
for _ in range(8): v=np.einsum('nij,nj->ni',cov,v)+1e-6; v/=np.linalg.norm(v,axis=1,keepdims=True)
t=np.einsum('nki,ni->nk',c,v); e0=mean[:,0]+v*t.min(1,keepdims=True); e1=mean[:,0]+v*t.max(1,keepdims=True)
WT=np.array([0,4,9,13,17,21,26,30,34,38,43,47,51,55,60,64],np.int32)
q=lambda e: np.clip(np.round((e-1)/2),0,127).astype(np.int32)
def best(q0,q1):
    p0=(q0*2+1)[:,None]; p1=(q1*2+1)[:,None]; pal=((64-WT)[None,:,None]*p0+WT[None,:,None]*p1+32)>>6
    d=np.stack([((b-pal[:,k:k+1])**2).sum(2) for k in range(16)],2); i=d.argmin(2); return i,d.min(2).sum(1)
q0,q1=q(e0),q(e1); idx,err=best(q0,q1)
for _ in range(2):                                                  # least squares for the two ends
    w=WT[idx]/64.; aa=((1-w)**2).sum(1); bb=(w*w).sum(1); ab=((1-w)*w).sum(1); det=aa*bb-ab*ab; ok=det>1e-4; det=np.where(ok,det,1)
    x0=np.einsum('nk,nki->ni',1-w,b); x1=np.einsum('nk,nki->ni',w,b)
    n0=q((bb[:,None]*x0-ab[:,None]*x1)/det[:,None]); n1=q((aa[:,None]*x1-ab[:,None]*x0)/det[:,None]); i2,er2=best(n0,n1); g=ok&(er2<err)
    q0[g],q1[g],idx[g],err[g]=n0[g],n1[g],i2[g],er2[g]
f=idx[:,0]>=8; q0[f],q1[f]=q1[f].copy(),q0[f].copy(); idx[f]=15-idx[f]      # the first index has no top bit
lo=np.full(len(b),1<<6,np.uint64); hi=np.zeros(len(b),np.uint64); at=7
def put(val,n):
    global lo,hi,at
    val=val.astype(np.uint64)
    if at<64: lo|=val<<np.uint64(at)
    if at<64<at+n: hi|=val>>np.uint64(64-at)
    if at>=64: hi|=val<<np.uint64(at-64)
    at+=n
for k in range(3): put(q0[:,k],7); put(q1[:,k],7)
one=np.ones(len(b),np.uint64); put(one*np.uint64(127),7); put(one*np.uint64(127),7); put(one,1); put(one,1)
for k in range(16): put(idx[:,k],3 if k==0 else 4)
assert at==128
head=b'DDS '+struct.pack('<7I',124,0xa1007,H,W,W*H,0,1)+bytes(44)+struct.pack('<2I4s5I',32,4,b'DX10',0,0,0,0,0)+struct.pack('<5I',0x1000,0,0,0,0)+struct.pack('<5I',98,3,0,1,0)
dds=head+np.stack([lo,hi],1).astype('<u8').tobytes(); assert len(head)==148 and len(dds)==148+W*H
open('app/pic0.dds.z','wb').write(zlib.compress(dds,9)); print('rms error',float(np.sqrt(err.mean()/48)))
