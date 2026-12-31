const {createCanvas,ImageData}=require('@napi-rs/canvas')
const data=require('fs').readFileSync('build/heads.bgra')
const coats=['布偶','橘白','银斑','英短蓝','暹罗','三花','奶牛','金渐层','缅因','孟加拉','波斯','孟买'].map(name=>({name}))
function icon(k,n){
 const base=createCanvas(256,256),dest=createCanvas(n,n)
 const bytes=new Uint8ClampedArray(4*256*256)
 for(let i=0,j=k*bytes.length;i<bytes.length;i+=4,j+=4){
   const a=data[j+3],f=a?255/a:0
   bytes[i]=data[j+2]*f;bytes[i+1]=data[j+1]*f;bytes[i+2]=data[j]*f;bytes[i+3]=a
 }
 base.getContext('2d').putImageData(new ImageData(bytes,256,256),0,0)
 const c=dest.getContext('2d');c.imageSmoothingQuality='high';c.drawImage(base,0,0,n,n)
 return dest
}
module.exports={icon,coats}
