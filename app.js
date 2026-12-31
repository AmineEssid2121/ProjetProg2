const $=s=>document.querySelector(s)
const panel=$('#panel'),dialog=$('#dialog'),popup=$('#popup')
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]))
const paths={
 map:'M3 6l6-3 6 3 6-3v15l-6 3-6-3-6 3z M9 3v15 M15 6v15',
 z:'M3 7l9-5 9 5-9 5z M3 12l9 5 9-5 M3 17l9 5 9-5',
 c:'M3 6h18 M9 6V3h6v3 M5 6l1 15h12l1-15 M10 10v7 M14 10v7',
 t:'M2 17V5h13v12H8 M15 9h4l3 4v4h-2 M15 17h1 M8 18a2 2 0 1 0-4 0 2 2 0 0 0 4 0 M20 18a2 2 0 1 0-4 0 2 2 0 0 0 4 0',
 h:'M3 4v6h6 M3 10a9 9 0 1 1 1 7 M12 7v5l3 2',
 stats:'M3 3v18h18 M8 16v-5 M13 16V5 M18 16V8',
 plus:'M5 12h14 M12 5v14',minus:'M5 12h14',close:'M6 6l12 12 M6 18L18 6',down:'M6 9l6 6 6-6',
 alert:'M10 4L2 18q-1 3 2 3h16q3 0 2-3L14 4q-2-3-4 0 M12 9v5 M12 17v.2',
 bell:'M4 17h16l-2-4V9a6 6 0 0 0-12 0v4z M10 20q2 3 4 0 M12 2v1',
 centre:'M12 1v4 M12 19v4 M1 12h4 M19 12h4 M4 12a8 8 0 1 0 16 0 8 8 0 0 0-16 0 M11 12a1 1 0 1 0 2 0 1 1 0 0 0-2 0',
 back:'M20 12H4 M11 5l-7 7 7 7',go:'M9 6l6 6-6 6',edit:'M4 16L17 3l4 4-13 13-5 1z M14 6l4 4',
 check:'M4 12l5 5L20 6',pause:'M8 5v14 M16 5v14',play:'M6 4l13 8-13 8z',
 info:'M2 12a10 10 0 1 0 20 0 10 10 0 0 0-20 0 M12 11v6 M12 7v.2',
 pin:'M12 22S4 15 4 10a8 8 0 1 1 16 0c0 5-8 12-8 12z M9 10a3 3 0 1 0 6 0 3 3 0 0 0-6 0',
 exit:'M10 4H4v16h6 M9 12h12 M16 7l5 5-5 5'
}
function icon(name){return '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.85" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="'+paths[name]+'"/></svg>'}
const btn=(action,i='',txt='',cls='',title='')=>'<button type="button" data-act="'+action+'" class="'+cls+'" '+(title?'title="'+title+'" aria-label="'+title+'"':'')+'>'+(i?icon(i):'')+txt+'</button>'
const ico=(k,col='#008564')=>'<span class="ico" style="color:'+col+';background:'+col+'15">'+icon(k)+'</span>'
const meter=(n,col='#009971')=>'<div class="track"><div style="width:'+clamp(n,0,100)+'%;background:'+col+'"></div></div>'
const L=v=>Number(v.toFixed(2)).toLocaleString('fr-FR')+' L'
const names={map:'Carte',z:'Zones',c:'Conteneurs',t:'Camions',h:'Historique',stats:'Bilan'}
const singular={z:'Zone',t:'Camion',c:'Conteneur'}
const team=['Amine Essid','Ayoub Daoud','Mariem Sidaoui']
const blank=()=>({z:[],c:[],t:[],h:[]})
let real=blank(),data=real,demo=false,view='map',selection=null,candidate=null,filter='',query='',stat='z'
let placing='',draft=null,editing=false,saving=false,notification,revision=0
const localFile=location.protocol==='file:',key=location.hash.slice(1)
const percent=c=>c.max>0?Math.round(100*c.v/c.max):0
const isAlert=c=>c.v>=c.lim||c.v>=c.max
const colorBin=c=>!c.ok?'#5c708a':c.v>=c.max?'#e14439':isAlert(c)?'#e77a1a':'#009873'
const alerts=()=>data.c.filter(isAlert).sort((a,b)=>b.v/b.max-a.v/a.max||a.id-b.id)
const find=(k,id)=>data[k].find(x=>x.id===id)
const zoneName=id=>find('z',id)?.name||'Zone '+id
const label=o=>o.name||'#'+o.id
function example(){
    let d=blank()
    d.z=[['La Médina',-120,-96],['Les Berges',294,-240],['Belvédère',-285,315],['Centre-ville',152,211]]
        .map(([name,x,y],i)=>({name,id:i+1,p:{x,y},desc:'Quartier de démonstration'}))
    d.c=[['Rue de la Kasbah',1,100,-250,-199],['Quai du Lac',2,94,223,-98],
        ['Avenue de la Liberté',3,87,-290,149],['Place Pasteur',3,57,-25,230],
        ['Rue de Marseille',4,26,120,323],['Boulevard du Lac',2,61,102,-323],
        ['Marché central',4,49,323,149],['Bab Souika',1,34,-445,25],
        ['Rue du Pacha',1,58,-25,-49],['Parc municipal',3,43,-421,238],
        ['Avenue de Paris',4,36,118,25],['Port de plaisance',2,18,330,-149]]
        .map(([name,zone,n,x,y],i)=>({name,zone,id:101+i,max:1000,v:n*10,lim:800,ok:true,p:{x,y}}))
    d.t=[[1,-379,-174],[2,396,-62],[3,-198,133],[4,198,279]].map(([zone,x,y],i)=>({
        id:i+1,zone,name:(163+i)+' TN '+(2450+i*137),v:[680,1220,370,550][i],max:4000,rot:0,ok:true,p:{x,y}
    }))
    return d
}
let sandbox=example()
function autoPosition(k,o,i){
    if(k==='z'){
        const a=i*2.4,r=140+60*Math.sqrt(i)
        return snap({x:Math.cos(a)*r,y:Math.sin(a)*r},k)
    }
    const p=find('z',o.zone)?.p||{x:0,y:0}
    let best,score=-1
    for(let j=0;j<35;j++){
        const a=i*3.6+j*2.4,r=50+j*5
        const q=snap({x:p.x+r*Math.cos(a),y:p.y+r*Math.sin(a)},k)
        const d=Math.min(86,...data[k].filter(u=>u.p&&u!==o).map(u=>dist(proj(u.p),proj(q))))-j
        if(d>score){best=q;score=d}
    }
    return best
}
function prepare(){
    fleet.clear()
    for(const k of ['z','c','t'])data[k].forEach((o,i)=>{if(!o.p)o.p=autoPosition(k,o,i)})
    for(const t of data.t)parkTruck(t)
}
const cp=new TextDecoder('windows-1252')
const chars=cp.decode(Uint8Array.from({length:256},(_,i)=>i))
function encode(s){
    const bytes=new Uint8Array(s.length)
    for(let i=0;i<s.length;i++){
        let n=chars.indexOf(s[i])
        if(n<0)throw Error('Utilisez des caractères compatibles avec Windows-1252.')
        bytes[i]=n
    }
    return bytes
}
async function request(cmd){
    const r=await fetch('/api',{method:'POST',headers:{'X-Collecte':key},body:encode(cmd)})
    const s=cp.decode(await r.arrayBuffer())
    if(!r.ok)throw Error(s||'Enregistrement impossible.')
    const d=blank()
    for(const line of s.trimEnd().split('\n')){
        const [k,n,...a]=line.split('\t'),id=+n
        if(k==='r')revision=id
        if(k==='z')d.z.push({id,name:a[0],desc:a[1]})
        if(k==='h')d.h.push({id,bin:+a[0],truck:+a[1],zone:+a[2],v:+a[3],date:a[4]})
        if(k==='c'||k==='t')d[k].push({id,name:a[0],zone:+a[1],max:+a[2],v:+a[3],ok:a[4]==='1',[k==='c'?'lim':'rot']:+a[5]})
        if(k==='p'){
            let o=d[a[0]]?.find(e=>e.id===id)
            if(o)o.p={x:+a[1],y:+a[2]}
        }
    }
    return d
}
async function change(op,k,o){
    if(saving)throw Error('Sauvegarde en cours.')
    saving=true
    try{
        if(!demo&&!localFile){
            const fields=[revision,op,k,o.id]
            if(op==='add'||op==='edit'){
                fields.push(o.p.x,o.p.y,o.name)
                if(k==='z')fields.push(o.desc)
                else fields.push(o.zone,o.max,o.v,+o.ok,o.lim??0)
            }
            if(op==='collect')fields.push(o.truck)
            const old=data
            data=real=await request(fields.join('\n'))
            for(const kind of ['z','t','c'])for(const entry of data[kind])
                entry.p??=old[kind].find(e=>e.id===entry.id)?.p
            for(const kind of ['z','t','c'])data[kind].forEach((v,i)=>{v.p??=autoPosition(kind,v,i)})
        }else{
            let d=structuredClone(data),item=d[k].find(a=>a.id===o.id)
            if(op==='add')d[k].push(o)
            if(op==='edit')Object.assign(item,o)
            if(op==='delete'){
                d[k]=d[k].filter(x=>x.id!==o.id)
                if(k==='z')for(let j of ['c','t'])d[j]=d[j].filter(x=>x.zone!==o.id)
            }
            if(op==='unload'){item.v=0;item.ok=true;item.rot++}
            if(op==='collect'){
                const t=d.t.find(t=>t.id===o.truck)
                if(!item.ok||!t.ok||item.v<=0||item.v>t.max-t.v)throw Error('Collecte impossible.')
                d.h.push({id:1+Math.max(0,...d.h.map(x=>x.id)),truck:t.id,bin:item.id,v:item.v,zone:item.zone,date:new Date().toLocaleString('fr-FR')})
                t.v+=item.v;item.v=0
            }
            if(demo)sandbox=d
            else{localStorage.setItem('collecte-plan-v1',JSON.stringify(d));real=d}
            data=d
        }
        fleet.forEach((_,id)=>{if(!find('t',id))fleet.delete(id)})
        if(k==='t'&&op!=='delete')parkTruck(find('t',o.id))
    }finally{saving=false}
}
function notify(title,desc='',warning=false){
    clearTimeout(notification)
    const t=$('#toast'),color=warning?'#d95927':'#00856b'
    t.style.setProperty('--accent',color)
    t.innerHTML=ico(warning?'alert':'check',color)+'<div><b>'+esc(title)+'</b><small>'+esc(desc)+'</small></div>'+btn('dismiss','close','','','Fermer')
    t.getAnimations().forEach(a=>{a.cancel();a.play()})
    notification=setTimeout(()=>t.replaceChildren(),warning?5200:3200)
}
function notifyAlert(c){
    notify((c.v>=c.max?'Conteneur saturé':'Seuil atteint')+' · C'+c.id,c.name+' · '+percent(c)+' % · '+zoneName(c.zone),true)
}
function row(k,o){
    let c=k==='c',t=k==='t'
    let color=c?colorBin(o):t?(o.ok?'#04836c':'#5c708a'):zoneColors[data.z.indexOf(o)%zoneColors.length]
    let note=c?'C'+o.id+' · '+zoneName(o.zone)+(o.ok?'':' · En panne'):t?'T'+String(o.id).padStart(2,'0')+' · '+(o.ok?L(o.max-o.v)+' libres':'Indisponible'):data.c.filter(c=>c.zone===o.id).length+' conteneurs'
    return btn('select:'+k+':'+o.id,'',ico(k,color)+'<span class="text"><b>'+esc(label(o))+'</b><small>'+esc(note)+'</small>'+(c?meter(percent(o),color):'')+'</span>'+(c?'<span class="pct" style="color:'+color+'">'+percent(o)+' %</span>':icon('go')),'row '+(c?'alertRow':''))
}
const empty=s=>'<div class="empty">'+icon('info')+s+'</div>'
const section=(s,right='')=>'<div class="between section"><h3>'+s+'</h3>'+right+'</div>'
const count=n=>'<span class="count">'+n+'</span>'
function overview(){
    const a=alerts(),libres=data.t.filter(t=>t.ok&&t.v<t.max).length
    const metric=(k,i,name,n,cl='')=>btn('nav:'+k,'','<span class="flex">'+icon(i)+name+'</span><strong>'+n+'</strong>','metric '+cl)
    return '<div class="between"><h2>Vue d’ensemble</h2><span class="tag">'+data.z.length+(data.z.length===1?' zone':' zones')+'</span></div><div class="metrics">'+
        metric('c','c','Conteneurs',data.c.length)+metric('alerts','alert','Alertes',a.length,a.length?'warn':'')+
        metric('t','t','Disponibles',libres+' <em>/ '+data.t.length+'</em>')+metric('h','h','Collectes',data.h.length)+'</div>'+
        section('À collecter',btn('nav:alerts','','Tout voir '+icon('go'),'link'))+
        (a.length?a.slice(0,3).map(c=>row('c',c)).join(''):data.z.length?empty('Aucun seuil d’alerte atteint.'):'<div class="box"><h3>Votre première zone</h3><p>Choisissez son centre sur la carte, puis placez vos conteneurs et vos camions.</p>'+btn('add:z','plus','Créer une zone','primary block spacer')+'</div>')+
        section('Flotte',btn('nav:t','','Voir la flotte '+icon('go'),'link'))+
        (data.t.slice(0,4).map(t=>row('t',t)).join('')||empty('Aucun camion enregistré.'))+
        '<div class="foot">ENIT · 1A Télécommunications<br>'+team.join(' · ')+'</div>'
}
function details(k,o){
    const pair=(s,v)=>'<div class="detail"><span>'+s+'</span><b>'+esc(v)+'</b></div>'
    let s=btn('back','back','Retour','back')+'<div class="flex">'+ico(k)+'<div><small>'+singular[k]+' · '+o.id+'</small><h2 class="detailTitle">'+esc(o.name)+'</h2></div></div>'
    if(k==='z'){
        s+='<div class="box">'+esc(o.desc)+'</div>'
    }else{
        const color=k==='c'?colorBin(o):'#008564'
        s+='<div class="box"><div class="between"><b>Remplissage</b><b style="color:'+color+'">'+percent(o)+' %</b></div>'+meter(percent(o),color)+
            pair('Volume',L(o.v)+' / '+L(o.max))+pair('Zone',zoneName(o.zone))+
            (k==='c'?pair('Seuil',L(o.lim))+pair('État',!o.ok?'En panne':o.v>=o.max?'Saturé':isAlert(o)?'En alerte':'Actif'):pair('Rotations',o.rot)+pair('État',o.ok?'Disponible':'Indisponible'))+'</div>'
    }
    if(k==='c'){
        let choices=data.t.filter(t=>t.ok&&o.v<=t.max-t.v)
        choices.sort((a,b)=>lengthOf(route(position(a),o.p))-lengthOf(route(position(b),o.p)))
        if(!o.ok||!o.v||!choices.length)s+='<div class="subtle">'+(!o.ok?'Conteneur en panne.':!o.v?'Conteneur vide.':'Aucun camion disponible avec une capacité suffisante.')+'</div>'
        else{
            if(!choices.some(t=>t.id===candidate))candidate=choices[0].id
            s+='<label>Camion de collecte<select id="truck">'+choices.map(t=>'<option value="'+t.id+'" '+(t.id===candidate?'selected':'')+'>T'+t.id+' · '+esc(t.name)+' · '+L(t.max-t.v)+' libres</option>').join('')+'</select></label>'+btn('dispatch','t','Envoyer le camion','primary block spacer')
        }
    }
    if(k==='t'&&o.v>0)s+=btn('unload','t','Décharger le camion','primary block spacer')
    s+='<div class="actions">'+btn('edit','edit','Modifier','light')+btn('delete','c','','danger','Supprimer')+'</div>'
    if(k==='z')for(const j of ['c','t'])s+=section(names[j],btn('add:'+j,'plus','Ajouter','link'))+data[j].filter(e=>e.zone===o.id).map(e=>row(j,e)).join('')
    return s
}
function list(){
    let k=view==='alerts'?'c':view
    const norm=s=>s.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'')
    const items=(view==='alerts'?alerts():data[k]).filter(o=>(!filter||+(filter)===(k==='z'?o.id:o.zone))&&norm([o.id,o.name,o.desc,zoneName(o.zone),o.date,o.truck,o.bin].join(' ')).includes(norm(query)))
    if(k==='h')return items.sort((a,b)=>b.id-a.id).map(o=>'<div class="box"><div class="between"><b>Collecte '+o.id+'</b><span class="tag">'+L(o.v)+'</span></div><p>C'+o.bin+' → T'+o.truck+' · '+esc(zoneName(o.zone))+'</p><small>'+esc(o.date)+'</small></div>').join('')||empty('Aucune collecte.')
    if(k==='c')items.sort((a,b)=>b.v/b.max-a.v/a.max)
    return items.map(o=>row(k,o)).join('')||empty('Aucun résultat.')
}
function stats(){
    const total=a=>a.reduce((s,h)=>s+h.v,0)
    return '<h2>Statistiques</h2><div class="box"><small>Volume total collecté</small><h2>'+L(total(data.h))+'</h2></div><div class="switch">'+['z','t'].map(k=>btn('stat:'+k,k,names[k],k===stat?'on':'')).join('')+'</div>'+
        (data[stat].map(o=>{
            const hs=data.h.filter(h=>o.id===(stat==='t'?h.truck:h.zone))
            const a=stat==='z'?data.c.filter(c=>c.zone===o.id):[o]
            const max=a.reduce((s,c)=>s+c.max,0),n=max?Math.round(total(a)/max*100):0
            return '<div class="box"><h3>'+esc(o.name)+'</h3><p>'+L(total(hs))+' collectés</p><small>'+hs.length+(hs.length===1?' collecte':' collectes')+' · '+(stat==='t'?o.rot+(o.rot===1?' rotation':' rotations'):a.length+(a.length===1?' conteneur':' conteneurs'))+'</small>'+meter(n)+'<small>Remplissage actuel · '+n+' %</small></div>'
        }).join('')||empty('Aucune donnée.'))
}
function mission(){
    const c=find('c',session.bin),t=find('t',session.truck)
    return '<h2>Collecte en cours</h2><div class="mission"><div class="flex">'+ico('t','#b0f3c3')+'<div><b>T'+t.id+' · '+esc(t.name)+'</b><small id="phase">En route vers le conteneur</small></div></div><div class="live-truck">'+icon('t')+'</div><div class="track"><div id="progress"></div></div><b>'+L(c.v)+' à transférer</b></div><div class="box"><small>Destination · C'+c.id+'</small><h3>'+esc(c.name)+'</h3><p>'+esc(zoneName(c.zone))+'</p>'+meter(percent(c),colorBin(c))+'<small>'+L(c.v)+' / '+L(c.max)+'</small></div>'+btn('follow','centre','Suivre le camion','primary block spacer')+btn('cancel','','Annuler la mission','block spacer')
}
function controls(){
    $('#controls').innerHTML='<select id="zone" aria-label="Filtrer par zone"><option value="">Toutes les zones</option>'+data.z.map(z=>'<option value="'+z.id+'" '+(filter===String(z.id)?'selected':'')+'>'+esc(z.name)+'</option>').join('')+'</select>'+
        btn('layers','z','','','Afficher ou masquer les zones')+'<div class="flex">'+btn('pause',speed?'pause':'play','','',speed?'Pause':'Reprendre')+btn('speed','',(speed||1)+'×','','Vitesse de simulation')+'</div>'
    $('#zoom').innerHTML=btn('reset','centre','','','Recentrer')+'<div class="flex">'+btn('in','plus','','','Zoom avant')+btn('out','minus','','','Zoom arrière')+'</div>'
    $('#legend').innerHTML=[['#009873','Actif'],['#e77a1a','Alerte'],['#e14439','Saturé'],['#5c708a','En panne']].map(([c,n])=>'<span><i class="dot" style="color:'+c+'"></i>'+n+'</span>').join('')
    $('#hint').textContent=placing?'Cliquez sur la carte pour placer '+({z:'la zone',c:'le conteneur',t:'le camion'}[placing]):!speed?'Simulation en pause':''
}
function setSpeed(s){speed=s;controls();const truck=$('.live-truck svg');if(truck)truck.style.animationPlayState=s?'running':'paused'}
function render(){
    const a=alerts()
    $('#tools').innerHTML='<span class="live"><i class="dot"></i>Simulation</span>'+
        btn('mode','',demo?'Mode démo':'Mes données','mode '+(demo?'demo':''),'Changer de mode')+
        btn('bell','bell',a.length?'<i>'+a.length+'</i>':'','bell','Notifications')+btn('add','plus','Ajouter','primary','Ajouter')+btn('info','','ENIT','team','Équipe ENIT')
    $('#nav').innerHTML=Object.entries(names).map(([k,v])=>btn('nav:'+k,k,v,(view==='alerts'?'c':view)===k?'active':'')).join('')+
        btn('info','info','Équipe','last')+(localFile?'':btn('exit','exit','Quitter'))
    controls()
    panel.innerHTML=session?mission():selection?details(selection.k,find(selection.k,selection.id)):view==='map'?overview():view==='stats'?stats():
        '<div class="between"><h2>'+(view==='alerts'?'Alertes':names[view])+'</h2>'+(['z','c','t'].includes(view)?btn('add:'+view,'plus','','light','Ajouter'):'')+'</div><div class="search"><input id="search" placeholder="Rechercher…" aria-label="Rechercher" value="'+esc(query)+'"></div><div id="rows">'+list()+'</div>'
    panel.scrollTop=0
}
function select(k,id){
    if(session||saving)return
    const o=find(k,id)
    if(!o)return
    $('#toast').replaceChildren()
    if(filter && (k==='z'?id:o.zone)!==+filter)filter=''
    selection={k,id};candidate=null
    focusOn(k==='t'?position(o):o.p,k==='z'?1.32:1.62)
    render()
}

