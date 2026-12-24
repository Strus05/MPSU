const vm=require('vm'),assert=require('assert');
const js=require('fs').readFileSync(__dirname+'/EspThreePhase/page.h','utf8').split('<script>')[1].split('</script>')[0];
const nodes={},g=new Proxy({},{get:()=>()=>{}});
const frame=(m,c)=>[c,m,50,80,[123,.5,.24,.76],...[0,1,2].map(j=>{
 const a=[];
 for(let t=0;t<25000;t+=1e6/c){
  const d=Math.round(255*(.5+m/200*Math.sin(2*Math.PI*(Math.floor(t/1000)/20-j/3))));
  a.push(t*80,1,(t+d/256*1e6/c)*80,0)
 }
 return a
})];
let packet=frame(60,5000);
const options=[];
const ctx={Option:function(label,value){this.value=value},document:{getElementById:id=>nodes[id]??={value:0,add:option=>options.push(option.value),getContext:()=>g}},devicePixelRatio:1,window:{},setInterval(){},AbortSignal,fetch:async()=>({json:async()=>packet})};
(async()=>{
 await vm.runInNewContext(js,ctx);
 for(const id of 'ABC')assert(nodes[id].textContent.includes('5000.0 Гц'));
 nodes.kind.value='duty';nodes.span.value=25000;ctx.draw();
 console.log(nodes.phase.textContent);
 const angles=nodes.phase.textContent.match(/-?\d+\.\d+/g).map(Number);
 assert(Math.abs(angles[0]+120)<2 && Math.abs(angles[1]-120)<2);
 packet=frame(0,500);await ctx.poll();
 assert(!nodes.phase.textContent.includes('°'));
 for(const id of 'ABC')assert(nodes[id].textContent.includes('500.0 Гц'));
 assert.strictEqual(options.length,20);
 for(let hz=500;hz<=10000;hz+=500){
  assert(options.includes(hz));
  packet=frame(60,hz);
  await ctx.poll();
  for(const id of 'ABC')assert(nodes[id].textContent.includes(hz+'.0 Гц'));
 }
 console.log('PASS: 20 PWM frequencies');
})();
