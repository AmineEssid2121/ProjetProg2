// Plan de ville. Les positions sont exprimées dans le repère des rues.
const canvas=document.getElementById('plan'), ctx=canvas.getContext('2d')
const TAU=2*Math.PI, clamp=(n,a,b)=>Math.max(a,Math.min(n,b)), mix=(a,b,t)=>a+(b-a)*t
const ease=t=>t*t*(3-2*t), dist=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y)
const X=198,Y=174, point=(i,j)=>({x:i*X,y:j*Y})
const proj=({x,y},z=0)=>({x:.93*x-.48*y,y:.34*x+.69*y-z})
function inverse(x,y){return {x:(.69*x+.48*y)/.8049,y:(-.34*x+.93*y)/.8049}}
let seed=31
function rand(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
function pick(a){return a[Math.floor(rand()*a.length)]}
let w,h,ratio,base,zoom=1,centre={x:30,y:-5},cam=null,clock=0,speed=1
let markers=[],hover='',newMarker=null,ghost=null,session=null,showNames=true
const scale=()=>base*zoom
function screen(q){return {x:w/2+(q.x-centre.x)*scale(),y:h/2+(q.y-centre.y)*scale()}}
function world(x,y){return inverse((x-w/2)/scale()+centre.x,(y-h/2)/scale()+centre.y)}
function focusOn(p,z=1.45){cam={from:centre,to:proj(p),z,start:performance.now(),before:zoom}}
function resetView(){focusOn(inverse(30,-5),1)}
function resize(){
    w=canvas.clientWidth;h=canvas.clientHeight;ratio=Math.min(devicePixelRatio||1,2)
    canvas.width=w*ratio;canvas.height=h*ratio
    base=Math.max(.37,Math.min(w/1180,h/815))
}
new ResizeObserver(resize).observe(canvas)
resize()

// Graphe routier. Deux ponts relient la rive est à la ville.
const nodes=[],roads=[]
const at=(i,j)=>nodes.find(n=>n.i===i&&n.j===j)
for(let i=-6;i<=6;i++)for(let j=-7;j<=7;j++)
    if(i!==3 || [-4,-1,2,5].includes(j))nodes.push({...point(i,j),i,j,links:[]})
for(const a of nodes)for(const b of [at(a.i+1,a.j),at(a.i,a.j+1)])if(b){
    a.links.push(b);b.links.push(a);roads.push({a,b})
}
function nearest(p){
    let best,d=Infinity
    for(const {a,b} of roads){
        const dx=b.x-a.x,dy=b.y-a.y,t=clamp(((p.x-a.x)*dx+(p.y-a.y)*dy)/(dx*dx+dy*dy),0,1)
        const q={x:a.x+dx*t,y:a.y+dy*t,a,b}
        if(dist(q,p)<d){d=dist(q,p);best=q}
    }
    return best
}
function snap(p,k){
    if(k==='z')return {x:Math.round(clamp(p.x,-1000,1000)),y:Math.round(clamp(p.y,-1040,1040))}
    let {x,y,a,b}=nearest(p)
    if(k==='c'){
        if(a.x===b.x){x+=p.x>=x?25:-25;y=clamp(y,a.y+32,b.y-32)}
        else {y+=p.y>=y?25:-25;x=clamp(x,a.x+32,b.x-32)}
    }
    return {x:Math.round(x),y:Math.round(y)}
}
function route(p,q){
    const start=nearest(p),end=nearest(q),cost=new Map(),parent=new Map()
    if(start.a===end.a && start.b===end.b)return [start,end]
    for(const n of [start.a,start.b])cost.set(n,dist(start,n))
    const open=new Set(nodes)
    while(open.size){
        let a,low=Infinity
        for(const n of open)if(cost.get(n)<low){low=cost.get(n);a=n}
        if(!a)break
        open.delete(a)
        for(const b of a.links){
            const d=low+dist(a,b)
            if(d<(cost.get(b)??Infinity)){cost.set(b,d);parent.set(b,a)}
        }
    }
    const path=[end]
    let n=cost.get(end.a)+dist(end,end.a)<cost.get(end.b)+dist(end,end.b)?end.a:end.b
    while(n){path.unshift(n);n=parent.get(n)}
    path.unshift(start)
    return path.filter((p,i)=>!i||dist(p,path[i-1])>.01)
}
function lengthOf(path){return path.slice(1).reduce((v,b,i)=>v+dist(path[i],b),0)}
function along(path,d){
    let a=path[0]
    for(let i=1;i<path.length;i++){
        const b=path[i],len=dist(a,b)
        if(d<=len||i===path.length-1){
            let t=clamp(d/(len||1),0,1)
            let angle=Math.atan2(b.y-a.y,b.x-a.x)
            const prev=path[i-2],next=path[i+1],r=Math.min(15,len*.35)
            if(next&&r>0&&len-d<r){
                const diff=Math.atan2(next.y-b.y,next.x-b.x)-angle
                angle+=Math.atan2(Math.sin(diff),Math.cos(diff))*.5*ease(1-(len-d)/r)
            }else if(prev&&r>0&&d<r){
                const diff=Math.atan2(a.y-prev.y,a.x-prev.x)-angle
                angle+=Math.atan2(Math.sin(diff),Math.cos(diff))*.5*ease(1-d/r)
            }
            return {x:mix(a.x,b.x,t),y:mix(a.y,b.y,t),angle,index:i}
        }
        d-=len;a=b
    }
    return {...a,angle:0,index:0}
}

let g=ctx
function shape(points,col,line,width=1){
    g.beginPath()
    points.forEach(({x,y},i)=>i?g.lineTo(x,y):g.moveTo(x,y))
    if(col){g.closePath();g.fillStyle=col;g.fill()}
    if(line){g.lineWidth=width;g.strokeStyle=line;g.stroke()}
}
function circle(x,y,r,col){g.beginPath();g.arc(x,y,r,0,TAU);g.fillStyle=col;g.fill()}
function round(x,y,a,b,r,col){
    g.fillStyle=col;g.beginPath();g.roundRect(x,y,a,b,r);g.fill()
}
function shadow(n=0){g.shadowColor='rgba(9,38,48,.25)';g.shadowBlur=n;g.shadowOffsetY=n*.35}
function ground(x,y,a,b,color,r=0,z=0){
    g.save();g.transform(.93,.34,-.48,.69,0,-z)
    round(x,y,a,b,r,color);g.restore()
}
function box(x,y,a,b,z,top,front,side,lo=0){
    const A=proj({x,y},z),B=proj({x:x+a,y},z),C=proj({x:x+a,y:y+b},z),D=proj({x,y:y+b},z)
    const down=p=>({x:p.x,y:p.y+z-lo})
    shape([D,C,down(C),down(D)],front)
    shape([B,C,down(C),down(B)],side)
    shape([A,B,C,D],top)
}
const roofs=['#fff7e1','#f7fbf5','#f0e7d8','#f6f4e9','#ffffff','#fae6ce','#e7f0ef']
function building(x,y,a,b,z,type=0){
    const height=Math.round(z/10)*10
    z=height
    ground(x+z*.26,y+z*.15,a+3,b+4,'#283e502c',2)
    const roof=type===1?'#7fbcbf':pick(roofs)
    box(x,y,a,b,z,roof,type===1?'#548da0':pick(['#ddcdb6','#d8d7ce','#d2d8d3','#e5d8c6']),type===1?'#36677c':'#a8b9bb')
    for(let j=5;j<z-3;j+=10){
        let c=type===1?'#a1d8df':'#7899aa'
        for(let i=4;i<a-5;i+=10){
            const p=proj({x:x+i,y:y+b},j+3)
            shape([p,{x:p.x+5,y:p.y+1.8},{x:p.x+5,y:p.y+6},{x:p.x,y:p.y+4.2}],c)
        }
        for(let i=4;i<b-5;i+=10){
            const p=proj({x:x+a,y:y+i},j+3)
            shape([p,{x:p.x-3,y:p.y+4.3},{x:p.x-3,y:p.y+8.5},{x:p.x,y:p.y+4.2}],type?'#6aa1ae':'#668496')
        }
    }
    ground(x+3,y+3,a-6,b-6,'#223b5016',1,z)
    ground(x+4,y+4,a-7,b-7,roof,0,z)
    if(type===2){
        ground(x+4,y+4,a-8,b-8,'#e1a37c',1,z)
        ground(x+5,y+b/2,a-10,2,'#f7c599',1,z)
    }else{
        box(x+6,y+7,a*.3,b*.3,z+4,'#fffdf3','#cfccbf','#99a5a4',z)
        if(rand()>.46)for(let i=0;i<3;i++)ground(x+a*.53,y+6+i*5,a*.34,4,'#6a9eb0',0,z+1)
        else box(x+a*.65,y+b*.6,7,6,z+3,'#ebf0ec','#c5bfb0','#a6b1b2',z)
    }
}
function tree(x,y,r=8){
    ground(x+1,y-3,r*1.55,r*.9,'#34604938',r*.4)
    const p=proj({x,y});x=p.x;y=p.y
    round(x-1.6,y-r,3.2,r,1,'#887357')
    circle(x,y-r*1.25,r,'#438e67')
    circle(x-1,y-r*1.48,r*.91,pick(['#81c470','#70bf83','#9dce72','#57b98a','#9fcd63']))
    circle(x-r*.32,y-r*1.83,r*.47,'#e1f8a242')
}
function park(x,y){
    ground(x+23,y+23,152,128,'#98d594',9)
    ground(x+23,y+82,152,10,'#fff2ce',2)
    ground(x+94,y+24,10,126,'#fff2ce',2)
    ground(x+66,y+54,66,66,'#fff2ce',33)
    ground(x+74,y+62,50,50,'#50b3c0',25)
    ground(x+78,y+65,42,42,'#83dbe2',21)
    for(let i=0;i<21;i++)tree(x+33+rand()*36+(i%2)*94,y+33+Math.floor(i/2)*10,6+rand()*5)
}
function field(x,y){
    ground(x+24,y+26,150,122,'#cc826b',32)
    ground(x+29,y+31,140,112,'#f4af90',31)
    ground(x+32,y+34,134,106,'#d78065',30)
    ground(x+38,y+44,122,86,'#fff',2)
    for(let i=0;i<10;i++)ground(x+40+i*11.8,y+46,11.8,82,i%2?'#53b884':'#6fc38a')
    ground(x+98,y+45,2,84,'white')
    g.save();g.transform(.93,.34,-.48,.69,0,0)
    g.strokeStyle='white';g.lineWidth=1.5;g.beginPath();g.arc(x+99,y+87,15,0,TAU);g.stroke()
    for(let i of [39,140])g.strokeRect(x+i,y+65,19,44)
    g.restore()
}
function block(i,j){
    const {x,y}=point(i,j)
    ground(x+16,y+16,166,142,'#f9f5e4',12)
    ground(x+19,y+19,160,136,'#e1e1d1',10)
    const style=(i*7+j*5+1000)%11
    if(i===-2&&j===-1)civic(x,y)
    else if(i===0&&j===1)plaza(x,y)
    else if(i===0&&j===-2)field(x,y)
    else if((i===-1&&j===0)||style===2)park(x,y)
    else{
        ground(x+25,y+24,148,126,style%2?'#badca2':'#cadcb5',5)
        if(style===4||style===0){
            building(x+34,y+34,57,82,55,1)
            building(x+101,y+32,59,41,35,1)
            building(x+105,y+88,55,48,25)
        }else if(style===6||style===8){
            building(x+32,y+34,125,48,24)
            ground(x+71,y+97,58,33,'#fcfaf3',3)
            ground(x+74,y+100,52,27,'#6dd4e3',2)
            building(x+33,y+95,29,42,20,2)
        }else{
            for(let row=0;row<2;row++)for(let col=0;col<2;col++)
                building(x+33+col*72+rand()*6,y+32+row*61,42+rand()*21,36+rand()*13,16+rand()*19,style%3===0?2:0)
        }
    }
    for(let t=0;t<4;t++){
        tree(x+23,y+34+t*31,6+rand()*3)
        if(t!==2)tree(x+173,y+35+t*31,6+rand()*3)
    }
    for(let t=0;t<5;t++)if(rand()>.2)tree(x+40+t*27,y+149,5+rand()*4)
}

const tile=document.createElement('canvas')
function city(){
    seed=138
    const S=1.55
    tile.width=3120*S;tile.height=2480*S
    g=tile.getContext('2d');g.scale(S,S);g.translate(1560,1240)
    ground(-2100,-2300,4400,4600,'#c3dcad')
    ground(380,-2200,428,4400,'#68c5ce')
    ground(414,-2200,360,4400,'#59b9c7')
    ground(450,-2200,288,4400,'#53b3c2')
    for(let t=0;t<800;t++){
        const x=405+rand()*377,y=rand()*2550-1275
        ground(x,y,8+rand()*26,2,'#ffffff3c',1)
    }
    for(let side of [1,-1])for(let j=-5;j<6;j++){
        const y=j*Y,x=side>0?419:769
        if(at(3,j))continue
        ground(side>0?x-12:x-66,y-5,78,10,'#ede1bd',2)
        for(let t=0;t<3;t++){
            const u=x+side*(t*20+12)
            ground(u-7,y+6,14,39,'#f9f7ee',7)
            ground(u-6,y+11,12,18,pick(['#387998','#d78660','#89b4c8']),4)
            ground(u-3,y+14,6,8,'#fffffd',2,2)
        }
    }
    for(const {a,b} of roads){
        const dx=b.x-a.x,dy=b.y-a.y
        ground(a.x-19,a.y-19,dx+38,dy+38,'#f6f1db',5)
    }
    for(const {a,b} of roads){
        const dx=b.x-a.x,dy=b.y-a.y
        ground(a.x-15,a.y-15,dx+30,dy+30,'#879aa3',5)
        ground(a.x-13,a.y-13,dx+26,dy+26,'#96a6ac',3)
    }
    for(const {a,b} of roads){
        const dx=b.x-a.x,dy=b.y-a.y
        for(let d=32;d<(dx||dy)-31;d+=19)
            ground(a.x+(dx?d:0),a.y+(dy?d:0),dx?10:1.6,dy?10:1.6,'#fcf6de')
        if((a.i+a.j)%2===0)for(const d of [21,(dx||dy)-26])for(let t=-10;t<12;t+=4)
            ground(a.x+(dx?d:t),a.y+(dy?d:t),dx?5:2,dy?5:2,'#f6faf5c9')
    }
    for(let j=-7;j<7;j++)for(let i=-6;i<6;i++)if(i!==2&&i!==3)block(i,j)
    g=ctx
}
city()

// Simulation sur les rues. Les véhicules sans mission font un tour de quartier.
function patrol(p,id){
    let {a,b}=nearest(p)
    const dx=b.i-a.i,dy=b.j-a.j
    for(let side of [id%2?1:-1,id%2?-1:1]){
        const c=at(b.i+dy*side,b.j+dx*side),d=at(a.i+dy*side,a.j+dx*side)
        if(c&&d&&c.links.includes(d))return [p,b,c,d,a,p]
    }
    return [p,b,a,p]
}
let fleet=new Map()
function parkTruck(t,p=t.p){fleet.set(t.id,{path:patrol(p,t.id),time:clock})}
function position(t){
    if(!fleet.has(t.id))parkTruck(t)
    const {path,time}=fleet.get(t.id)
    if(session?.truck===t.id)return session.pos
    return along(path, t.ok&&t.v<t.max?((clock-time)*27)%lengthOf(path):0)
}
function sendTruck(t,c){
    const path=route(position(t),c.p),length=lengthOf(path)
    session={truck:t.id,bin:c.id,path,length,start:clock,time:clamp(length/105,2,11),pos:along(path,0),lift:0}
    if(!speed)setSpeed(1)
    $('#toast').replaceChildren()
    view='map';selection=null;filter='';render()
    cam=null
    updateMission()
}
function updateMission(){
    const m=session
    if(!m||m.saving)return
    const t=clock-m.start
    m.travel=clamp(t/m.time,0,1)
    m.pos=along(m.path,m.length*(m.travel*.76+ease(m.travel)*.24))
    m.lift=clamp((t-m.time)/2.5,0,1)
    if(m.follow!==false&&speed){
        const a=proj(m.pos)
        centre={x:mix(centre.x,a.x,.08),y:mix(centre.y,a.y,.08)}
        zoom=mix(zoom,m.lift?2.25:1.56,.085)
    }
    const bar=document.querySelector('#progress')
    if(bar){
        bar.style.width=clamp(100*t/(m.time+2.5),0,100)+'%'
        document.querySelector('#phase').textContent=m.lift?'Vidage en cours':'En route vers le conteneur'
    }
    if(m.lift>=1){m.saving=true;finishMission(m)}
}
function drawRoadLine(m){
    const path=m.path.map(p=>proj(p)),i=m.pos.index
    shape(path,null,'#064d538c',9)
    shape(path,null,'#8ae7c9',5)
    const next=[proj(m.pos),...path.slice(i)]
    shape(next,null,'#ffffff',13)
    shape(next,null,'#007d69',9)
    g.setLineDash([10,14]);g.lineDashOffset=-clock*24
    shape(next,null,'#b6f8d0',3);g.setLineDash([])
}
function print(s,x,y,size,color,weight=650,align='center'){
    g.font=weight+' '+size+'px "Segoe UI",Arial,sans-serif'
    g.textAlign=align;g.textBaseline='middle';g.fillStyle=color;g.fillText(s,x,y)
}
function pin(x,y,color,label,kind,alert=false,sel=false){
    if(alert){
        const pulse=(clock*.64)%1
        g.save();g.globalAlpha=.35*(1-pulse)
        circle(x,y-21,19+18*pulse,color);g.restore()
    }
    shadow(6);circle(x,y,4.5,'#17344966')
    shape([{x:x-9,y:y-12},{x,y:y+1},{x:x+9,y:y-12}],'white')
    circle(x,y-22,sel?21:18,'white');shadow()
    circle(x,y-22,sel?18:15,color)
    const u=x,v=y-22
    if(kind==='c'){
        round(u-6,v-5,12,13,2,'white')
        round(u-8,v-8,16,2,1,'white');round(u-3,v-10,6,3,1,'white')
        for(let j of [-3,0,3])round(u+j-.6,v-2,1.2,7,.5,color)
    }else print('+',u,v,18,'white')
    if(label){
        let l=label.length*7.3+13
        shadow(5);round(x-l/2,y-63,l,21,7,'#18363c');shadow()
        print(label,x,y-52,12,'white')
    }
}
function labelZone(z,index){
    if(filter && z.id!==+filter)return
    const a=screen(proj(z.p)),color=zoneColors[index%zoneColors.length]
    const text=z.name.length>21?z.name.slice(0,20)+'…':z.name
    g.font='bold 13px "Segoe UI",Arial,sans-serif'
    let width=g.measureText(text).width+33
    enter('z',z,a)
    shadow(7);round(-width/2,-15,width,30,9,'#fffffffa');shadow()
    circle(-width/2+13,0,4.2,color)
    print(text,6,1,13,'#203841',700)
    g.restore()
    markers.push({x:a.x,y:a.y,k:'z',id:z.id,r:16,rx:width/2})
}
function area(z,i){
    let poly=[[-1180,-1200],[1180,-1200],[1180,1200],[-1180,1200]].map(([x,y])=>({x,y}))
    for(const other of data.z){
        if(other===z)continue
        const next=[],a=z.p,b=other.p
        const side=p=>(p.x-(a.x+b.x)/2)*(b.x-a.x)+(p.y-(a.y+b.y)/2)*(b.y-a.y)
        for(let j=0;j<poly.length;j++){
            const p=poly[j],q=poly[(j+1)%poly.length],s=side(p),t=side(q)
            if(s<=0)next.push(p)
            if((s>0)!==(t>0))next.push({x:mix(p.x,q.x,s/(s-t)),y:mix(p.y,q.y,s/(s-t))})
        }
        poly=next
    }
    const color=zoneColors[i%zoneColors.length]
    const hot=selection?.k==='z'&&selection.id===z.id
    g.save();g.setLineDash([8,7])
    shape(poly.map(p=>proj(p)),color+(hot?'35':'0b'),color+'ad',hot?4:2);g.restore()
}
function vehicle(p,body,large=false){
    const q=proj(p),dx=Math.cos(p.angle),dy=Math.sin(p.angle)
    g.save();g.translate(q.x,q.y)
    g.rotate(Math.atan2(.34*dx+.69*dy,.93*dx-.48*dy))
    if(large){
        g.scale(1.12,1.12)
        shadow(7);round(-23,-9,47,20,4,'#173942');shadow()
        for(let i of [-17,-8,15])for(let j of [-11,8])round(i-3,j,7,4,1,'#20313b')
        round(-23,-10,30,19,3,'#00594f')
        round(-22,-10,28,16,3,body)
        round(-25,-8,4,15,1,'#2b424b')
        for(let i of [-17,-11,-5,1])round(i,-9,2,14,1,'#ffffff58')
        round(9,-10,14,18,3,'#fffcf0')
        round(16,-8,5,14,2,'#294957')
        for(let i of [-8,5])round(22,i,2,3,1,'#ffe99e')
        round(10,-6,3,10,1,'#ffb92f')
        if(clock%1<.35){circle(12,-5,4,'#ffd35477');circle(12,-5,2,'#fff0a3')}
    } else {
        g.translate(0,6);round(-10,-3,22,10,3,'#233a4455')
        round(-10,-5,20,10,3,body);round(-7,-4,13,8,2,'#39596b')
        round(-5,-4,8,8,1,body)
    }
    g.restore()
}
function enter(k,o,p){
    g.save();g.translate(p.x,p.y)
    const key=k+o.id
    if(newMarker?.key===key){
        const t=clamp((performance.now()-newMarker.start)/950,0,1)
        if(t<1){
            g.save();g.globalAlpha=(1-t)*.64;circle(0,0,t*60,'#ffffff');circle(0,0,t*51,'#11bd9360');g.restore()
            let v=1-Math.cos(t*10)*Math.exp(-t*6)
            g.translate(0,-45*(1-t)**4);g.scale(v,v)
        }
    }
    if(key===hover)g.scale(1.09,1.09)
}
const cars=[]
for(let i=-3;i<=3;i++)for(let j=-3;j<=2;j++){
    let a=at(i,j),b=at(i+1,j)
    if(a&&b&&rand()>.38){
        let path=patrol({x:a.x+80,y:a.y},i+j)
        cars.push({path,time:rand()*650,color:pick(['#ffca57','#f9f4ea','#f9f4ea','#49738b','#d36d54','#607a7e'])})
    }
}
const zoneColors=['#008b70','#6754b8','#ce7e28','#2277bc','#af5485']
function paint(){
    if(!w||!h)return
    markers=[];g=ctx
    g.setTransform(ratio,0,0,ratio,0,0);g.fillStyle='#b4d6bb';g.fillRect(0,0,w,h)
    g.save();g.translate(w/2,h/2);g.scale(scale(),scale());g.translate(-centre.x,-centre.y)
    g.lineJoin='round';g.lineCap='round'
    g.drawImage(tile,-1560,-1240,3120,2480)
    if(showNames)data.z.forEach(area)
    for(const car of cars)vehicle(along(car.path,(clock*36+car.time)%lengthOf(car.path)),car.color)
    if(session)drawRoadLine(session)
    if(selection?.k==='c'&&candidate!=null&&!session){
        const a=find('t',candidate),c=find('c',selection.id)
        if(a&&c){
            const path=route(position(a),c.p)
            g.setLineDash([8,8]);shape(path.map(p=>proj(p)),null,'#075e5b',5);g.setLineDash([])
        }
    }
    g.restore()
    if(showNames)data.z.forEach(labelZone)
    for(const c of data.c){
        if(filter && c.zone!==+filter)continue
        const p=screen(proj(c.p)),sel=selection?.k==='c'&&selection.id===c.id
        const active=session?.bin===c.id
        enter('c',c,p)
        const t=active?session.lift:0
        if(t>0)g.globalAlpha=0
        pin(0,0,t>.7?'#009775':colorBin(c),hover==='c'+c.id||sel||zoom>1.6?percent(c)+' %':'','c',isAlert(c)&&!t,sel)
        g.restore()
        markers.push({x:p.x,y:p.y-22,k:'c',id:c.id,r:21})
    }
    for(const t of data.t){
        if(filter && t.zone!==+filter && candidate!==t.id)continue
        const q=position(t),p=screen(proj(q)),active=session?.truck===t.id
        enter('t',t,p)
        const size=clamp(scale(),.85,1.6)
        g.save();g.scale(size,size)
        if(active||selection?.k==='t'&&selection.id===t.id)circle(0,0,29,'#07614d42')
        vehicle({x:0,y:0,angle:q.angle},t.ok?'#01ad82':'#83919d',true)
        g.restore()
        const label='T'+String(t.id).padStart(2,'0'),a=label.length*7.4+14,dy=active&&session.lift?38*size:-24*size
        shadow(5);round(-a/2,dy-14,a,19,6,active?'#00624d':'#153b48');shadow()
        print(label,0,dy-4,11,'white',700)
        g.restore()
        markers.push({x:p.x,y:p.y-5,k:'t',id:t.id,r:25*size})
    }
    if(session?.lift>0)liftBin(session.pos,session,clamp(scale(),.85,1.6))
    if(ghost){
        const p=screen(proj(ghost.p))
        pin(p.x,p.y,'#0c6157','Ici','+')
    }
}
let last=performance.now()
function animate(now){
    const dt=Math.min(.1,Math.max(0,(now-last)/1000))
    last=now;clock+=dt*speed
    if(cam){
        const t=ease(clamp((now-cam.start)/700,0,1))
        centre={x:mix(cam.from.x,cam.to.x,t),y:mix(cam.from.y,cam.to.y,t)}
        zoom=mix(cam.before,cam.z,t)
        if(t===1)cam=null
    }
    updateMission()
    paint()
    requestAnimationFrame(animate)
}
function hit(x,y){
    return markers.slice().reverse().find(p=>Math.abs(p.x-x)<(p.rx||p.r)&&Math.abs(p.y-y)<p.r)
}
function manual(){cam=null;if(session)session.follow=false}
function magnify(f,x=w/2,y=h/2){
    manual()
    const old=scale()
    zoom=clamp(zoom*f,.81,3)
    centre={x:centre.x+(x-w/2)*(1/old-1/scale()),y:centre.y+(y-h/2)*(1/old-1/scale())}
    bounds()
}
function bounds(){
    centre.x=clamp(centre.x,-675,710)
    centre.y=clamp(centre.y,-545,540)
}
let drag=null
canvas.onpointerdown=e=>{
    canvas.setPointerCapture(e.pointerId)
    drag={x:e.offsetX,y:e.offsetY,c:centre,moved:false}
}
canvas.onpointermove=e=>{
    const x=e.offsetX,y=e.offsetY
    if(drag&&Math.hypot(x-drag.x,y-drag.y)>4){
        drag.moved=true;manual()
        centre={x:drag.c.x+(drag.x-x)/scale(),y:drag.c.y+(drag.y-y)/scale()};bounds()
    }
    if(placing&&!drag)ghost={p:snap(world(x,y),placing)}
    const m=hit(x,y)
    hover=m?m.k+m.id:''
    canvas.style.cursor=placing?'crosshair':drag?'grabbing':hover?'pointer':'grab'
}
canvas.onpointercancel=()=>drag=null
canvas.onpointerleave=()=>{hover='';ghost=null}
canvas.onpointerup=e=>{
    if(!drag)return
    const click=!drag.moved
    drag=null
    if(!click)return
    const x=e.offsetX,y=e.offsetY,m=hit(x,y)
    if(placing){setPoint(snap(world(x,y),placing));return}
    if(session){session.follow=true;return}
    if(m)select(m.k,m.id)
    else if(selection){selection=null;render()}
}
canvas.onwheel=e=>{e.preventDefault();magnify(Math.exp(-e.deltaY*.0015),e.offsetX,e.offsetY)}


// Le bras relie la benne au conteneur, puis le ramène à son point de départ.
function liftBin(t,m,size){
    const o=find('c',m.bin),a=screen(proj(o.p)),b=screen(proj(t))
    const step=m.lift,dx=Math.cos(t.angle),dy=Math.sin(t.angle)
    const angle=Math.atan2(.34*dx+.69*dy,.93*dx-.48*dy)
    const arm={x:b.x-11*size*Math.cos(angle),y:b.y-11*size*Math.sin(angle)}
    const up=ease(clamp(step/.37,0,1))-ease(clamp((step-.66)/.34,0,1))
    const turn=ease(clamp((step-.28)/.16,0,1))-ease(clamp((step-.58)/.14,0,1))
    const x=mix(a.x,arm.x,up),y=mix(a.y-12,arm.y-54,up)
    const side=a.x<b.x?-1:1
    const elbow={x:mix(x,arm.x,.45)+side*23,y:Math.min(arm.y,y)-10+up*21}
    shape([arm,elbow,{x,y}],null,'#17353b',8)
    shape([arm,elbow,{x,y}],null,'#ffbd48',4)
    for(const p of [elbow,arm]){circle(p.x,p.y,5,'#17353b');circle(p.x,p.y,2.6,'#ffcf66')}
    for(let i=0;i<13;i++){
        const f=(step-.4-i*.012)/.19
        if(f>0&&f<1)circle(arm.x+Math.sin(i*9)*7,arm.y-44+40*f*f,3.8,['#546b78','#f5d79a','#a9c9a4'][i%3])
    }
    g.save();g.translate(x,y);g.rotate(side*turn*2.95)
    shadow(4);round(-11,-12,22,25,3,step>.64?'#008765':colorBin(o));shadow()
    round(-13,-14,26,5,2,'#173944')
    for(let j of [-6,6])circle(j,13,2.8,'#183e41')
    for(let j of [-5,0,5])round(j-1,-5,2,14,1,'#ffffff78')
    g.restore()
}
function civic(x,y){
    ground(x+24,y+24,150,127,'#edddbc',8)
    building(x+40,y+33,102,71,30)
    const p=proj({x:x+91,y:y+68},30)
    const grad=g.createRadialGradient(p.x-10,p.y-12,4,p.x,p.y,26)
    grad.addColorStop(0,'#9be1d3');grad.addColorStop(1,'#198780')
    circle(p.x,p.y-6,22,grad)
    round(p.x-1.5,p.y-35,3,11,1,'#c29042');circle(p.x,p.y-36,3,'#ffce60')
    box(x+140,y+87,17,17,67,'#fffde6','#faeac9','#c5ae95')
    box(x+138,y+85,21,21,72,'#257868','#439788','#18675b',66)
    box(x+143,y+90,11,11,85,'#faf1d8','#f5deb8','#c8b298',72)
    box(x+142,y+89,13,13,88,'#4eb9ae','#287e73','#215955',84)
    for(let a of [40,60,80,100,120])tree(x+a,y+129,8)
}
function plaza(x,y){
    ground(x+25,y+24,148,125,'#c8deb0',6)
    ground(x+33,y+30,132,113,'#f5dcbb',9)
    ground(x+57,y+45,84,84,'#fff4da',42)
    ground(x+63,y+51,72,72,'#66c3de',36)
    ground(x+72,y+60,54,54,'#9be2ea',27)
    box(x+87,y+75,24,24,12,'#fff9df','#ceae90','#9f9187')
    box(x+93,y+81,12,12,54,'#fffbee','#ecdab8','#cba381',12)
    box(x+90,y+78,18,18,60,'#fff6d1','#cc975b','#ae7c4a',54)
    for(let a of [41,156])for(let b of [40,70,100,130])tree(x+a,y+b,8)
}
