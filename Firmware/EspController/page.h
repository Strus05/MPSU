const char PAGE[] PROGMEM=R"HTML(<!doctype html>
<html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>MPSU · Логический анализатор</title>
<style>
*{box-sizing:border-box}body{margin:4vh auto;width:94%;max-width:1060px;font:16px system-ui;background:#0a121b;color:#e2eaf5}
main,form{background:#121e2a;border:1px solid #2c4052;border-radius:16px;padding:16px;margin:14px 0}
header,nav,label{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap}
h1{font-size:clamp(22px,4vw,36px);margin:8px 0}small,footer{color:#9cb1c5}
button,select{padding:10px 14px;border:0;border-radius:8px;background:#294054;color:white;font:inherit}
button[type=submit]{background:#59e5bd;color:#082320;font-weight:bold}
canvas{width:100%;height:clamp(240px,32vw,320px)}input{width:100%;accent-color:#59e5bd}
section{display:grid;grid-template-columns:repeat(auto-fit,minmax(225px,1fr));gap:24px;margin:18px 0}
#A{color:#59e5bd}#B{color:#ffb76a}p{font-variant-numeric:tabular-nums}b{color:#59e5bd}
</style>
<header><div><small>MPSU / ESP32 &nbsp; · &nbsp; SIMULINK SPWM</small><h1>Два канала ШИМ</h1></div><span id="state">Подключение…</span></header>
<main>
<strong>Выходы модели Simulink</strong>
<p id="model">Ожидание данных…</p>
<small>Снимок расчёта каждые ~350 мс. Только dA управляет GPIO26. GPIO25 служит для сравнения.</small>
</main>
<main>
<nav><button id="pause">Пауза</button><select id="span"><option value="25000">25 мс</option><option value="5000">5 мс</option><option value="1000">1 мс</option><option value="500">500 мкс</option></select><button id="csv">Скачать CSV</button></nav>
<p id="A">GPIO25</p><p id="B">GPIO26</p>
<canvas id="plot"></canvas>
<input aria-label="Положение окна" id="shift" type="range" min="0" value="0" max="0">
<small>Время от первого фронта, мкс. Показаны участки между зарегистрированными фронтами. Статистика за весь снимок.</small>
</main>
<form id="settings"><nav><strong>Задание генератора</strong><select id="c"><option value="500">500 Гц</option><option value="5000">5 кГц</option></select></nav>
<section>
<label>GPIO25 · код <b id="dv"></b><input id="d" type="range" min="13" max="242" value="128"></label>
<label>GPIO26 · модуляция <b id="mv"></b><input id="m" type="range" min="0" max="90" value="60"></label>
<label>GPIO26 · частота <b id="fv"></b><input id="f" type="range" min="1" max="50" value="50"></label>
</section><nav><button type="submit">Применить</button><small id="actual"></small></nav></form>
<footer>Только для проверки от USB. Пауза останавливает график. Генерация продолжается. Внутреннее считывание GPIO, без измерения напряжения.</footer>
<script>
const $=id=>document.getElementById(id);
let live=true,first=true,count=0,channels=[],busy=false;
function labels(){
 $('dv').textContent=$('d').value+' / 255';$('mv').textContent=($('m').value/100).toFixed(2);$('fv').textContent=$('f').value+' Гц';
}
$('settings').oninput=labels;labels();
function stats(a){
 let t,last,h=[],p=[],bad=0;
 for(let [x,y] of a){
  if(last===y)bad++;
  if(y){if(t!==undefined)p.push(x-t);t=x}
  else if(t!==undefined)h.push(x-t);
  last=y;
 }
 if(!p.length||!h.length)return 'недостаточно фронтов';
 let mean=p.reduce((x,y)=>x+y,0)/p.length;
 return (1e6/mean).toFixed(1)+' Гц · T '+mean.toFixed(1)+' мкс · высокий '+Math.min(...h).toFixed(1)+'–'+Math.max(...h).toFixed(1)+' мкс'+(bad||Math.max(...p)>1.3*mean?' · проверьте пропуски':'');
}
function draw(){
 if(!channels.length)return;
 const cv=$('plot'),w=cv.clientWidth,H=cv.clientHeight,r=devicePixelRatio,g=cv.getContext('2d');
 cv.width=w*r;cv.height=H*r;g.scale(r,r);g.font='12px monospace';
 const len=+$('span').value;$('shift').max=25000-len;
 const start=+$('shift').value,X=t=>32+(w-66)*(t-start)/len;
 for(let i=0,N=w<600?4:10;i<=N;i++){
  let t=start+len*i/N,x=X(t);
  g.fillStyle='#293b4e';g.fillRect(x,0,1,H-26);g.fillStyle='#a1b7cc';g.fillText(t.toFixed(),x-14,H-5);
 }
 channels.forEach((a,j)=>{
  const id=j?'B':'A',Y=s=>14+j*(H-26)/2+(1-s)*(H-76)/2;
  $(id).textContent='GPIO'+(25+j)+' · '+stats(a);
  g.strokeStyle=g.fillStyle=j?'#ffb76a':'#59e5bd';g.lineWidth=1.6;
  g.fillText('1',5,Y(1));g.fillText('0',5,Y(0));
  g.save();g.beginPath();g.rect(32,0,w-66,H);g.clip();g.beginPath();
  a.forEach(([t,y],i)=>{if(!i)g.moveTo(X(t),Y(1-y));else g.lineTo(X(t),Y(a[i-1][1]));g.lineTo(X(t),Y(y))});
  g.stroke();g.restore();
 });
}
$('span').onchange=$('shift').oninput=window.onresize=draw;
$('pause').onclick=()=>{live=!live;$('pause').textContent=live?'Пауза':'Продолжить'};
$('csv').onclick=()=>{
 let a=document.createElement('a');a.download='gpio-'+count+'.csv';
 a.href=URL.createObjectURL(new Blob(['gpio,time_us,level\n'+channels.flatMap((v,j)=>v.map(([t,y])=>[25+j,t,y].join(','))).join('\n')]));
 a.click();setTimeout(()=>URL.revokeObjectURL(a.href),2000);
};
$('settings').onsubmit=async e=>{
 e.preventDefault();const body=new URLSearchParams();
 for(let k of 'cdmf')body.set(k,$(k).value);
 try{const res=await fetch('/set',{method:'POST',headers:{'X-Probe':'1'},body});if(!res.ok)throw Error();$('actual').textContent='Применено'}catch{$('actual').textContent='Ошибка записи'}
};
async function poll(){
 if(!live||busy)return;busy=true;
 try{
  const [c,d,m,f,rate,model,...raw]=await (await fetch('/frame',{cache:'no-store',signal:AbortSignal.timeout(4000)})).json();
  if(!live)return;
  if(first){$('c').value=c;$('d').value=d;$('m').value=m;$('f').value=f;labels();first=false}
  $('actual').textContent=c+' Гц · '+d+'/255 · m = '+m/100+' · '+f+' Гц';
  $('model').textContent='Шаг '+model[0]+' · dA '+model[1].toFixed(3)+' · dB '+model[2].toFixed(3)+' · dC '+model[3].toFixed(3);
  let zero=Math.min(...raw.map(v=>v[0]??Infinity));
  channels=raw.map(v=>Array.from({length:v.length/2},(_,i)=>[(v[i*2]-zero)/rate,v[i*2+1]]));
  $('state').textContent=(rate===1?'Опрос GPIO':'MCPWM')+' · '+(++count);draw()
 }catch{$('state').textContent='Нет связи'}finally{busy=false}
}
setInterval(poll,350);poll();
</script></html>)HTML";
