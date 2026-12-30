// Mèo 3D tự dựng: thân là khối tròn hoà liền nhau (SDF), vẽ bằng tia, nên xoay hướng nào cũng mượt.
// Trục: y lên, z về phía trước mặt mèo, x ngang. Đơn vị và khung hình giống bên rồng.
const PI=Math.PI,NG=.17,sin=Math.sin,cos=Math.cos;
const mix=(a,b,t)=>typeof a==='number'?a+(b-a)*t:Array.isArray(a)?a.map((x,i)=>mix(x,b[i],t)):Object.fromEntries(Object.keys(a).map(k=>[k,mix(a[k],b[k],t)]));
const sm=t=>{t=Math.min(1,Math.max(0,t));return t*t*(3-2*t);};
let W,H,OX,OY,PX,S=2,gl,P1,P2,fb,U1={},U2={};const cv=document.getElementById('c');
const VS=`#version 300 es
void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.-1.,0,1);}`;
const FS1=`#version 300 es
precision highp float;layout(location=0)out vec4 oA;layout(location=1)out vec4 oN;
uniform vec4 uF;uniform vec2 uR;uniform mat3 uQ;uniform vec3 uT;       // khung; ma trận từ thế giới về mèo
uniform vec3 hip,ngc,dau,cd;uniform mat3 uD;uniform vec3 goi[4],vai[4],chan[4],duoi[7];uniform float tai,mom;
float cap(vec3 p,vec3 a,vec3 b,float r,float s,out float h){vec3 q=p-a,d=b-a;h=clamp(dot(q,d)/max(dot(d,d),1e-5),0.,1.);return length(q-d*h)-mix(r,s,h);}
float ell(vec3 p,vec3 r){float k=length(p/r),m=length(p/(r*r));return k<1e-3?-min(r.x,min(r.y,r.z)):k*(k-1.)/m;}
float smin(float a,float b,float k){float h=max(k-abs(a-b),0.)/k;return min(a,b)-h*h*k*.25;}
vec4 gL;float gP;                                                  // toạ độ riêng của bộ phận, mã bộ phận
float map(vec3 p){float h;
  float d=cap(p,hip,ngc,.56,.50,h);gP=0.;vec3 ax=normalize(ngc-hip);gL=vec4(h,p.x,dot(p-mix(hip,ngc,h),normalize(cross(ax,vec3(1,0,0)))),0);
  d=smin(d,cap(p,ngc,dau+vec3(0,-.35,-.1),.44,.40,h),.25);
  float dl=1e3;for(int i=0;i<4;i++){float a=cap(p,vai[i],goi[i],i<2?.22:.31,.18,h);if(a<dl){dl=a;}a=smin(a,cap(p,goi[i],chan[i],.175,.155,h),.08);
    a=smin(a,ell(p-chan[i]-vec3(0,-.02,.08),vec3(.20,.15,.26)),.06);if(a<dl)dl=a;}
  if(dl<d){gP=2.;gL=vec4(p,0);}d=smin(d,dl,.16);
  float dt=1e3,tt=0.;for(int i=0;i<6;i++){float a=cap(p,duoi[i],duoi[i+1],.135+.012*float(i),.135+.012*float(i+1),h);if(a<dt){dt=a;tt=(float(i)+h)/6.;}}
  if(dt<d){gP=3.;gL=vec4(tt,0,0,0);}d=smin(d,dt,.10);
  vec3 q=(p-dau)*uD;                                               // toạ độ đầu
  float e=ell(q,vec3(1.10,.90,.92));e=smin(e,ell(q-vec3(0,-.31,.55),vec3(.54,.33,.40)),.28);
  vec3 a=vec3(abs(q.x),q.yz)-vec3(.62,.56,-.02);float ct=cos(-.26-tai),st=sin(-.26-tai);a.xy=mat2(ct,-st,st,ct)*a.xy;
  float y=clamp(a.y/.84,0.,1.4);vec3 w=vec3(.44,1.,.25)*(1.-y*1.05)*(1.+.25*y*(1.-y));float ea=(length(a.xz*vec2(1.,1.7))-w.x)*.55;ea=max(ea,max(-a.y-.3,a.y-.98));ea-=.045;
  float he=smin(e,ea,.10);
  if(he<d){gP=ea<e-.01?4.:1.;gL=ea<e-.01?vec4(a,0):vec4(q,0);}d=smin(d,he,.06);
  vec3 n=normalize(dau+vec3(0,-.35,-.1)-ngc);vec3 cc=cd;vec3 v=p-cc;float hy=dot(v,n);float cl=length(vec2(length(v-n*hy)-.52,hy*.75))-.095;if(cl<d){gP=5.;d=cl;}
  float b=length(p-cc-uD*vec3(0,-.13,.66))-.17;if(b<d){gP=6.;gL=vec4(p-cc-uD*vec3(0,-.13,.66),0);d=b;}
  return d;}
void main(){vec2 s=vec2(gl_FragCoord.x/uF.w-uF.x,gl_FragCoord.y/uF.w-uF.y)/uF.z;       // uF: ox, đáy, px, S
  const float n_=.17;vec3 D=vec3(0,-sin(n_),-cos(n_)),U=vec3(0,cos(n_),-sin(n_));vec3 o=(vec3(s.x,0,0)+U*s.y-D*8.-uT)*uQ,d=D*uQ;   // uQ: cột là trục của mèo
  oA=vec4(0);oN=vec4(0);vec3 c=vec3(0,1.6,0)-o;float b=dot(c,d),q=dot(c,c)-b*b;if(q>12.)return;float t=b-sqrt(12.-q),e=b+sqrt(12.-q);
  for(int i=0;i<90;i++){float h=map(o+d*t);if(h<.004){vec3 p=o+d*t;vec4 L=gL;float P=gP;vec2 k=vec2(1,-1)*.006;
      vec3 n=normalize(k.xyy*map(p+k.xyy)+k.yyx*map(p+k.yyx)+k.yxy*map(p+k.yxy)+k.xxx*map(p+k.xxx));oA=vec4(L.xyz,P+1.);oN=vec4(uQ*n,1);return;}
    t+=h*.8;if(t>e)return;}}`;
