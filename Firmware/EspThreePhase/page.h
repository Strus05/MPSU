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
#A{color:#59e5bd}#B{color:#ffb76a}#C{color:#a5b4ff}p{font-variant-numeric:tabular-nums}b{color:#59e5bd}
</style>
<header><div><small>MPSU / ESP32 &nbsp; · &nbsp; SIMULINK SPWM</small><h1>Трёхфазная SPWM</h1></div><span id="state">Подключение…</span></header>
<main>
<strong>Выходы модели Simulink</strong>
<p id="model">Ожидание данных…</p>
<small>Снимок расчёта каждые ~350 мс. A → GPIO25 · B → GPIO26 · C → GPIO27.</small>
</main>
<main>
<nav><button id="pause">Пауза</button><select id="span"><option value="25000">25 мс</option><option value="5000">5 мс</option><option value="1000">1 мс</option><option value="500">500 мкс</option></select><button id="csv">Скачать CSV</button></nav>
<p id="A">GPIO25</p><p id="B">GPIO26</p><p id="C">GPIO27</p>
<select id="kind"><option value="bits">Импульсы</option><option value="duty">Заполнение по фронтам</option></select>
<canvas id="plot"></canvas><small id="phase"></small>
<input aria-label="Положение окна" id="shift" type="range" min="0" value="0" max="0">
<small>Время от первого фронта, мкс. Показаны участки между зарегистрированными фронтами. Статистика за весь снимок.</small>
</main>
<form id="settings"><nav><strong>Задание генератора</strong><label>Частота ШИМ <select id="c"></select></label></nav>
<section>
<label>Модуляция <b id="mv"></b><input id="m" type="range" min="0" max="90" value="60"></label>
<label>Частота синусоиды <b id="fv"></b><input id="f" type="range" min="1" max="50" value="50"></label>
</section><nav><button type="submit">Применить</button><small id="actual"></small></nav></form>
<footer>Только для проверки от USB. Пауза останавливает график. Генерация продолжается. Внутреннее считывание GPIO, без измерения напряжения.</footer>
<script>
const $=id=>document.getElementById(id);
for(let hz=500;hz<=10000;hz+=500){
 const label=hz<1000?'500 Гц':(hz/1000).toLocaleString('ru-RU')+' кГц';
 $('c').add(new Option(label,hz,false,hz===5000));
}
let live=true,first=true,count=0,channels=[],busy=false;
function labels(){
 $('mv').textContent=($('m').value/100).toFixed(2);$('fv').textContent=$('f').value+' Гц';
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
function duties(a,period){
 const values=[];
 for(let i=2;i<a.length;i++){
  const [t,r]=a[i-2],[u,f]=a[i-1],[v,z]=a[i];
  if(r&&!f&&z&&u>t&&v>u&&Math.abs(v-t-period)<period*.15)
    values.push([t,(u-t)/(v-t)]);
 }
 return values;
}
let measuredPeriod=200;
// Least squares fit of offset + cosine + sine to the captured widths.
// Center the two basis vectors to eliminate the unknown DC offset.
function phaseOf(a,f){
 const v=duties(a,measuredPeriod);
 if(v.length<10 || (v.at(-1)[0]-v[0][0])*f<1e6)return null;
 let c=0,s=0,y=0,cc=0,ss=0,cs=0,cy=0,sy=0;
 for(const [t,d] of v){
  const angle=t*f*2*Math.PI/1e6,u=Math.cos(angle),w=Math.sin(angle);
  c+=u;s+=w;y+=d;cc+=u*u;ss+=w*w;cs+=u*w;cy+=u*d;sy+=w*d;
 }
 const n=v.length;
 cc-=c*c/n;ss-=s*s/n;cs-=c*s/n;cy-=c*y/n;sy-=s*y/n;
 const det=cc*ss-cs*cs;
 if(det<1e-6)return null;
 const x=(ss*cy-cs*sy)/det,z=(cc*sy-cs*cy)/det;
 return Math.hypot(x,z)<0.02?null:Math.atan2(x,z)*180/Math.PI;
}
function phaseText(arr,f){
 const p=arr.map(a=>phaseOf(a,f));
 if(p.some(x=>x===null))return 'Оценка фаз доступна при достаточной амплитуде и полном периоде в снимке. Попробуйте 50 Гц и m = 0,6.';
 const diff=(a,b)=>((a-b+540)%360-180).toFixed(1);
 return 'Основная гармоника заполнения · B − A ≈ '+diff(p[1],p[0])+'° · C − A ≈ '+diff(p[2],p[0])+'°';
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
  const id='ABC'[j],Y=s=>14+j*(H-26)/3+(1-s)*((H-26)/3-23);
  $(id).textContent=id+' · GPIO'+(25+j)+' · '+stats(a);
  g.strokeStyle=g.fillStyle=['#59e5bd','#ffb76a','#a5b4ff'][j];g.lineWidth=1.6;
  if($('kind').value==='duty'){
   const y=v=>14+(1-v)*(H-55);
   g.save();g.beginPath();g.rect(32,0,w-66,H);g.clip();g.beginPath();
   let prev=-Infinity;
   for(const [t,v] of duties(a,measuredPeriod)){
    if(t-prev>1.5*measuredPeriod)g.moveTo(X(t),y(v));else g.lineTo(X(t),y(v));
    g.fillRect(X(t)-1,y(v)-1,2,2);prev=t;
   }
   g.stroke();g.restore();
   if(!j)for(let v of [0,.5,1])g.fillText(v,2,y(v)+4);
   return;
  }
  g.fillText('1',5,Y(1));g.fillText('0',5,Y(0));
  g.save();g.beginPath();g.rect(32,0,w-66,H);g.clip();g.beginPath();
  a.forEach(([t,y],i)=>{if(!i)g.moveTo(X(t),Y(1-y));else g.lineTo(X(t),Y(a[i-1][1]));g.lineTo(X(t),Y(y))});
  g.stroke();g.restore();
 });
}
$('kind').onchange=$('span').onchange=$('shift').oninput=window.onresize=draw;
$('pause').onclick=()=>{live=!live;$('pause').textContent=live?'Пауза':'Продолжить'};
$('csv').onclick=()=>{
 let a=document.createElement('a');a.download='gpio-'+count+'.csv';
 a.href=URL.createObjectURL(new Blob(['gpio,time_us,level\n'+channels.flatMap((v,j)=>v.map(([t,y])=>[25+j,t,y].join(','))).join('\n')]));
 a.click();setTimeout(()=>URL.revokeObjectURL(a.href),2000);
};
$('settings').onsubmit=async e=>{
 e.preventDefault();const body=new URLSearchParams();
 for(let k of 'cmf')body.set(k,$(k).value);
 try{const res=await fetch('/set',{method:'POST',headers:{'X-Probe':'1'},body});if(!res.ok)throw Error();$('actual').textContent='Применено'}catch{$('actual').textContent='Ошибка записи'}
};
async function poll(){
 if(!live||busy)return;busy=true;
 try{
  const [c,m,f,rate,model,...raw]=await (await fetch('/frame',{cache:'no-store',signal:AbortSignal.timeout(4000)})).json();
  if(!live)return;
  if(first){$('c').value=c;$('m').value=m;$('f').value=f;labels();first=false}
  $('actual').textContent=c+' Гц · m = '+m/100+' · '+f+' Гц';
  $('model').textContent='Шаг '+model[0]+' · dA '+model[1].toFixed(3)+' · dB '+model[2].toFixed(3)+' · dC '+model[3].toFixed(3);
  measuredPeriod=1e6/c;
  let zero=Math.min(...raw.map(v=>v[0]??Infinity));
  channels=raw.map(v=>Array.from({length:v.length/2},(_,i)=>[(v[i*2]-zero)/rate,v[i*2+1]]));
  $('phase').textContent=phaseText(channels,f);
  $('state').textContent=(rate===1?'Опрос GPIO':'MCPWM')+' · '+(++count);draw()
 }catch{$('state').textContent='Нет связи'}finally{busy=false}
}
setInterval(poll,350);poll();
</script></html>)HTML";
