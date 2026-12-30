# màu: JPEG (vùng trong suốt được loang màu mép cho khỏi viền bẩn); độ trong: PNG xám
import sys,io,glob,os
from PIL import Image,ImageFilter
import numpy as np
W,H=300,240
def goi(m,d,q):
    t=0
    ims=[Image.open(f'{d}/{m}-{k}.png').convert('RGBA') for k in 'dung ngoi ngu ngoixuong nguxuong chay dap lan xoay'.split()]
    n=sum(i.width//W for i in ims); A=Image.new('RGBA',(W*12,H*((n+11)//12))); j=0
    for i in ims:
        for k in range(i.width//W): A.paste(i.crop((k*W,0,k*W+W,H)),(j%12*W,j//12*H)); j+=1
    a=np.asarray(A).astype(np.float32); al=a[...,3:]/255; pm=a[...,:3]*al; out=a[...,:3].copy(); fill=np.zeros_like(pm); w=np.zeros_like(al)
    P=Image.fromarray(pm.astype(np.uint8)); L=Image.fromarray(a[...,3].astype(np.uint8))
    for r in (3,8):
        p=np.asarray(P.filter(ImageFilter.GaussianBlur(r))).astype(np.float32); l=np.asarray(L.filter(ImageFilter.GaussianBlur(r))).astype(np.float32)[...,None]/255
        m_=(w<.02)&(l>.02); fill=np.where(m_,p/np.maximum(l,.02),fill); w=np.where(m_,l,w)
    out=np.where(al>.02,out,np.where(w>.02,fill,128)).clip(0,255).astype(np.uint8)
    b=io.BytesIO(); Image.fromarray(out).save(b,'JPEG',quality=q,subsampling=2,optimize=True); c=io.BytesIO(); L.save(c,'PNG',optimize=True)
    return b.getvalue(),c.getvalue(),n
if __name__=='__main__':
    os.makedirs(sys.argv[2],exist_ok=True)
    for m in sys.argv[3:]:
        j,p,n=goi(m,sys.argv[1],82); open(f'{sys.argv[2]}/{m}.jpg','wb').write(j); open(f'{sys.argv[2]}/{m}.png','wb').write(p); print(m,n,(len(j)+len(p))//1024,'KB')
