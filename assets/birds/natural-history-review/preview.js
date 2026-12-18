const sequences={blink:[[0,90],[1,100],[2,130],[1,80],[3,150]],tilt:[[0,100],[4,180],[5,650],[6,180],[7,100]],click:[[0,80],[4,180],[5,950],[6,180],[7,100]]};
let enlarged=false;
class Bird {
 constructor(id,file){this.id=id;this.canvas=document.getElementById(id);this.ctx=this.canvas.getContext('2d');this.frame=0;this.queue=[];this.paused=false;this.next=performance.now()+2500+Math.random()*3000;this.until=0;this.img=new Image();this.img.onload=()=>{this.loaded=true;this.draw()};this.img.onerror=()=>this.status('图片加载失败');this.img.src=file;
 this.canvas.onclick=()=>this.play('click');this.canvas.onkeydown=e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();this.play('click')}};
 document.querySelector('[data-for='+id+']').onclick=e=>{const action=e.target.dataset.action;if(!action)return;if(action==='pause'){this.paused=!this.paused;e.target.textContent=this.paused?'恢复随机动作':'暂停随机动作';this.next=performance.now()+3000}else this.play(action)};requestAnimationFrame(t=>this.tick(t));
 }
 status(text){document.getElementById(this.id+'-status').textContent=text}
 play(action){this.queue=sequences[action].map(x=>x.slice());this.until=0;this.status(action==='blink'?'轻轻眨眼':'转头看看你')}
 tick(t){if(document.hidden){this.next=t+3000;this.until=t+100}else if(this.queue.length&&t>=this.until){const [f,d]=this.queue.shift();this.frame=f;this.until=t+d;this.draw();if(!this.queue.length)this.next=t+d+3000+Math.random()*4000}else if(!this.queue.length&&t>=this.until&&this.frame!==0){this.frame=0;this.draw()}else if(!this.queue.length&&!this.paused&&t>this.next)this.play(Math.random()<.55?'blink':'tilt');if(!this.queue.length&&t>this.until+400)this.status(this.paused?'已暂停随机动作 · 可以点击互动':'安静陪伴');requestAnimationFrame(n=>this.tick(n))}
 draw(){if(!this.loaded)return;const c=this.ctx,w=this.img.width/4,h=this.img.height/2;const scale=(enlarged?.56:.34)*1024/h;const foot=this.id==='pixel'?[.43,.66]:[.64,.76];c.clearRect(0,0,560,760);c.imageSmoothingEnabled=true;c.imageSmoothingQuality='high';c.drawImage(this.img,this.frame%4*w,Math.floor(this.frame/4)*h,w,h,280-foot[0]*w*scale,(enlarged?650:424)-foot[1]*h*scale,w*scale,h*scale)}
}
const birds=[new Bird('pixel','upright.png'),new Bird('hand','relaxed.png')];
document.getElementById('both').onclick=()=>birds.forEach(b=>b.play('click'));
document.getElementById('theme').onclick=()=>document.body.classList.toggle('dark');
document.getElementById('zoom').onclick=()=>{enlarged=!enlarged;document.getElementById('zoom').textContent=enlarged?'恢复小尺寸':'放大检查高清细节';document.querySelectorAll('.stage').forEach(e=>e.style.height=enlarged?'430px':'320px');document.querySelectorAll('.window').forEach(e=>e.style.top=enlarged?'321px':'208px');birds.forEach(b=>{b.canvas.height=enlarged?760:540;b.canvas.style.height=enlarged?'380px':'270px';b.draw()})};