const FS2=`#version 300 es
precision highp float;uniform sampler2D tA,tN;uniform vec3 nen,soc,bung,dom,net,mat;uniform float kieu,mo,mieng;uniform vec2 nhin;out vec4 o;   // kieu: 0 trơn, 1 vằn, 2 đốm, 3 xiêm
float nh(vec3 p){return sin(p.x*2.7+1.3)*sin(p.y*3.1+.4)*sin(p.z*2.9+2.1)+.45*sin(p.x*5.1+p.z*3.)*sin(p.y*4.7+1.);}
float S(float e,float w,float x){return 1.-smoothstep(e-w,e+w,x);}
void main(){ivec2 u=ivec2(gl_FragCoord.xy);vec4 A=texelFetch(tA,u,0),N=texelFetch(tN,u,0);if(A.a<.5){o=vec4(0);return;}
  vec3 p=A.xyz,n=N.xyz,c=nen;float P=floor(A.a-.5),toi=dot(nen,vec3(.33))<.25?1.:0.,bong=0.;
  if(P==0.){if(kieu==1.)c=mix(c,soc,S(.0,.25,-sin(p.x*17.)*.9+.25-p.z*1.2));if(kieu==2.){float q=nh(vec3(p.x*2.2,p.y,p.z)+.5);c=mix(c,dom,S(-.10,.03,q));c=mix(c,soc,S(-.42,.03,-q));}c=mix(c,bung,S(-.20,.08,p.z));}
  if(P==2.){if(kieu==1.)c=mix(c,soc,S(.0,.25,-sin(p.y*15.)+.35)*step(.35,p.y));if(kieu==3.)c=mix(c,soc,S(.75,.2,p.y));if(kieu==1.||kieu==2.)c=mix(c,bung,S(.30,.03,p.y));if(kieu==2.)c=mix(c,dom,S(-.15,.03,nh(p*1.3))*step(.32,p.y));}
  if(P==3.){if(kieu==1.)c=mix(c,soc,S(.0,.25,-sin(p.x*26.)));if(kieu==2.)c=mix(dom,soc,step(.5,p.x));if(kieu==3.)c=soc;if(kieu==1.)c=mix(c,bung,smoothstep(.86,.90,p.x));}
  if(P==4.){if(kieu==2.)c=dom;if(kieu==3.)c=soc;float w=S(.27*(1.-p.y*1.30),.02,abs(p.x))*step(.02,p.y)*step(0.,p.z);c=mix(c,mix(vec3(.96,.62,.66),nen,toi*.45),w);}
  if(P==1.){float ax=abs(p.x);
    if(kieu==1.){float k=S(.055,.02,min(ax,abs(ax-.24)+max(0.,.55-p.y)*.2))*step(.36,p.y);k=max(k,S(.05,.02,min(abs(p.y+.02+ax*.1),abs(p.y+.26-ax*.1)))*smoothstep(.72,.80,ax));c=mix(c,soc,k);}
    if(kieu==2.){c=mix(c,dom,S(.0,.03,length(vec2(p.x-.62,p.y-.42))-.52));c=mix(c,soc,S(.0,.03,length(vec2(p.x+.72,p.y-.40))-.46));}
    if(kieu==3.)c=mix(c,soc,S(.0,.14,length(vec2(p.x*.95,p.y+.16))-.50)*step(0.,p.z)*.9);
    if(toi<.5)c=mix(c,bung,S(.0,.03,length(vec2(p.x*.72,p.y+.40))-.24)*step(0.,p.z));
    if(p.z>0.){
      c=mix(c,vec3(1.,.50,.56),S(.0,.10,length(vec2(ax-.70,(p.y+.27)*1.4))-.10)*(toi>.5?.38:.55));
      vec2 e=vec2(ax-.43,p.y-.0);float sx=sign(p.x),w=.045;                    // mắt
      if(mo>.14){vec2 q=vec2(e.x/.265,e.y/.305);float r=length(q),mi=(e.y-(.305*(2.*mo-1.)+.02));float vis=S(1.,.03,r)*S(0.,.012,mi);
        vec3 m=mix(mat*1.12+.03,mat*.80,smoothstep(-.25,.28,e.y));m=mix(net*.6,m,S(.90,.03,r));
        vec2 g=vec2(p.x-sx*.43,e.y)-nhin*vec2(.06,.06);float pu=length(vec2(g.x/.165,g.y/.225));m=mix(m,vec3(.045,.035,.06),S(1.,.05,pu));
        m=mix(m,vec3(1),S(.078,.010,length(g-vec2(-.055,.095))));m=mix(m,vec3(1),S(.034,.010,length(g-vec2(.07,-.10)))*.9);c=mix(c,m,vis);if(toi<.5)c=mix(c,net,S(.028,.010,abs(mi))*S(1.05,.03,r));}
      else{float y=e.y+.03+(e.x*e.x)*1.9-.06;c=mix(c,toi>.5?mat:net,S(.030,.010,abs(y))*S(.22,.02,abs(e.x)));}
      vec2 q=vec2(p.x,p.y+.235);c=mix(c,toi>.5?vec3(.93,.52,.58):vec3(.95,.45,.50),S(.0,.012,max(ax*.80+q.y*-.62-.050,q.y-.035)));
      vec3 lm=toi>.5?vec3(.56,.52,.64):net;float md=abs(length(vec2(ax-.085,p.y+.315))-.085);if(p.y<-.315)c=mix(c,lm,S(.014,.008,md));
      if(mieng>.02)c=mix(c,vec3(.80,.22,.30),S(.0,.012,length(vec2(p.x/.085,(p.y+.42)/(.115*mieng)))-1.)*step(p.y,-.38));
    }}
  if(P==5.){c=vec3(.90,.20,.24);bong=.4;}
  if(P==6.){c=mix(vec3(1.,.80,.28),vec3(.35,.20,.05),max(S(.018,.008,abs(p.y+.02)),S(.035,.01,length(p.xy+vec2(0,.075)))));bong=1.;}
  float l=dot(n,normalize(vec3(-.40,.78,.48))),f=pow(1.-max(0.,dot(n,vec3(0,.17,.98))),2.6);
  float ph=P==1.&&toi>.5?0.:1.;
  if(toi>.5&&P<5.)c=c+vec3(.17,.155,.235)*smoothstep(.15,1.,l)*.55+vec3(.40,.36,.56)*f*.34*smoothstep(-.4,.6,l+.2);
  else c=c*(.80+.24*smoothstep(-.6,.8,l))*mix(vec3(.93,.90,1.),vec3(1),smoothstep(-.5,.4,l))+f*.05;
  c+=bong*pow(max(0.,dot(n,normalize(vec3(-.3,.7,.65)))),24.)*.7;o=vec4(clamp(c,0.,1.),1);}`;
