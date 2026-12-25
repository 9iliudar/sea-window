'use strict';
const el=id=>document.getElementById(id),nav=document.querySelector('nav'),input=document.querySelector('input');
const groups=['螃蟹','鱼类','海洋哺乳动物','无脊椎动物','植物','绿藻'];
const all=groups.flatMap(k=>catalog.filter(a=>a.group===k));
let visible=all,now=0;
const pairs=[[0,30],[1,3],[2,20],[4,18],[4,29],[5,20],[6,8],[7,9],[8,7],[10,22],[11,15],[12,21],[13,29],[14,17],[16,23],[16,29],[19,20],[23,25],[24,28],[26,27]];
function show(id){
 const a=catalog[id]||catalog[0];now=a.id;
 for(const k of ['name','latin','zone','life','hint','artist'])el(k).textContent=a[k];
 el('group').textContent=a.group+'　/　'+String(all.indexOf(a)+1).padStart(2,'0')+' · '+all.length;
 el('alias').textContent=a.alias===a.name?'':a.alias;
 el('mark').src='marks/'+now+'.png';el('photo').src='photos/'+now+'.jpg';
 el('mark').alt='海窗中的'+a.name;el('photo').alt=a.latin;
 el('original').href=el('credit').href=a.original;el('credit').title=a.title;
 el('credit').textContent=[23,28].includes(now)?'植物图版':'参考照片';
 el('lic').href=a.licenseUrl;el('lic').textContent=a.license;el('ref').href=a.ref;
 const related=el('related');related.replaceChildren();
 for(const duo of pairs.filter(p=>p.includes(now))){
    const k=duo.find(i=>i!==now);
    const btn=document.createElement('button');btn.textContent='对照 · '+catalog[k].name+' →';
    btn.onclick=()=>{if(!visible.includes(catalog[k])){input.value='';list()}show(k)};related.append(btn);
 }
 for(const b of nav.querySelectorAll('button')){
    const active=Number(b.dataset.id)===now;
    b.setAttribute('aria-current',active);
    if(active)b.scrollIntoView({block:'nearest',inline:'nearest'});
 }
}
function list(){
 const q=input.value.trim().toLowerCase();
 visible=all.filter(a=>[a.name,a.alias,a.group,a.latin,a.zone].some(x=>x.toLowerCase().includes(q)));
 nav.replaceChildren();
 let group='';
 for(const a of visible){
    if(a.group!==group){
       group=a.group;const head=document.createElement('div');
       head.textContent=group+'  ·  '+visible.filter(b=>b.group===group).length;nav.append(head);
    }
    const img=new Image();img.src='marks/'+a.id+'.png';img.alt='';
    const b=document.createElement('button');b.dataset.id=a.id;b.onclick=()=>show(a.id);b.append(img,a.name);nav.append(b);
 }
 if(!visible.length)nav.textContent='没有匹配的生物';
 el('prev').disabled=el('next').disabled=visible.length<2;
}
function step(d){if(visible.length)show(visible[(visible.indexOf(catalog[now])+d+visible.length)%visible.length].id)}
el('prev').onclick=()=>step(-1);el('next').onclick=()=>step(1);
input.oninput=()=>{list();if(visible.length)show(visible.includes(catalog[now])?now:visible[0].id)};
document.onkeydown=e=>{if(e.target!==input && ['ArrowLeft','ArrowRight'].includes(e.key))step(e.key==='ArrowLeft'?-1:1)};
window.onhashchange=()=>{input.value='';list();show(Number(location.hash.slice(1)))};
window.onhashchange();
