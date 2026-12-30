// Quay từng động tác của rồng 3D thành khung hình trong suốt. Rồng quay mặt sang phải, hơi nghiêng về phía người xem.
import * as T from '/src/rong3d/three-lite.js';
import {GD,ANH_SANG} from '/src/rong3d/mo-hinh.js';
import gd1 from '/src/rong3d/gd1.js';
import {Rong,MAU,KIEU} from '/src/rong3d/rong.js';
import {GIONG,bangMau} from '/src/rong3d/giong.js';
Math.random=()=>.5;
T.ShaderChunk.tonemapping_pars_fragment=T.ShaderChunk.tonemapping_pars_fragment.replace('color = agxDefaultContrastApprox( color );','color = agxDefaultContrastApprox( color );color=pow(max(color,vec3(0.)),vec3(1.28));{float l=dot(color,vec3(.2126,.7152,.0722));color=max(vec3(0.),mix(vec3(l),color,1.12));}');
const V=(x,y,z)=>new T.Vector3(x,y,z),PI=Math.PI;
const cv=document.getElementById('c'),r=new T.WebGLRenderer({canvas:cv,antialias:true,alpha:true,preserveDrawingBuffer:true});
r.setClearColor(0,0);r.toneMapping=T.AgXToneMapping;r.toneMappingExposure=1.25;r.shadowMap.enabled=true;r.shadowMap.type=T.PCFSoftShadowMap;
const s=new T.Scene();
{const u=Uint8Array.from(atob(ANH_SANG.ngay),c=>c.charCodeAt(0)),px=new Uint16Array(u.buffer);for(let y=0;y<64;y++)for(let x=32;x<96;x++)for(let c=0;c<4;c++)px[(y*128+x)*4+c]=px[(y*128+(191-x)%128)*4+c];const e=new T.DataTexture(px,128,64,T.RGBAFormat,T.HalfFloatType);e.mapping=T.EquirectangularReflectionMapping;e.magFilter=e.minFilter=T.LinearFilter;e.needsUpdate=true;s.environment=new T.PMREMGenerator(r).fromEquirectangular(e).texture;}
const sun=new T.DirectionalLight('#ffdcb4',2.55);sun.castShadow=true;Object.assign(sun.shadow.camera,{left:-3,right:3,top:3.5,bottom:-2,near:1,far:24});sun.shadow.mapSize.set(1024,1024);sun.shadow.normalBias=.03;sun.shadow.radius=5;s.add(sun,sun.target);
const load=b=>{const u=Uint8Array.from(atob(b),c=>c.charCodeAt(0));return new Promise((ok,no)=>new T.GLTFLoader().parse(u.buffer,'',g=>ok(g.scene),no));};
const goc=await load(gd1);
export const YAW=45*PI/180;
let d,W,H,OY,cam,NX=-4;const DUNG_={hy:1.17,hz:-.80,p:[0,0,0,0,0],ft:[.38,.54,0],fs:[.42,-.62,0],d:[-.10,.17,.10],bend:0,canh:.80};
// px: số điểm ảnh cho mỗi đơn vị rồng; ox, oy: chỗ đặt gốc rồng (giữa bàn chân) trong khung
window.dung=(m,o)=>{
  if(d)s.remove(d.g);
  if(m>=7){const G=GIONG[m-7];MAU[m]=bangMau({g:m-7,sungL:G.sungL,canhL:G.canhL,kieu:(m-7)%7,mau:{}});}
  d=new Rong(goc.clone(true),GD[0],MAU[m],{k:1,gd:0,tuoi:0,canh:MAU[m].canhL?1.28:0,sung:.98,kieu:m,cuiCo:0,cuiDau:0,guc:0,cuon:0});
  if(m>=7&&GIONG[m-7].ten==='Bò Sữa')d.matDo({co:'chuong'});
  d.vat=[];d.F.traverse(x=>{if(x.isMesh)x.frustumCulled=false;});s.add(d.g);d.g.rotation.y=YAW;
  ({W,H}=o);OY=o.oy;r.setPixelRatio(1);r.setSize(W*2,H*2,false);
  const nghieng=.17;cam=new T.OrthographicCamera(-o.ox/o.px,(W-o.ox)/o.px,o.oy/o.px,-(H-o.oy)/o.px,.1,60);
  cam.off=V(0,Math.sin(nghieng)*20,Math.cos(nghieng)*20);return true;};