// ---- dựng hình ----
const V={a:(a,b)=>a.map((x,i)=>x+b[i]),m:(a,k)=>a.map(x=>x*k),d:(a,b)=>a.map((x,i)=>x-b[i]),l:a=>Math.hypot(...a)};
const mm=(A,B)=>[0,1,2].flatMap(c=>[0,1,2].map(r=>A[r]*B[c*3]+A[3+r]*B[c*3+1]+A[6+r]*B[c*3+2]));      // ma trận cột
const Rx=a=>[1,0,0,0,cos(a),sin(a),0,-sin(a),cos(a)],Ry=a=>[cos(a),0,-sin(a),0,1,0,sin(a),0,cos(a)],Rz=a=>[cos(a),sin(a),0,-sin(a),cos(a),0,0,0,1],mv=(M,v)=>[0,1,2].map(r=>M[r]*v[0]+M[3+r]*v[1]+M[6+r]*v[2]);
const goi=(a,b,L,huong)=>{const d=V.d(b,a),l=Math.min(V.l(d),2*L*.995),m=V.m(V.a(a,b),.5),h=Math.sqrt(L*L-l*l/4);let n=[0,d[2]*-1,d[1]];const k=Math.hypot(...n)||1;n=n.map(x=>x/k*h);if(n[2]*huong<0)n=n.map(x=>-x);return V.a(m,n);};
const MAU=[
 {ten:'Đen',nen:'#100e14',soc:'#100e14',bung:'#100e14',dom:'#100e14',net:'#100e14',mat:'#f7b92f',kieu:0},
 {ten:'Mướp cam',nen:'#ffb35c',soc:'#e98a35',bung:'#fff4e4',dom:'#ffb35c',net:'#5a3323',mat:'#7cc06a',kieu:1},
 {ten:'Tam thể',nen:'#fff6ea',soc:'#4a3d3c',bung:'#ffffff',dom:'#f59f48',net:'#5e4038',mat:'#e9b04a',kieu:2},
 {ten:'Trắng',nen:'#fdf9f4',soc:'#efe3da',bung:'#ffffff',dom:'#fffdf9',net:'#6d5a56',mat:'#5aa7e6',kieu:0},
 {ten:'Xám',nen:'#aab5c6',soc:'#7d889d',bung:'#f4f7fb',dom:'#b4bdcb',net:'#3c4252',mat:'#f0c04e',kieu:1},
 {ten:'Đen mắt to',nen:'#26222e',soc:'#26222e',bung:'#26222e',dom:'#26222e',net:'#1b1822',mat:'#8fd66a',kieu:0},
 {ten:'Xiêm',nen:'#f8e8d4',soc:'#7a5a4c',bung:'#fff8ee',dom:'#8a6a5b',net:'#4b332c',mat:'#58a9ea',kieu:3}];
