// node compose.js ep[,ep] [test] : local-only server plus headless Edge workers
const http=require('http'),fs=require('fs'),path=require('path'),{spawn}=require('child_process');
const W=__dirname,R=process.env.DIARY_ROOT||'D:/git/AppleTown',eps=process.argv[2].split(','),test=process.argv[3]=='test',M=test?1:4;
const send=(r,f)=>{fs.readFile(f,(e,b)=>{r.writeHead(e?404:200,{'Content-Type':f.endsWith('.html')?'text/html; charset=utf-8':f.endsWith('.js')?'text/javascript; charset=utf-8':'image/*'});r.end(b)})};
let left=0;const jobs=[],procs={};
const srv=http.createServer((q,r)=>{const u=decodeURIComponent(q.url.split('?')[0]);
 if(u.startsWith('/save/')){const f=path.join(W,'out',u.slice(6));fs.mkdirSync(path.dirname(f),{recursive:true});const w=fs.createWriteStream(f);q.pipe(w);w.on('finish',()=>r.end())}
 else if(u.startsWith('/done/')||u.startsWith('/err/')){r.end();console.log(u,((Date.now()-T)/1000).toFixed(0)+'s');const k=u.startsWith('/done/')?u.slice(6):Object.keys(procs)[0];const p=procs[k];delete procs[k];p&&p.kill();if(u.startsWith('/err/'))process.exitCode=1;next()}
 else if(u.startsWith('/p/'))send(r,R+'/'+u.slice(3));else if(u.startsWith('/v/'))send(r,W+'/'+u.slice(3));else send(r,W+u)});
for(const e of eps)for(let a=0;a<M;a++)jobs.push([e,a]);const T=Date.now();
function next(){if(!jobs.length){if(!Object.keys(procs).length){srv.close();setTimeout(()=>process.exit(),300)}return}
 const [e,a]=jobs.shift();procs[e+'/'+a]=spawn('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',['--headless=new','--disable-gpu','--no-first-run','--user-data-dir='+W+'/prof_'+e+a,'--remote-debugging-port=0',`http://127.0.0.1:${srv.address().port}/page.html?ep=${e}&a=${a}&m=${M}${test?'&test=1':''}`],{stdio:'ignore'})}
srv.listen(0,'127.0.0.1',()=>{for(let i=0;i<4;i++)next()});
