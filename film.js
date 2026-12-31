// Artwork and captions for the silent preview only. No sprite is animated here.
const {createCanvas,ImageData,Path2D}=require('@napi-rs/canvas'),fs=require('fs')
const w=960,h=540,a=createCanvas(w,h),c=a.getContext('2d')
const fd=fs.openSync('build/movie.bgra','r')
const tracks=fs.readFileSync('build/movie.txt','utf8').trim().split('\n').map(x=>x.split(' ').map(Number))
const themes=[
 ['#c8dfd8','#a4c3bf','#ffebbf','#224e48','布偶  /  滚轮互动'],
 ['#afceda','#cfdbde','#fff1cd','#304d5d','橘白  /  鼠标跟随'],
 ['#f2d9b9','#ebc6ad','#ffefd1','#714636','日常小动作'],
 ['#545771','#272d49','#bb96ad','#fff5dd','银斑  /  安静时光'],
 ['#fcf0d5','#e7e4cd','#fff8ed','#24554a','品种与花色']
]
const names=['布偶','橘白','银斑','英短蓝','暹罗','三花','奶牛','金渐层','缅因','孟加拉','波斯','孟买']
function path(g,d,f,s,b=1){
 let p=new Path2D(d);if(f){g.fillStyle=f;g.fill(p)}if(s){g.strokeStyle=s;g.lineJoin='round';g.lineWidth=b;g.stroke(p)}
}
function words(g,str,x,y,size,color,align='left',latin=false){
 g.font='700 '+size+'px '+(latin?'Nunito,Arial':'"Noto Sans CJK SC",sans-serif');g.textAlign=align;g.textBaseline='middle';g.fillStyle=color;g.fillText(str,x,y)
}
function scene(k){
 const b=createCanvas(w,h),g=b.getContext('2d'),t=themes[k]
 let fill=g.createLinearGradient(0,0,160,580);fill.addColorStop(0,t[0]);fill.addColorStop(1,t[1])
 g.fillStyle=fill;g.fillRect(0,0,w,h)
 const wash=g.createRadialGradient(807,116,5,810,100,687)
 wash.addColorStop(0,t[2]);wash.addColorStop(1,t[2]+'00')
 g.fillStyle=wash;g.fillRect(0,0,w,h)
 g.save();g.translate(300,150);g.rotate(-.93)
 for(let [x,wide,op] of [[48,102,.12],[174,162,.18],[360,130,.13],[-95,65,.10]]){
   const q=g.createLinearGradient(0,x-45,0,x+wide+45)
   q.addColorStop(0,'#ffffff00');q.addColorStop(.3,'#ffffff');q.addColorStop(.68,'#ffffff');q.addColorStop(1,'#ffffff00')
   g.globalAlpha=k===3?op*.23:op;g.fillStyle=q;g.fillRect(-1100,x-45,2000,wide+90)
 }
 g.restore()
 const y=k===4?27:42
 words(g,'芽团',34,y,25,t[3])
 words(g,'SproutPaw  4.3',98,y+2,18,t[3],'left',true)
 words(g,t[4],924,y,18,t[3],'right')
 return b
}
function cursor(g,x,y,press){
 g.save();g.translate(x,y);g.scale(.85,.85)
 if(press>=0&&press<22){
   g.save();g.strokeStyle='#fffdf3';g.lineWidth=2;g.globalAlpha=1-press/22
   g.beginPath();g.arc(0,0,8+press*1.36,0,2*Math.PI);g.stroke();g.restore()
 }
 g.shadowColor='#1f35384f';g.shadowBlur=4;g.shadowOffsetY=2
 path(g,'M0 0 L1 25 L7 19 L12 28 L17 25 L12 17 L21 16Z','#242934','#fff',2.15);g.restore()
}
function put(frame){
 let off=0
 while(off<frame.length)off+=fs.writeSync(1,frame,off,frame.length-off)
}
let bg,buf,rgba,img,ic,shot=-1
for(let [k,i,d,coat,x,y,mx,my] of tracks){
 if(k!==shot){
   shot=k;bg=scene(k);buf=Buffer.alloc(d*d*4);rgba=new Uint8ClampedArray(buf.length)
   img=createCanvas(d,d);ic=img.getContext('2d')
 }
 if((k!==2&&k!==4)||(k===2&&coat===8)||(k===4&&coat===0))c.drawImage(bg,0,0)
 if(fs.readSync(fd,buf,0,buf.length,null)!==buf.length)throw Error('Missing frame')
 for(let j=0;j<buf.length;j+=4){
   const alpha=buf[j+3],f=alpha===0?0:255/alpha
   rgba[j]=buf[j+2]*f;rgba[j+1]=buf[j+1]*f;rgba[j+2]=buf[j]*f;rgba[j+3]=alpha
 }
 ic.putImageData(new ImageData(rgba,d,d),0,0);c.drawImage(img,x-d/2,y-d/2)
 const ink=themes[k][3]
 if(k===4){
    words(c,names[coat],x,y+69,16,ink,'center')
    if(coat===11){
       fs.writeFileSync('build/family.png',a.toBuffer('image/png'))
       const still=a.data();for(let n=0;n<165;n++)put(still)
    }
    continue
 }
 if(k===2){
    words(c,names[coat],x,373,16,ink,'center')
    words(c,({8:'伸懒腰',3:'踩奶',10:'打哈欠',5:'歪头看'})[coat],x,408,24,ink,'center')
    if(coat!==5)continue
 }else{
    const label=k===0?(i<106?'滚轮向上  ·  贴地翻身':i<195?'滚轮向下  ·  反向滚回来':'右键  ·  挥挥爪'):k===1?(i<158?'追着鼠标跑':i<208?'中键  ·  轻轻一跳':i<245?'左键  ·  伸爪拍一拍':'摇动鼠标  ·  送你一颗心'):(i<46?'退后一点':i<160?'舔舔爪子':i<263?'打个哈欠':'抱尾入睡')
    if(k===1)cursor(c,mx,my,i>=232?i-232:i-160)
    if(k===0){
      cursor(c,mx,my,i-199)
      if(i>=25&&i<190){
         c.save();c.translate(mx+34,my+10+6*Math.sin(i*.22));if(i>=106)c.scale(1,-1)
         path(c,'M-7 -2 L0 -9 L7 -2 M0 -8 V9',null,ink,3);c.restore()
      }
    }
    words(c,label,480,485,23,ink,'center')
 }
 put(a.data())
}
fs.closeSync(fd)