const hex=h=>[1,3,5].map(i=>parseInt(h.slice(i,i+2),16)/255);
const DUNG={hip:[0,1.10,-.70],ngc:[0,1.20,.40],dau:[0,2.02,.80],hd:[0,.02,0],ch:[[.27,.17,.46],[-.27,.17,.46],[.31,.17,-.72],[-.31,.17,-.72]],dE:.95,dC:.16,dS:0,dB:0,tai:0,mo:1,nhin:[.2,-.15],mieng:0};
const NGOI={hip:[0,.70,-.42],ngc:[0,1.24,.14],dau:[0,2.10,.42],hd:[0,.02,0],ch:[[.23,.17,.46],[-.23,.17,.46],[.50,.17,.16],[-.50,.17,.16]],dE:-.55,dC:.10,dS:.42,dB:.35,tai:0,mo:1,nhin:[.2,-.2],mieng:0};
const NGU={hip:[0,.60,-.52],ngc:[0,.56,.22],dau:[.05,.92,.78],hd:[.12,.10,.10],ch:[[.34,.15,1.02],[-.34,.15,1.02],[.60,.15,-.05],[-.60,.15,-.05]],dE:-.5,dC:.10,dS:.50,dB:.40,tai:.10,mo:0,nhin:[0,-.2],mieng:0};
const CUON={hip:[0,.90,-.36],ngc:[0,1.12,.28],dau:[0,.98,.62],hd:[0,.95,0],ch:[[.30,.40,.62],[-.30,.40,.62],[.40,.30,.34],[-.40,.30,.34]],dE:-1.2,dC:-.42,dS:0,dB:0,tai:.45,mo:0,nhin:[0,0],mieng:0};
let mau;
function ve(ps,yaw,ex){ // ex: {R: ma trận thêm, T: dời}
  ex=ex||{};const M=mm(Ry(yaw),ex.R||[1,0,0,0,1,0,0,0,1]),T=ex.T||[0,0,0];
  const D=mm(mm(Ry(ps.hd[0]),Rx(ps.hd[1])),Rz(ps.hd[2])),vai=[],gg=[],ch=ps.ch.map(c=>c.slice());
  for(let i=0;i<4;i++){const s=i%2?-1:1,b=i<2?V.a(ps.ngc,[s*.25,-.10,.04]):V.a(ps.hip,[s*.29,-.06,-.02]),d=V.d(ch[i],b),l=V.l(d),X=1.05;if(l>X)ch[i]=V.a(b,V.m(d,X/l));vai.push(b);gg.push(goi(b,ch[i],.53,i<2?-1:1));}
  const du=[V.a(ps.hip,[0,.20,-.40])];let e=ps.dE,b=ps.dB;for(let i=0;i<6;i++){const p=du[i],q=[p[0]+.31*sin(b)*cos(e),p[1]+.31*sin(e),p[2]-.31*cos(b)*cos(e)];if(!ex.R)q[1]=Math.max(.17,q[1]);du.push(q);e+=ps.dC;b+=ps.dS;}
  const n=V.d(V.a(ps.dau,[0,-.35,-.1]),ps.ngc),nl=V.l(n),cd=V.a(ps.ngc,V.m(n,.20/nl));
  gl.bindFramebuffer(gl.FRAMEBUFFER,fb);gl.viewport(0,0,W*S,H*S);gl.useProgram(P1);
  const u=(k,f,...v)=>gl[f](gl.getUniformLocation(P1,k),...v),v3=(k,v)=>u(k,'uniform3fv',v.flat());
  u('uF','uniform4f',OX,H-OY,PX,S);u('uQ','uniformMatrix3fv',false,M);v3('uT',T);v3('hip',ps.hip);v3('ngc',ps.ngc);v3('dau',ps.dau);v3('cd',cd);u('uD','uniformMatrix3fv',false,D);v3('goi',gg);v3('vai',vai);v3('chan',ch);v3('duoi',du);u('tai','uniform1f',ps.tai);
  gl.drawArrays(gl.TRIANGLES,0,3);gl.bindFramebuffer(gl.FRAMEBUFFER,null);gl.useProgram(P2);
  const w=(k,f,...v)=>gl[f](gl.getUniformLocation(P2,k),...v);w('tA','uniform1i',0);w('tN','uniform1i',1);for(const k of ['nen','soc','bung','dom','net','mat'])w(k,'uniform3fv',hex(mau[k]));w('kieu','uniform1f',mau.kieu);w('mo','uniform1f',ps.mo);w('mieng','uniform1f',ps.mieng);w('nhin','uniform2fv',ps.nhin);
  gl.clearColor(0,0,0,0);gl.clear(gl.COLOR_BUFFER_BIT);gl.drawArrays(gl.TRIANGLES,0,3);
  // ghép: ria phía xa, viền kem, mèo, ria phía gần
  const g=nho.getContext('2d');g.clearRect(0,0,W,H);g.imageSmoothingQuality='high';g.drawImage(cv,0,0,W,H);
  const v=vien.getContext('2d');v.globalCompositeOperation='source-over';v.clearRect(0,0,W,H);for(let i=0;i<20;i++)v.drawImage(nho,2.5*cos(i*PI/10),2.5*sin(i*PI/10));v.globalCompositeOperation='source-in';v.fillStyle='#fffaf0';v.fillRect(0,0,W,H);
  const o=ra.getContext('2d',{willReadFrequently:true});o.clearRect(0,0,W,H);
  const chieu=p=>{const q=V.a(mv(M,V.a(ps.dau,mv(D,p))),T);return [OX+PX*q[0],OY-PX*(q[1]*cos(NG)-q[2]*sin(NG))];},ria=gan=>{for(const s of [1,-1]){const h=mv(M,mv(D,[s*.75,0,.55]));if((h[2]*cos(NG)>.05)!==gan)continue;
    for(const j of [-1,0,1]){const a=chieu([s*.56,-.27+j*.05,.66]),b=chieu([s*1.38,-.24+j*.17,.50]),c=chieu([s*1.0,-.20+j*.10,.66]);for(const [cl,l] of [['rgba(255,250,240,.9)',2.2],[mau.kieu===0&&hex(mau.nen)[0]<.3?'#8d86a3':mau.net,1]]){o.strokeStyle=cl;o.lineWidth=l;o.lineCap='round';o.beginPath();o.moveTo(...a);o.quadraticCurveTo(...c,...b);o.stroke();}}}};
  ria(false);o.drawImage(vien,0,0);o.drawImage(nho,0,0);ria(true);return o.getImageData(0,0,W,H);}