const buoc=(dt)=>{const n=Math.max(1,Math.round(dt*60));for(let i=0;i<n;i++)d.update(dt/n);};
const out=document.createElement('canvas');
function chup(cd){
  d.chop=99;const p=cd||d.g.position;cam.position.set(p.x,0,p.z).add(cam.off);cam.lookAt(p.x,0,p.z);
  sun.position.set(p.x+NX,7.4,p.z+7);sun.target.position.set(p.x,.8,p.z);
  r.render(s,cam);out.width=W;out.height=H;const g=out.getContext('2d');g.imageSmoothingQuality='high';g.drawImage(cv,0,0,W,H);
  return g.getImageData(0,0,W,H);}
// hoà đuôi vòng lặp vào đầu để lặp không giật
function noi(ds,n){const k=ds.length-n;for(let i=0;i<k;i++){const a=ds[i].data,b=ds[n+i].data,t=(i+1)/(k+1);for(let j=0;j<a.length;j+=4){const x=a[j+3]*t,y=b[j+3]*(1-t),q=x+y;for(let c=0;c<3;c++)a[j+c]=q?(a[j+c]*x+b[j+c]*y)/q:0;a[j+3]=q;}}return ds.slice(0,n);}
const yen=(tu,mat,giay)=>{d.chop=99;d.diTo=d.chayTo=0;d.tuThe(tu);d.bieuCam(mat);for(let i=0;i<giay*60;i++)d.update(1/60);};
const vong=(n,fps)=>{const ds=[];for(let i=0;i<n+Math.ceil(n/6);i++){ds.push(chup());buoc(1/fps);}return noi(ds,n);};
const thang=(n,fps)=>{const ds=[];for(let i=0;i<n;i++){ds.push(chup());buoc(1/fps);}return ds;};
const GOC=37,truc=new T.Group();s.add(truc);
function quanh(){const p=d.g.position.clone(),ds=[];s.remove(d.g);truc.add(d.g);
  for(let i=0;i<GOC;i++){const y=i/(GOC-1)*PI;truc.quaternion.setFromAxisAngle(V(0,1,0),y-YAW);truc.position.copy(p).sub(p.clone().applyQuaternion(truc.quaternion));truc.updateMatrixWorld(true);NX=-4*Math.min(1,Math.sin(y)/Math.sin(YAW));ds.push(chup());}
  truc.remove(d.g);s.add(d.g);NX=-4;return ds;}
// hạ hình cho chạm đất
const chamDat=im=>{let y1=0;for(let y=H-1;y>0&&!y1;y--)for(let x=0;x<W;x++)if(im.data[(y*W+x)*4+3]>90){y1=y;break;}
  const dy=OY-y1,k=new ImageData(W,H);for(let y=0;y<H;y++){const t=y-dy;if(t>=0&&t<H)k.data.set(im.data.subarray(t*W*4,(t+1)*W*4),y*W*4);}return k;};
// nghiêng cả bé quanh gốc chân: lan = độ lật ngang, gat = độ gật
const chupNghieng=(lan,gat,ngoanh=0)=>{s.remove(d.g);truc.add(d.g);const f=V(Math.sin(YAW),0,Math.cos(YAW)),n=V(Math.cos(YAW),0,-Math.sin(YAW)),p0=d.g.position.clone();
  truc.quaternion.setFromAxisAngle(f,lan).multiply(new T.Quaternion().setFromAxisAngle(n,gat));truc.quaternion.premultiply(new T.Quaternion().setFromAxisAngle(V(0,1,0),ngoanh));truc.position.set(-1.15*Math.sin(Math.abs(lan))*(ngoanh?1:0),Math.max(0,Math.abs(lan)-.3)*.9,0);truc.updateMatrixWorld(true);
  const im=chup();truc.remove(d.g);s.add(d.g);truc.position.set(0,0,0);truc.quaternion.identity();return im;};
