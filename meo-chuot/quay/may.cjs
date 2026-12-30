const {chromium}=require('playwright'),http=require('http'),fs=require('fs'),path=require('path');
const SRC=process.argv[2],OUT=process.argv[3],bes=process.argv[4].split(',').map(Number),clips=JSON.parse(process.argv[5]),opt=JSON.parse(process.argv[6]);
// chỗ duy nhất phải thêm vào mã rồng: chân trước giơ theo ý mình
const va=s=>{const a="const gio=l.front&&l.s>0?this.gio:0;";if(!s.includes(a))throw 'khong thay cho va';return s.replace(a,"if(this.tay&&l.front&&l.s>0){foot.lerp(V(this.tay.x,this.tay.y,this.tay.z),this.tay.w);fold=lerp(fold,this.tay.f,this.tay.w);}"+a);};
const sv=http.createServer((q,a)=>{const u=q.url.split('?')[0],f=u.startsWith('/src/')?path.join(SRC,path.normalize(u.slice(4))):path.join(__dirname,path.basename(u));if(!fs.existsSync(f)){a.writeHead(404);return a.end();}
 a.setHeader('content-type',f.endsWith('.js')?'text/javascript':'text/html');let b=fs.readFileSync(f);if(f.endsWith('rong3d/rong.js'))b=va(b.toString());a.end(b);}).listen(0,'127.0.0.1',async()=>{
 const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']}),p=await b.newPage();p.on('pageerror',e=>console.log('LOI',e.message));p.on('console',m=>m.type()==='error'&&console.log(m.text().slice(0,300)));
 await p.goto(`http://127.0.0.1:${sv.address().port}/${process.env.TRANG||'quay'}.html`);await p.waitForFunction('window.san',null,{timeout:60000});
 for(const m of bes){const t=Date.now();await p.evaluate(([m,o])=>dung(m,o),[m,opt]);for(const [k,n] of clips){const u=await p.evaluate(([k,n,c])=>taTranh(quay(k,n),25),[k,n,opt.cot||n]);fs.writeFileSync(`${OUT}/${m}-${k}.png`,Buffer.from(u.split(',')[1],'base64'));}console.log(m,(Date.now()-t)/1000+'s');}
 await b.close();sv.close();});