const mk=()=>document.createElement('canvas'),nho=mk(),vien=mk(),ra=mk();
const chamDat=im=>{let y1=0;for(let y=H-1;y>0&&!y1;y--)for(let x=0;x<W;x++)if(im.data[(y*W+x)*4+3]>90){y1=y;break;}
  const dy=OY+3-y1,k=new ImageData(W,H);for(let y=0;y<H;y++){const t=y-dy;if(t>=0&&t<H)k.data.set(im.data.subarray(t*W*4,(t+1)*W*4),y*W*4);}return k;};
window.dung=(m,o)=>{mau=MAU[m-100];({W,H}=o);OX=o.ox;OY=o.oy;PX=o.px;cv.width=W*S;cv.height=H*S;for(const c of [nho,vien,ra]){c.width=W;c.height=H;}
  if(!gl){gl=cv.getContext('webgl2',{alpha:true,premultipliedAlpha:false,antialias:false,preserveDrawingBuffer:true});if(!gl.getExtension('EXT_color_buffer_float'))throw 'float';
    const P=f=>{const p=gl.createProgram();for(const [t,s] of [[gl.VERTEX_SHADER,VS],[gl.FRAGMENT_SHADER,f]]){const h=gl.createShader(t);gl.shaderSource(h,s);gl.compileShader(h);if(!gl.getShaderParameter(h,gl.COMPILE_STATUS))throw new Error(gl.getShaderInfoLog(h));gl.attachShader(p,h);}gl.linkProgram(p);if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw new Error(gl.getProgramInfoLog(p));return p;};P1=P(FS1);P2=P(FS2);
    fb=gl.createFramebuffer();gl.bindFramebuffer(gl.FRAMEBUFFER,fb);for(let i=0;i<2;i++){gl.activeTexture(gl.TEXTURE0+i);const t=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,t);gl.texStorage2D(gl.TEXTURE_2D,1,gl.RGBA32F,W*S,H*S);for(const k of [gl.TEXTURE_MIN_FILTER,gl.TEXTURE_MAG_FILTER])gl.texParameteri(gl.TEXTURE_2D,k,gl.NEAREST);gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.COLOR_ATTACHMENT0+i,gl.TEXTURE_2D,t,0);}gl.drawBuffers([gl.COLOR_ATTACHMENT0,gl.COLOR_ATTACHMENT1]);}
  return true;};