const NET_CHOANG={mo:.62,doc:.95,tai:.7,xoe:.9,pu:.05,cuoi:-.2,nuoc:0},NET_NGAT={mo:0,doc:.4,tai:.6,xoe:1,pu:.1,cuoi:0,nuoc:0};
const LOANG={hy:1.02,hz:-.80,p:[.02,.04,.05,.06,.10],ft:[.56,.50,0],fs:[.60,-.60,0],d:[-.2,.1,.3],bend:0,canh:.55},NGAT={hy:1.10,hz:-.78,p:[-.05,-.05,-.02,.10,.12],ft:[.42,.80,.75],fs:[.46,-.55,.8],d:[-.1,.2,.2],bend:0,canh:.2};
window.quay=(ten,n)=>{
  if(ten==='dung'){yen('dung','thuong',3);return thang(n,10);}
  if(ten==='ngoi'){yen('ngoi','thuong',3);const ds=[];for(let i=0;i<n;i++){ds.push(chup());d.chop=i===Math.round(n*.62)?0:99;buoc(1/9);}return ds;}
  if(ten==='ngu'){yen('ngu','ngu',5);return thang(n,5);}
  if(ten==='ngoixuong'){yen('dung','thuong',3);d.tuThe('ngoi',9);const ds=[];for(let i=0;i<n;i++){ds.push(chup());buoc(.8/n);}return ds;}
  if(ten==='nguxuong'){yen('ngoi','thuong',3);d.tuThe('ngu',5);d.bieuCam('ngu');const ds=[];for(let i=0;i<n;i++){ds.push(chup());buoc(1.5/n);}return ds;}
  if(ten==='dap'){yen('dung','hai',3);const ds=[],p0=d.g.position.clone(),huong=V(Math.sin(YAW),0,Math.cos(YAW));
    const LEN={hy:1.12,hz:-.62,p:[-.50,-.52,-.46,-.22,-.06],ft:[.30,.95,-.7],fs:[.42,-.45,0],d:[.35,.16,0],bend:0,canh:.1},VO={hy:.98,hz:-.62,p:[.20,.24,.24,.16,.12],ft:[.36,1.00,-.1],fs:[.42,-.72,0],d:[.60,.10,0],bend:0,canh:.3};
    const E=(a,b,t)=>{t=Math.min(1,Math.max(0,t));return a+(b-a)*t*t*(3-2*t);};
    for(let i=0;i<n;i++){const t=i/n;ds.push(chup(p0));
      for(let q=0;q<6;q++){const u=(i+q/6)/n;if(u<.32){d.tuThe('dap',24);d.to=LEN;}else if(u<.64){d.tuThe('dap',34);d.to=VO;}else{d.tuThe('dap',17);d.to=DUNG_;}
        const x=u<.32?E(0,.1,u/.32):u<.5?E(.1,.5,(u-.32)/.18):u<.62?.5:E(.5,0,(u-.62)/.38);d.g.position.copy(p0).addScaledVector(huong,x);d.nhay=u<.5?.22*Math.sin(PI*u/.5):u>.64?.16*Math.sin(PI*(u-.64)/.36):0;
        const w=E(0,1,u/.12)*E(1,0,(u-.70)/.24),y=u<.32?E(.12,2.15,u/.28):2.15-(2.15-.80)*Math.min(1,(u-.32)/.17)**2,z=u<.32?E(.54,1.05,u/.3):E(1.05,1.42,(u-.32)/.17);
        d.tay={w,x:.24,y,z,f:u<.4?-.7:.05};d.chop=99;d.update(.5/n/6);}
      if(i===Math.round(n*.28))d.cuChi('keu',.45);}
    d.tay=null;d.nhay=0;d.g.position.copy(p0);return ds;}
  // lưới: mỗi nhịp chụp đủ GOC góc từ chính diện (0) tới quay lưng (180), tư thế giữ nguyên, chỉ xoay cả bé
  if(ten==='di'){const K=KIEU[d.kieuI],cad=K.cad[0],v=cad*K.sai[0]/K.tru[0];d.tuThe('vui');d.bieuCam('hai');d.diTo=1;d.chayTo=0;
    const di=dt=>{const m=Math.max(1,Math.round(dt*90));for(let i=0;i<m;i++){d.chop=99;d.g.position.x+=Math.sin(YAW)*v*dt/m;d.g.position.z+=Math.cos(YAW)*v*dt/m;d.update(dt/m);}};
    di(4);while(d.buoc%1<.97)di(.004);while(d.buoc%1>.5)di(.002);
    const ds=[];for(let i=0;i<n;i++){ds.push(...quanh());di(1/cad/n);}
    d.diTo=0;d.g.position.set(0,0,0);d.gpC=undefined;d.vel.set(0,0,0);d.dY=[];d.legs.forEach(l=>{l.w=l.sw=undefined;});return ds;}
  if(ten==='bay'){const co=d.canh.map(c=>[c.g.scale.x,c.g.position.clone()]),ds=[],TO=1.5;   // cánh xoè to hơn lúc đứng để thấy rõ
    const LUOT={hy:1.30,hz:-.78,p:[-.02,-.06,-.12,-.10,.0],ft:[.34,.86,.95],fs:[.36,-1.15,.9],d:[.12,.14,.0],bend:0,canh:0};
    const canh=vp=>d.canh.forEach((c,i)=>{const q=i?1:-1;c.g.scale.setScalar(co[i][0]*TO);c.g.position.copy(co[i][1]).add(V(q*.06,.22,-.10));c.g.rotation.set(.30,q*.30,q*(.30+.72*Math.sin(vp)));});
    d.tuThe('bay');d.to=LUOT;d.bieuCam('hai');d.g.position.y=-.30;const qua=dt=>{d.chop=99;d.update(dt);};
    for(let i=0;i<240;i++)qua(1/60);const v0=d.voT;qua(1/60);const nhip=(d.voT-v0)*60;d.voT=0;for(let i=0;i<n*3;i++)qua(1/n/nhip);d.voT=0;
    for(let i=0;i<n;i++){canh(i/n*2*PI);ds.push(...quanh());qua(1/n/nhip);}
    d.canh.forEach((c,i)=>{c.g.scale.setScalar(co[i][0]);c.g.position.copy(co[i][1]);});d.g.position.y=0;d.dY=[];d.legs.forEach(l=>{l.w=l.sw=undefined;});return ds;}
  const ta=(tu,net,giay)=>{d.tuThe('dap',9);d.to=tu;d.nTo=net;for(let i=0;i<giay*60;i++){d.chop=99;d.update(1/60);}};
  if(ten==='choang'){ta(LOANG,NET_CHOANG,2);d.cuChi('keu',60);ta(LOANG,NET_CHOANG,.6);const ds=[];   // loạng choạng, đầu xoay vòng
    for(let i=0;i<n;i++){const t=i/n*2*PI;d.to={...LOANG,p:[.02,.04,.05,.06+.10*Math.sin(t),.10+.18*Math.sin(t)]};for(let q=0;q<4;q++){d.chop=99;d.update(1.1/n/4);}ds.push(chamDat(chupNghieng(.17*Math.cos(t),.07*Math.sin(t))));}
    return ds;}
  if(ten==='ngat'||ten==='nam'){ta(LOANG,NET_CHOANG,2);d.cuChi('keu',60);ta(LOANG,NET_CHOANG,.6);const ds=[],G=-1.42,QUAY=-34*PI/180,N=ten==='ngat'?n:26;   // lảo đảo rồi lăn ra, nảy nhẹ
    for(let i=0;i<N;i++){const t=(i+1)/N,u=Math.min(1,t/.55),l=t<.55?G*u*u*u:G*(1-.10*Math.abs(Math.sin((t-.55)/.45*2*PI))*(1-(t-.55)/.45));d.nTo=t>.3?NET_NGAT:NET_CHOANG;d.to=NGAT;for(let q=0;q<4;q++){d.chop=99;d.update(1.0/N/4);}
      if(ten==='ngat')ds.push(chamDat(chupNghieng(l,0,QUAY*Math.min(1,l/G)-1e-6)));}
    if(ten==='nam')for(let i=0;i<n;i++){ds.push(chamDat(chupNghieng(G,0,QUAY)));for(let q=0;q<8;q++){d.chop=99;d.update(1/60);}}
    return ds;}
};
window.taTranh=(ds,cot)=>{const c=document.createElement('canvas');c.width=W*cot;c.height=H*Math.ceil(ds.length/cot);const g=c.getContext('2d');ds.forEach((x,i)=>g.putImageData(x,(i%cot)*W,Math.floor(i/cot)*H));return c.toDataURL('image/png');};
window.san=true;
