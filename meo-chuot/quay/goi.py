# Nén khung hình: mỗi động tác một tệp .khung, gồm nhiều hàng 25 khung; mỗi hàng là [độ dài 4 byte][ảnh WebP]
import sys,io,os,struct
from PIL import Image,ImageFilter
from concurrent.futures import ThreadPoolExecutor
KH=192; K='dung ngoi ngu ngoixuong nguxuong dap choang ngat nam lan di bay'.split()
def goi(a):
    src,dst,q=a; A=Image.open(src).convert('RGBA'); L=A.getchannel('A').point(lambda v:0 if v<6 else v)
    # loang màu mép ra vùng trong suốt cho khỏi viền bẩn, rồi làm nét
    P=Image.new('RGB',A.size); P.paste(A.convert('RGB'),(0,0),L); B=P.copy(); m=L
    for r in (2,5):
        p=P.filter(ImageFilter.BoxBlur(r)); l=m.filter(ImageFilter.BoxBlur(r))
        import numpy as np
        pn=np.asarray(p,np.float32); ln=np.asarray(l,np.float32)[...,None]/255; bn=np.asarray(B); mn=np.asarray(m)[...,None]
        n=np.where(mn>40,bn if r==2 else bn,np.clip(pn/np.maximum(ln,.02),0,255)).astype(np.uint8)
        if r==2: A1=np.asarray(A.convert('RGB')); n=np.where(np.asarray(L)[...,None]>40,A1,n)
        B=Image.fromarray(n); mm=(np.maximum(mn[...,0],(ln[...,0]>.02)*255)).astype(np.uint8); m=Image.fromarray(mm); P=Image.new('RGB',A.size); P.paste(B,(0,0),m)
    R=B.filter(ImageFilter.UnsharpMask(1,55,1)); R.putalpha(L); out=b''
    for y in range(0,A.height,KH):
        b=io.BytesIO(); R.crop((0,y,A.width,y+KH)).save(b,'WEBP',quality=q,method=4,alpha_quality=80); d=b.getvalue(); out+=struct.pack('<I',len(d))+d
    open(dst,'wb').write(out); return len(out)
if __name__=='__main__':
    d,o,ms=sys.argv[1:4]; q=int(sys.argv[4]) if len(sys.argv)>4 else 80; os.makedirs(o,exist_ok=True)
    with ThreadPoolExecutor(3) as e:
        for m in ms.split(','): print(m,sum(e.map(goi,[(f'{d}/{m}-{x}.png',f'{o}/{m}-{x}.khung',q) for x in K if os.path.exists(f'{d}/{m}-{x}.png')]))//1024,'KB',flush=True)