// ---- động tác ----
const GOC=window.GOC=37,YAW=PI/4;
const them=(p,o)=>({...p,...o});
const buoc=u=>{const f=[],b=2*PI*u;for(let i=0;i<4;i++){const s=i%2?-1:1,t=((u+(i===0||i===3?0:.5))%1+1)%1,z=t<.55?.36-.72*t/.55:-.36+.72*sm((t-.55)/.45),y=t<.55?0:.30*sin(PI*(t-.55)/.45);f.push([s*.25,.17+y,(i<2?.44:-.70)+z]);}
  return them(DUNG,{hip:[.03*sin(b),1.10+.045*cos(2*b),-.70],ngc:[-.03*sin(b),1.20+.045*cos(2*b+.7),.40],dau:[-.02*sin(b),2.02+.05*cos(2*b+1.4),.82],hd:[.03*sin(b),.02+.03*cos(2*b),.035*sin(b)],ch:f,dE:.85+.08*cos(2*b),dC:.18,dB:.22*sin(b),dS:-.10*sin(b+.6),tai:.03*cos(2*b),nhin:[.1,0]});};
const phi=u=>{const b=2*PI*u,x=.5+.5*cos(b),h=.10+.40*Math.pow(x,1.2),n=.24*sin(b);   // x=1: vươn dài trên không, x=0: thu chân
  const hip=[0,1.02+h-n*.6,mix(-.52,-.88,x)],ngc=[0,1.12+h+n*.6,mix(.32,.62,x)],f=s=>[[s*.22,h+mix(.10,.98,x)+.2*Math.max(0,-n),mix(.16,1.52,x)],[s*.26,h+mix(.05,.62,x)+.2*Math.max(0,n),mix(-.22,-1.80,x)]],R=f(1),L=f(-1);
  return them(DUNG,{hip,ngc,dau:[0,ngc[1]+.74,ngc[2]+.50],hd:[0,-.04-n*.35,0],ch:[R[0],L[0],R[1],L[1]].map(c=>[c[0],Math.max(.17,c[1]),c[2]]),dE:.30-n*.9,dC:.05+.10*sin(b+.8),dS:0,tai:.22+.1*x,nhin:[0,.05],mieng:.5});};
