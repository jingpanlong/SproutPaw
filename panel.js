// Static UI paint operations. Shapes and hit targets share the same layout.
const {createCanvas,Path2D}=require('@napi-rs/canvas')
const {icon,coats}=require('./heads')
const W=456,H=662,green='#176454',ink='#223e38',muted='#546d61',cream='#fffcf6',hair='#e3e5d9'
let c
function page(w,h,s=2){
 let a=createCanvas(w*s,h*s);c=a.getContext('2d');c.scale(s,s);c.lineCap=c.lineJoin='round';return a
}
function round(x,y,w,h,r,col,edge,t=1){
 c.beginPath();c.roundRect(x,y,w,h,r);c.fillStyle=col;c.fill()
 if(edge){c.strokeStyle=edge;c.lineWidth=t;c.stroke()}
}
function text(s,x,y,size,fill=ink,weight=500,anchor='left',family='"Noto Sans CJK SC","Microsoft YaHei", sans-serif'){
 c.font=weight+' '+size+'px '+family;c.textBaseline='middle';c.textAlign=anchor;c.fillStyle=fill;c.fillText(s,x,y)
}
function path(d,col,edge,w){
 const p=new Path2D(d)
 if(col){c.fillStyle=col;c.fill(p)}
 if(edge){c.lineWidth=w;c.strokeStyle=edge;c.stroke(p)}
}
function leaf(x,y,angle,fill,sz=1){
 c.save();c.translate(x,y);c.rotate(angle);c.scale(sz,sz)
 path('M0 0 Q-10 -9 0 -21 Q11 -10 0 0Z',fill);c.restore()
}
function blossom(x,y,r){
 c.save();c.translate(x,y)
 for(let i=0;i<5;i++){
  c.rotate(Math.PI*2/5);round(-r*.35,r*.15,.7*r,1.04*r,r*.35,'#fffdf3')
 }
 round(-r*.43,-r*.43,.86*r,.86*r,r,'#ffb638');c.restore()
}
function landscape(w=384,h=174){
 c.save()
 let g=c.createLinearGradient(0,0,0,h);g.addColorStop(0,'#ffedc6');g.addColorStop(1,'#fff9e6')
 round(0,0,w,h,0,g)
 round(216,13,126,126,80,'#ffd886')
 path('M161 52 Q161 45 173 44 Q173 35 187 36 Q194 37 197 44 Q209 44 210 52Z M320 78 Q319 70 331 69 C333 55 354 52 359 68 Q374 67 373 78Z','#fffef2')
 path('M0 139 Q55 107 174 147 Q240 164 384 102 V174 H0Z','#dde9ad')
 path('M0 158 Q137 116 223 139 Q314 159 384 131 L384 174 H0Z','#bedda5')
 path('M0 164 Q160 132 384 157 V174 H0Z','#abd194')
 for(let [x,y,a,z] of [[8,163,-.2,.9],[16,168,1,.67],[351,165,-.85,.71],[370,150,1.1,.97],[174,146,.55,.54],[185,146,1.1,.43],[127,167,-.4,.5],[118,167,-1,.7],[368,168,-.08,.6]])leaf(x,y,a,'#73ad72',z)
 blossom(194,149,7);blossom(182,156,4.4);blossom(355,144,6.5);blossom(42,155,4)
 for(let [x,y,a] of [[340,32,7],[210,85,6],[349,98,4],[200,17,4]]){
  c.save();c.translate(x,y);c.scale(a,a);path('M0 -1 Q.22 -.18 1 0 Q.22 .18 0 1 Q-.22 .18 -1 0 Q-.22 -.18 0 -1','#fa9a3a');c.restore()
 }
 c.restore()
}
const count=coats.length
const englishNames=['Ragdoll','Ginger','Silver','British Blue','Siamese','Calico','Tuxedo','Golden','Maine Coon','Bengal','Persian','Bombay']
const rects=[
 ...coats.map((_,i)=>[20+i%4*106,235+Math.floor(i/4)*57,98,50]),
 ...[0,1,2,3].map(i=>[96+i*87,423,79,36]),
 ...[0,1,2].map(i=>[96+i*116,473,108,36]),
 [20,521,416,38],[20,561,416,38],[24,115,105,35],[20,617,180,34],[361,617,75,34],
 [243,617,94,34],[138,115,94,35],[24,115,105,35],
 [345,403,76,32],[345,469,76,32]
]
const latin='Nunito, "DejaVu Sans", Arial'
function globe(x,y){
 c.save();c.translate(x,y);c.lineWidth=1.3;c.strokeStyle=green
 c.beginPath();c.arc(0,0,7.2,0,Math.PI*2);c.stroke()
 c.beginPath();c.ellipse(0,0,3.1,7.2,0,0,Math.PI*2);c.stroke()
 path('M-7 0 H7',null,green,1.2);c.restore()
}
function contact(y,red,en,account){
 const x=43
 c.save();c.translate(x,y-17)
 round(0,0,34,34,11,red?'#ffedef':'#e4f7e8')
 if(red){
   path('M17 11 Q11 7 5 10 L5 24 Q10 21 17 25 Q23 21 29 24 L29 10 Q23 7 17 11 Z',null,'#d65567',1.75)
   path('M17 11 V25 M22 9 V16 L24 14 L26 16 V9','#d65567','#d65567',1.1)
 }else{
   path('M9 21 Q3 17 6 12 Q9 6 16 7 Q24 8 24 14 Q24 22 13 21 L8 24Z','#28a868')
   path('M24 25 Q14 26 13 20 Q12 14 19 13 Q27 11 30 18 Q31 22 27 24 L28 27Z','#28a868','#e4f7e8',1.4)
   for(const [x,y] of [[11,13],[17,13],[19,19],[24,19]])round(x-1,y-1,2.2,2.2,1.1,'#fff')
 }
 c.restore()
 text(en?(red?'Xiaohongshu':'WeChat Official Account'):(red?'小红书':'微信公众号'),89,y-10,12,muted)
 text(account,89,y+10,17,ink,700)
}
function backdrop(en=false,about=false){
 let a=page(W,H);round(0,0,W,H,0,cream)
 c.save();c.scale(W/384,192/174);landscape();c.restore()
 if(about){
   text(en?'About SproutPaw':'关于芽团',23,48,en?23:29,green,700)
   text(en?'Desktop companion   ·   v4.3':'SproutPaw   ·   4.3',25,84,15,muted,700)
 }else{
   if(en)text('SproutPaw',23,43,30,green,700,'left',latin)
   else{
     text('芽团',23,42,32,green,700)
     text('SproutPaw',101,46,17,green,700,'left',latin)
   }
   round(200,34,34,19,10,'#fff8e2')
   text('4.3',217,44,12,green,700,'center',latin)
   text(en?'Move your mouse to lead the way.':'移动鼠标，带我去散步。',25,77,en?12.5:14,ink)
   text(en?'Scroll up or down to roll.':'上下滚动滚轮，陪我打个滚。',25,98,13,muted)
 }
 if(!about){
   text(en?'Breeds & coats':'品种与花色',21,213,15,ink,700)
   text(en?'Click a cat to switch':'点击头像即可切换',434,213,12,muted,500,'right')
   text(en?'Size':'大小',21,441,15,ink,700)
   text(en?'Pace':'步调',21,491,15,ink,700)
   round(21,606,414,1,0,hair)
 }else{
   text(en?'A kitten for your desktop':'桌面上的小伙伴',25,224,18,green,700)
   const intro=en?[
    'Choose from 12 breeds and coats. Your kitten follows the',
    'pointer, taps when you click and rolls when you scroll.',
    'Take a break and watch it stretch, groom or curl up for a nap.'
   ]:[
    '芽团是一只会追着鼠标跑的桌面小猫，有 12 款外观可选。',
    '轻点鼠标，它会伸爪回应。滚动滚轮，它会躺下打滚。',
    '你停下来休息时，它也会伸懒腰、舔爪，或抱着尾巴睡觉。'
   ]
   intro.forEach((s,i)=>text(s,25,257+24*i,en?13:13.6,ink))
   text(en?'Contact the author':'联系作者',25,356,18,green,700)
   round(24,386,408,132,15,'#fff',hair,1.1)
   round(43,451,370,1,0,hair)
   contact(419,false,en,'景同志');contact(485,true,en,'景同学')
   text(en?'Search for the exact name in each app.':'复制账号名，在对应平台搜索即可找到作者。',26,545,12.5,muted)
   text(en?'You can change sign-in startup in Settings.':'可在设置中选择是否随 Windows 登录自动启动。',26,574,12.5,muted)
   round(24,610,408,1,0,hair)
   text(en?'Runs offline. Your pointer history is never saved.':'离线运行，不记录鼠标轨迹。',228,635,12,muted,500,'center')
 }
 return a
}
function button(i,on,noKey=false,en=false){
 let [, ,w,h]=rects[i],a=page(w,h)
 if(i<count+7){
   round(1,1,w-2,h-2,i<count?12:10,on?(i<count?'#dff3dc':green):'#ffffff',on?green:'#dce3da',on?1.75:1)
   if(i<count){
     const name=en?englishNames[i]:coats[i].name
     c.drawImage(icon(i,96),en?0:3,en?5:3,en?40:44,en?40:44)
     const lines=name.split(' ')
     lines.forEach((s,j)=>text(s,en?65:68,25+(j-(lines.length-1)/2)*13+(on&&lines.length>1?2:0),en?11.6:13.25,on?green:ink,on?700:500,'center'))
     if(on){round(82,5,10,10,5,green);path('M84.5 10 l1.6 1.6 3 -3.3',null,'white',1.3)}
   }else text((en?['Mini','Normal','Large','XL','Relaxed','Brisk','Sprint']:['迷你','标准','大号','特大','悠闲','轻快','飞奔'])[i-count],w/2,h/2-.5,en?13:14,on?'white':muted,on?700:500,'center')
 }else if(i===count+7||i===count+8){
   const login=i===count+8
   round(0,0,w,h,0,cream)
   const title=login?(en?'Start when I sign in to Windows':'登录 Windows 时自动启动'):(en?'Hide in full screen':'全屏时自动隐藏')
   text(title,1,18.5,14,ink)
   if(login&&on===2)text(en?'Old path':'旧路径',351,18.5,12,'#975517',700,'right')
   if(login&&on===3){
     text(en?'Unavailable':'暂不可用',414,18.5,12,'#975517',700,'right')
     return a
   }
   on=on?1:0
   round(372,8,42,22,11,on?green:'#b8c4be');round(375+20*on,11,16,16,8,'white')
 }else if(i===count+9||i===count+14){
   round(0,0,w,h,17,green)
   if(i===count+9){
     path('M22 19 C20 15 23 13 26 16 C29 13 33 15 30 20 L26 24Z','#ffdc8a')
     for(let j=0;j<3;j++)round(19+5*j,j===1?9:11,3.7,4,2,'#ffdc8a')
     text(en?'Play':'逗一逗',43,17,14,'#fffdf3',700)
   }else{
     path('M26 11 L19 17 L26 23 M19 17 H32',null,'#ffdc8a',2)
     text(en?'Back':'返回设置',en?42:39,17,13,'#fffdf3',700)
   }
 }else if(i===count+10){
   text(en?(on?'Show cat':'Hide cat'):(on?'显示芽团':'隐藏芽团'),1,16,14,green,700)
   if(!noKey)text('Ctrl + Alt + M',78,17,12.5,muted,700,'left',latin)
 }else if(i===count+11){
   path('M19 11 H12 V23 H19 M17 17 H27 M23 13 L27 17 L23 21',null,muted,1.5)
   text(en?'Quit':'退出',37,16,14,muted)
 }else if(i===count+12){
   round(13,9,16,16,8,green);text('i',21,17,12,'white',700,'center',latin)
   text(en?'About':'关于',36,16,14,green,700)
 }else if(i===count+13){
   round(.75,.75,w-1.5,h-1.5,17,'#fffdf4','#c5d6bd',1.1)
   globe(19,17.5);text(en?'中文':'English',56,17,en?14:13,green,700,'center')
 }else{
   round(1,1,w-2,h-2,10,on?'#e4f4de':'#f3f8ed',on?'#a6c59e':'#d8e6d1')
   text(en?(on?'Copied':'Copy'):(on?'已复制':'复制'),w/2,h/2-.5,13,green,700,'center')
 }
 return a
}
module.exports={rects,backdrop,button,W,H,landscape,count}
