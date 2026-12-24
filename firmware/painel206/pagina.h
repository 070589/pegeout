#pragma once
#include <pgmspace.h>

// Mesmas telas do video: Painel, Consumo, Trip e Alertas, no formato de barra do 206.
const char PAGINA[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Painel 206</title>
<style>
:root{--fundo:#ff7a00;--tinta:#4a0d00}
.noite{--fundo:#0b0b14;--tinta:#ff5a1f}
*{box-sizing:border-box}
body{margin:0;background:#111;color:#ccc;font-family:Arial,sans-serif;min-height:100vh;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:14px}
#lcd{position:relative;width:min(98vw,300vh);aspect-ratio:3.3;background:var(--fundo);color:var(--tinta);border-radius:22%/50%;overflow:hidden;font-size:min(2.1vw,6.4vh);display:flex;flex-direction:column;align-items:center;cursor:pointer;user-select:none}
#topo{width:74%;text-align:center;padding:.5em 0 .3em;border-bottom:1px solid;font-weight:bold}
#topo small{display:block;font-weight:normal;font-size:.75em}
#meio{flex:1;width:88%;display:flex;align-items:center;justify-content:space-evenly;text-align:center}
#pe{width:74%;display:flex;justify-content:space-between;border-top:1px solid;padding:.3em 2em .6em;font-size:.85em}
.v{font-size:3em;font-weight:bold;line-height:1.05;font-variant-numeric:tabular-nums}
.v.g{font-size:4.4em;font-style:italic}
.r{font-size:.75em}
.barra{height:.6em;width:13em;border:1px solid;margin-top:.3em}.barra i{display:block;height:100%;background:var(--tinta)}
#meio.lista{display:block;width:70%;overflow:hidden}.lista div{border:1px solid;border-radius:.3em;padding:.35em 1em;margin:.35em}
#aviso{position:absolute;inset:0;background:var(--fundo);display:none;align-items:center;justify-content:center;font-size:1.8em;font-weight:bold;text-align:center;padding:0 12%}
.troca{animation:p .25s 4 alternate}@keyframes p{to{opacity:.35}}
button,a{background:none;border:1px solid #666;color:#ccc;border-radius:6px;padding:8px 12px;font-size:14px;text-decoration:none}
</style></head><body>
<div id="lcd"><div id="topo"></div><div id="meio"></div><div id="pe"></div><div id="aviso"></div></div>
<div><button id="demo">Demonstração</button> <a href="/captura">Captura VAN</a></div>
<script>
const RPM_TROCA=2000,TELAS=['PAINEL','CONSUMO','TRIP','ALERTAS'];
const PORTAS=[[128,'PORTA DIANTEIRA DIREITA ABERTA'],[64,'PORTA DIANTEIRA ESQUERDA ABERTA'],[32,'PORTA TRASEIRA DIREITA ABERTA'],[16,'PORTA TRASEIRA ESQUERDA ABERTA'],[8,'PORTA-MALAS ABERTO']];
const $=i=>document.getElementById(i);
let tela=0,cliques=null,vistos=new Set(),fim=0,d=null;
const n=(v,c=0)=>v==null?'–':v.toLocaleString('pt-BR',{minimumFractionDigits:c,maximumFractionDigits:c});
const bloco=(r,v,u)=>`<div><div class="r">${r}</div><div class="v">${v}</div><div class="r">${u}</div></div>`;
const barra=(v,m)=>`<div class="barra"><i style="width:${Math.min(100,(v||0)/m*100)}%"></i></div>`;
const hora=()=>new Date().toLocaleTimeString('pt-BR',{hour:'2-digit',minute:'2-digit'});
function alertas(){return d.alertas.concat(PORTAS.filter(p=>d.portas&p[0]).map(p=>p[1]))}
function desenha(){
  const a=alertas();
  $('lcd').className=d.noite?'noite':'';
  $('topo').innerHTML=TELAS[tela]+`<small>${d.demo?'DEMO':d.van?'VAN OK':'SEM VAN'} | ${n(d.ext)} °C | ${hora()}</small>`;
  $('pe').innerHTML=`<span>Água ${n(d.agua)} °C</span><span>${n(d.km)} km</span><span>Comb. ${n(d.comb)} %</span>`;
  const m=$('meio');m.className=tela==3?'lista':'';
  if(tela==0)m.innerHTML=`<div><div class="r">KM/H</div><div class="v g">${d.vel==null?'–':String(d.vel).padStart(3,'0')}</div>${barra(d.vel,200)}</div>
    <div class="${d.rpm>=RPM_TROCA?'troca':''}"><div class="r">RPM</div><div class="v g">${d.rpm==null?'–':String(d.rpm).padStart(4,'0')}</div>${barra(d.rpm,7000)}</div>`;
  if(tela==1)m.innerHTML=bloco('INSTANTÂNEO',n(d.inst,1),'km/L')+bloco('MÉDIA',n(d.t1media,1),'km/L')+bloco('VEL. MÉDIA',n(d.t1vel),'km/h');
  if(tela==2)m.innerHTML=bloco('DISTÂNCIA',n(d.t1dist),'km')+bloco('VEL. MÉDIA',n(d.t1vel),'km/h')+bloco('CONSUMO',n(d.t1media,1),'km/L')+bloco('AUTONOMIA',n(d.aut),'km');
  if(tela==3)m.innerHTML=a.length?a.slice(0,3).map(t=>`<div>${t}</div>`).join('')+(a.length>3?`<div>+${a.length-3}</div>`:''):'<div>SEM ALERTAS</div>';
  vistos=new Set([...vistos].filter(t=>a.includes(t)));
  const novo=Date.now()>=fim&&a.find(t=>!vistos.has(t));  // um aviso por vez
  if(novo){vistos.add(novo);$('aviso').textContent=novo;fim=Date.now()+4000}
  $('aviso').style.display=Date.now()<fim?'flex':'none';
}
function proxima(){tela=(tela+1)%TELAS.length;if(d)desenha()}
async function busca(){
  try{
    d=await(await fetch('/dados',{signal:AbortSignal.timeout(2000)})).json();
    if(cliques!=null&&d.cliques>cliques)proxima();
    cliques=d.cliques;desenha();
  }catch(e){$('topo').innerHTML='SEM CONEXÃO<small>verifique o Wi-Fi Painel206</small>'}
  setTimeout(busca,200);
}
$('lcd').onclick=proxima;
$('demo').onclick=()=>fetch('/demo',{method:'POST'});
busca();
</script></body></html>)HTML";
