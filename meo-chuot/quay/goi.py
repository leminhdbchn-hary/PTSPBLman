# Nén khung hình mỗi động tác: màu là JPEG (vùng trong suốt loang màu mép cho khỏi viền bẩn), độ trong là PNG xám
import sys,io,os
from PIL import Image,ImageFilter
import numpy as np
from concurrent.futures import ThreadPoolExecutor
def goi(a):
    src,dst,q=a
    A=Image.open(src).convert('RGBA'); a=np.asarray(A).astype(np.float32); al=a[...,3:]/255; pm=a[...,:3]*al; fill=np.zeros_like(pm); w=np.zeros_like(al)
    P=Image.fromarray(pm.astype(np.uint8)); L=Image.fromarray(a[...,3].astype(np.uint8))
    for r in (3,8):
        p=np.asarray(P.filter(ImageFilter.GaussianBlur(r))).astype(np.float32); l=np.asarray(L.filter(ImageFilter.GaussianBlur(r))).astype(np.float32)[...,None]/255
        m=(w<.02)&(l>.02); fill=np.where(m,p/np.maximum(l,.02),fill); w=np.where(m,l,w)
    out=np.where(al>.02,a[...,:3],np.where(w>.02,fill,128)).clip(0,255).astype(np.uint8)
    Image.fromarray(out).filter(ImageFilter.UnsharpMask(1,55,1)).save(dst+'.jpg','JPEG',quality=q,subsampling=2,optimize=True); L.quantize(32).convert('L').save(dst+'.png','PNG',optimize=True)
    return dst,(os.path.getsize(dst+'.jpg')+os.path.getsize(dst+'.png'))//1024
if __name__=='__main__':
    d,o,m=sys.argv[1:4]; os.makedirs(o,exist_ok=True)
    k='dung ngoi ngu ngoixuong nguxuong dap choang ngat nam di bay'.split()
    with ThreadPoolExecutor(3) as e:
        for r in e.map(goi,[(f'{d}/{m}-{x}.png',f'{o}/{m}-{x}',84) for x in k]): print(*r,'KB')