const nhay=(i,a)=>[0,.55,.0,.0,.55][i-a]??1;
const Rl=(l,ng)=>mm(Ry(ng||0),Rz(l));
window.quay=(ten,n)=>{const ds=[],t=i=>i/n;
  if(ten==='di'||ten==='bay'){for(let i=0;i<n;i++){const p=(ten==='di'?buoc:phi)(i/n);for(let k=0;k<GOC;k++)ds.push(ve(p,k/(GOC-1)*PI));}return ds;}
  if(ten==='dung')for(let i=0;i<n;i++){const b=PI*i/Math.max(1,n-1);ds.push(ve(them(DUNG,{ngc:[0,1.20+.02*sin(b),.40],dau:[0,2.02+.03*sin(b),.80],dB:.25*cos(b),dS:.10*cos(b)}),YAW));}
  if(ten==='ngoi')for(let i=0;i<n;i++){const b=PI*i/Math.max(1,n-1);ds.push(ve(them(NGOI,{ngc:[0,1.24+.02*sin(b*2),.14],dau:[.02*sin(b),2.10+.03*sin(b*2),.42],hd:[.05*sin(b),.02,.07*sin(b)],dS:.42+.10*sin(b),dC:.10+.10*sin(b),tai:i>6&&i<9?.18:0,mo:i>=13&&i<18?Math.min(1,nhay(i,13)+(i===13?1:0)):1}),YAW));}
  if(ten==='ngu')for(let i=0;i<n;i++){const b=PI*i/Math.max(1,n-1);ds.push(ve(them(NGU,{hip:[0,.60+.05*sin(b),-.52],ngc:[0,.56+.05*sin(b),.22],dau:[.05,.92+.03*sin(b),.78]}),YAW));}
  if(ten==='ngoixuong')for(let i=0;i<n;i++)ds.push(ve(mix(DUNG,NGOI,sm(i/(n-1))),YAW));
  if(ten==='nguxuong')for(let i=0;i<n;i++){const k=i/(n-1);ds.push(ve(them(mix(NGOI,NGU,sm(k)),{mo:1-sm(k*1.8)}),YAW));}
  if(ten==='dap')for(let i=0;i<n;i++){const k=i/n,E=(a,b,x)=>mix(a,b,sm(x)),L=k<.32?E(0,-.10,k/.32):k<.5?E(-.10,.52,(k-.32)/.18):k<.62?.52:E(.52,0,(k-.62)/.38),y=k<.30?E(.17,1.85,k/.28):k<.5?1.85-1.42*((k-.30)/.20)**2:k<.62?.43:E(.43,.17,(k-.62)/.30)+.25*sin(PI*Math.min(1,(k-.62)/.3)),z=k<.30?E(.46,1.10,k/.28):k<.5?E(1.10,1.92,(k-.30)/.17):k<.62?1.92:E(1.92,.46,(k-.62)/.32),w=k<.32?sm(k/.32):k<.62?1:1-sm((k-.62)/.3);
    ds.push(ve(them(DUNG,{hip:[0,1.10-.10*w,-.70+L*.5],ngc:[0,1.20+(k<.4?.22*w:-.18*w),.40+L],dau:[0,2.02+(k<.4?.20*w:-.22*w),.80+L],hd:[.10*w,.02+(k<.4?-.12:.16)*w,-.08*w],ch:[[.27+.08*w,y,z],[-.27,.17,.46+L*.35],DUNG.ch[2],DUNG.ch[3]],dE:.95+.25*w,dB:.3*sin(k*12),nhin:[.3,-.7*w-.15],mieng:.7*w}),YAW));}
  if(ten==='choang')for(let i=0;i<n;i++){const b=2*PI*i/n;ds.push(chamDat(ve(them(DUNG,{hip:[0,.98,-.70],ngc:[0,1.04,.40],dau:[.10*cos(b),1.84,.82+.06*sin(b)],hd:[.18*cos(b),.12+.12*sin(b),.22*cos(b)],ch:[[.42,.17,.50],[-.42,.17,.50],[.44,.17,-.70],[-.44,.17,-.70]],dE:.3,dC:.2*sin(b),dB:.4*cos(b),tai:.38,mo:.62,nhin:[.9*cos(b*2),.9*sin(b*2)],mieng:.45}),YAW,{R:Rl(.13*cos(b))})));}
  const X=them(DUNG,{hip:[0,1.05,-.66],ngc:[0,1.10,.36],dau:[0,1.86,.62],hd:[0,-.05,.10],ch:[[.34,.42,.98],[-.30,.50,.86],[.34,.40,-1.10],[-.30,.46,-.98]],dE:.1,dC:.12,dB:0,dS:.12,tai:.35,mo:0,mieng:.6});
  const nga=(l,p)=>chamDat(ve(p,YAW,{R:Rl(l,-34*PI/180*Math.min(1,l/-1.42)),T:[-1.05*sin(Math.abs(l)),Math.max(0,Math.abs(l)-.3)*.7,0]}));
  if(ten==='ngat')for(let i=0;i<n;i++){const k=(i+1)/n,u=Math.min(1,k/.55),l=k<.55?-1.42*u*u*u:-1.42*(1-.10*Math.abs(sin((k-.55)/.45*2*PI))*(1-(k-.55)/.45));ds.push(nga(l,them(mix(them(DUNG,{mo:.6,tai:.35,mieng:.45}),X,sm(k/.5)),{mo:k>.3?0:.6-k})));}
  if(ten==='nam')for(let i=0;i<n;i++){const b=PI*i/Math.max(1,n-1);ds.push(nga(-1.42,them(X,{ngc:[0,1.10+.03*sin(b),.36],dau:[0,1.86+.03*sin(b),.62]})));}
  if(ten==='lan')for(let i=0;i<n;i++){const a=2*PI*i/n,R=Rx(a),c=[0,.98,.12],r=mv(R,c);ds.push(chamDat(ve(CUON,62*PI/180,{R,T:V.a([0,.45,0],mv(Ry(62*PI/180),[0,c[1]-r[1],c[2]-r[2]-.12]))})));}
  return ds;};
window.taTranh=(ds,cot)=>{const c=mk();c.width=W*Math.min(cot,ds.length);c.height=H*Math.ceil(ds.length/cot);const g=c.getContext('2d');ds.forEach((x,i)=>g.putImageData(x,(i%cot)*W,Math.floor(i/cot)*H));return c.toDataURL('image/png');};
window.san=true;