function modal(title,body){
    dialog.innerHTML='<div class="between"><h2>'+esc(title)+'</h2>'+btn('close','close','','','Fermer')+'</div>'+body
    if(!dialog.open)dialog.showModal()
}
function form(k,o=null){
    if(k!=='z'&&!data.z.length){notify('Ajoutez une zone en premier.','',true);return}
    editing=!!o
    const id=Math.max(0,...data[k].map(v=>v.id),...data.h.map(v=>v[{z:'zone',t:'truck',c:'bin'}[k]]))+1
    const zone=selection?.k==='z'?selection.id:filter!==''?+filter:data.z[0]?.id
    draft=o?{...o,k}:{k,id,name:'',desc:'',zone,ok:true,max:k==='c'?1000:4000,v:0,lim:800}
    showForm()
}
function field(n,title,v,len,type='text'){
    return '<label>'+title+'<input name="'+n+'" required type="'+type+'" maxlength="'+len+'" '+(n==='id'&&editing?'readonly ':'')+(type==='number'?'step="'+(n==='id'?'1" min="-2147483648" max="2147483647"':'any" min="0" max="1000000000"'):'')+' value="'+esc(v)+'"></label>'
}
function showForm(){
    const o=draft,k=o.k
    const n=(s,t)=>field(s,t,o[s],20,'number')
    modal((editing?'Modifier · ':'Ajouter · ')+singular[k],'<form id="editForm"><div class="grid">'+n('id','Identifiant')+
        field('name',{c:'Emplacement',t:'Matricule',z:'Nom de la zone'}[k],o.name,{c:99,t:19,z:49}[k])+'</div>'+
        (k==='z'?field('desc','Description',o.desc,99):
        '<label>Zone<select name="zone">'+data.z.map(z=>'<option value="'+z.id+'" '+(o.zone===z.id?'selected':'')+'>'+esc(z.name)+'</option>').join('')+'</select></label><div class="grid">'+
        n('max','Capacité (L)')+n('v','Occupation (L)')+(k==='c'?n('lim','Seuil d’alerte (L)'):'')+
        '<label>État<select name="ok"><option value="1">'+(k==='c'?'Actif':'Disponible')+'</option><option value="0" '+(!o.ok?'selected':'')+'>'+(k==='c'?'En panne':'Indisponible')+'</option></select></label></div>')+
        btn('place','pin',o.p?'Changer la position':'Choisir sur la carte','block light spacer')+
        '<small>'+(o.p?'Position sur le plan · '+o.p.x+' / '+o.p.y:'Sans sélection, la position est calculée automatiquement.')+'</small><div class="error"></div><button class="primary block">'+(editing?'Enregistrer':'Ajouter à la carte')+'</button></form>')
}
function readForm(){
    const fields=new FormData($('#editForm'))
    for(const [name,v] of fields)draft[name]=['name','desc'].includes(name)?v.trim():name==='ok'?v==='1':Number(v)
}
function setPoint(p){
    if(p)draft.p=p
    ghost=null;placing=''
    controls();showForm()
}
document.addEventListener('submit',async e=>{
    e.preventDefault()
    if(saving)return
    readForm()
    const {k,...o}=draft
    try{
        if(!o.name||k==='z'&&!o.desc)throw Error('Complétez les champs de texte.')
        if(!editing&&find(k,o.id))throw Error('Cet identifiant existe déjà.')
        if(!editing&&data.h.some(h=>h[{z:'zone',t:'truck',c:'bin'}[k]]===o.id))throw Error('Cet identifiant est déjà utilisé dans l’historique.')
        if(!Number.isInteger(o.id))throw Error('Identifiant entier requis.')
        if(k!=='z'&&(o.max<=0||o.v>o.max||k==='c'&&o.lim>o.max))
            throw Error('La capacité doit être positive et couvrir le volume et le seuil.')
        if(!o.p)o.p=autoPosition(k,o,data[k].length)
        if(data[k].some(e=>e.id!==o.id&&dist(e.p,o.p)<10))throw Error('Cet emplacement est occupé. Choisissez un autre point.')
        await change(editing?'edit':'add',k,o)
        dialog.close()
        selection=null;filter='';query='';view='map';showNames=true
        render();focusOn(o.p,1.38)
        newMarker={key:k+o.id,start:performance.now()}
        if(k==='c'&&isAlert(o))notifyAlert(o)
        else notify(singular[k]+(editing?' · Mise à jour':' · Ajout sur la carte'),o.name)
    }catch(err){$('#editForm .error').textContent=err.message}
})
function confirmAction(title,text,action,label,danger=false){
    modal(title,'<p>'+esc(text)+'</p><div class="actions">'+btn('close','','Annuler')+btn(action,'',label,danger?'danger':'primary')+'</div>')
}
async function finishMission(m){
    try{
        const c=find('c',m.bin)
        await change('collect','c',{id:c.id,truck:m.truck})
        parkTruck(find('t',m.truck),{x:m.pos.x,y:m.pos.y})
        session=null
        render();notify('Collecte terminée',L(c.v)+' transférés vers T'+m.truck+' · Historique mis à jour')
        resetView()
    }catch(err){
        session=null;render();notify('Collecte non enregistrée',err.message,true)
    }
}
function go(k){
    view=k;selection=null;candidate=null;query=''
    if(view==='map'){resetView();filter=''}
    render()
}
function switchMode(isDemo){
    demo=isDemo;data=demo?sandbox:real;filter='';prepare();go('map')
    if(demo)notify('Mode démo','Les opérations de cette simulation restent séparées de vos données.')
    else notify('Mes données',localFile?'Sauvegarde dans ce navigateur.':'Sauvegarde dans les fichiers du projet.')
}
document.addEventListener('input',e=>{
    if(e.target.id==='search'){query=e.target.value;$('#rows').innerHTML=list()}
})
document.addEventListener('change',e=>{
    if(e.target.id==='truck')candidate=+e.target.value
    if(e.target.id==='zone'&&session){e.target.value='';return}
    if(e.target.id==='zone'&&!session){
        filter=e.target.value
        if(filter!==''){focusOn(find('z',+filter).p,1.4);if(view==='map')view='c'}
        else resetView()
        selection=null;render()
    }
})
document.addEventListener('keydown',e=>{
    if(e.key==='Escape'){
        if(placing){e.preventDefault();setPoint(null)}
        popup.replaceChildren()
    }
})
document.addEventListener('click',async e=>{
    const el=e.target.closest('[data-act]'),act=el?.dataset.act
    if(!act){if(!popup.contains(e.target))popup.replaceChildren();return}
    if(act!=='dismiss')$('#toast').replaceChildren()
    const [a,k,n]=act.split(':'),opened=popup.dataset.open
    const toggle=popup.firstChild&&opened===act
    popup.replaceChildren();popup.dataset.open=act
    if(toggle)return
    if(a==='close'){dialog.close();return}
    if(a==='dismiss'){$('#toast').replaceChildren();return}
    if(a==='in'||a==='out'){magnify(a==='in'?1.28:1/1.28);return}
    if(a==='reset'){manual();resetView();return}
    if(a==='layers'){showNames=!showNames;return}
    if(a==='pause'){setSpeed(speed?0:1);return}
    if(a==='speed'){setSpeed(speed===1?2:speed===2?4:1);return}
    if(saving)return
    if(placing){setPoint(null);return}
    if(session){
        if(a==='follow')session.follow=true
        else if(a==='cancel'){
            parkTruck(find('t',session.truck),{x:session.pos.x,y:session.pos.y})
            session=null;go('map');notify('Mission annulée','Aucun volume transféré.')
        }else notify('Mission en cours','Terminez ou annulez la collecte avant de continuer.')
        return
    }
    const kind=selection?.k,o=kind?find(kind,selection.id):null
    try{
        switch(a){
        case 'mode':popup.innerHTML=btn('real','z','Mes données','option')+btn('demo','map','Mode démo','option')+(demo?btn('restart','h','Relancer la démo','option'):'');break
        case 'demo':switchMode(true);break
        case 'real':switchMode(false);break
        case 'restart':sandbox=example();switchMode(true);break
        case 'bell':popup.innerHTML='<h3>Notifications</h3>'+(alerts().map(c=>row('c',c)).join('')||empty('Aucune alerte.'))+(demo?btn('simulate','alert','Simuler une alerte','light block spacer'):'');break
        case 'simulate':{
            const c=data.c.find(c=>c.ok&&!isAlert(c))
            if(!c){notify('Aucun conteneur disponible');break}
            c.v=Math.min(c.max,c.lim+c.max*.06)
            go('map');focusOn(c.p,1.45);notifyAlert(c)
            newMarker={key:'c'+c.id,start:performance.now()}
            break
        }
        case 'info':modal('Collecte · ENIT','<p>Projet de programmation procédurale<br>1re année Télécommunications</p>'+team.map(s=>'<div class="row">'+ico('check')+s+'</div>').join('')+'<p>Plan fictif inspiré de Tunis. Les secteurs sont dessinés autour des centres des zones. Les positions et le trafic sont simulés.</p>');break
        case 'add':if(k)form(k);else popup.innerHTML='<h3>Ajouter à la carte</h3>'+['z','c','t'].map(j=>btn('add:'+j,j,singular[j],'option')).join('');break
        case 'nav':go(k);break
        case 'select':select(k,+n);break
        case 'stat':stat=k;render();break
        case 'back':selection=null;candidate=null;resetView();render();break
        case 'place':readForm();placing=draft.k;dialog.close();controls();break
        case 'edit':form(kind,o);break
        case 'delete':confirmAction('Confirmer la suppression',label(o)+(kind==='z'?' et tous ses camions et conteneurs seront supprimés.':' sera supprimé.')+' L’historique sera conservé.','remove','Supprimer',true);break
        case 'remove':await change('delete',kind,o);filter='';dialog.close();go(view);notify('Suppression effectuée');break
        case 'unload':confirmAction('Décharger le camion',L(o.v)+' seront déchargés et une rotation sera ajoutée.','unloadNow','Décharger');break
        case 'unloadNow':await change('unload','t',o);dialog.close();render();notify('Camion déchargé','Rotation enregistrée.');break
        case 'dispatch':sendTruck(find('t',candidate),o);break
        case 'exit':confirmAction('Quitter Collecte','Le serveur local va s’arrêter. Les modifications du mode démo seront perdues.','quit','Quitter');break
        case 'quit':await fetch('/api',{method:'POST',headers:{'X-Collecte':key},body:'quit'});location.replace('about:blank');break
        }
    }catch(err){dialog.close();notify('Opération impossible',err.message,true)}
})
async function start(){
    try{
        if(localFile){
            try{real=JSON.parse(localStorage.getItem('collecte-plan-v1'))||blank()}catch{}
        }else real=await request('read')
        demo=!real.z.length&&!real.h.length&&!real.t.length&&!real.c.length
        data=demo?sandbox:real
        prepare();render();requestAnimationFrame(animate)
        if(alerts().length)notifyAlert(alerts()[0])
        if(!localFile){
            const timer=setInterval(async()=>{
                try{
                    const r=await fetch('/api',{method:'POST',headers:{'X-Collecte':key},body:'ping'})
                    if(!r.ok)throw Error()
                }catch{clearInterval(timer);notify('Connexion interrompue','Relancez Collecte.exe pour enregistrer vos données.',true)}
            },60000)
        }
    }catch(err){modal('Ouverture impossible','<p>'+esc(err.message)+'</p><p>Vérifiez les fichiers du projet et relancez Collecte.</p>')}
}
start()

