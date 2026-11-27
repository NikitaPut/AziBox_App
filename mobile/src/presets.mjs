// Native pixel art at 25×25; no screenshots, grid lines or watermarks.
const S=25, bg='#10233b';
function canvas(){return Array(S*S).fill(bg);}
function rect(f,x,y,w,h,c){for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)if(i>=0&&j>=0&&i<S&&j<S)f[j*S+i]=c;}
function ellipse(f,x,y,rx,ry,c){for(let j=0;j<S;j++)for(let i=0;i<S;i++)if(((i-x)/rx)**2+((j-y)/ry)**2<=1)f[j*S+i]=c;}
const ink='#211b21',brown='#b98350',light='#e7be85',red='#ed3348',white='#fff4dc';
function hat(f,x,y){rect(f,x,y,9,3,red);rect(f,x+2,y-2,5,2,red);rect(f,x-1,y+3,11,2,white);rect(f,x+8,y,3,2,white);}
function capy(coin=0){const f=canvas();ellipse(f,12,17,10,6,ink);ellipse(f,12,16,9,6,brown);rect(f,14,7,8,10,ink);rect(f,14,8,7,9,brown);rect(f,19,6,3,3,ink);rect(f,19,7,2,2,brown);rect(f,17,11,2,2,ink);rect(f,18,11,1,1,white);rect(f,21,15,2,1,ink);rect(f,5,21,4,2,ink);rect(f,15,21,4,2,ink);rect(f,4,15,2,4,light);ellipse(f,12,5-coin,3,3,'#724317');ellipse(f,12,5-coin,2,2,'#ffca42');return f;}
function bison(blink=false){const f=canvas();ellipse(f,12,12,10,10,ink);ellipse(f,12,12,9,9,light);rect(f,2,5,2,6,ink);rect(f,21,5,2,6,ink);rect(f,3,4,2,3,white);rect(f,20,4,2,3,white);rect(f,11,2,3,7,'#783c20');rect(f,9,7,7,2,'#783c20');rect(f,10,9,5,1,'#783c20');rect(f,11,10,3,1,'#783c20');rect(f,12,11,1,1,'#783c20');ellipse(f,12,16,7,4,'#824721');rect(f,6,13,3,blink?1:3,ink);rect(f,16,13,3,blink?1:3,ink);if(!blink){rect(f,7,13,1,1,white);rect(f,17,13,1,1,white);}rect(f,8,17,9,2,'#554b3b');rect(f,10,18,1,1,ink);rect(f,14,18,1,1,ink);rect(f,5,21,5,2,ink);rect(f,15,21,5,2,ink);return f;}
function astronaut(step=0){const f=canvas();rect(f,5,10,4,10,ink);rect(f,6,11,2,8,'#a71938');ellipse(f,14,13,7,9,ink);ellipse(f,14,13,6,8,red);rect(f,10,20,4,3,ink);rect(f,16,20-step,4,3,ink);rect(f,11,9,10,6,ink);rect(f,12,10,8,4,'#689bcb');rect(f,13,10,5,1,'#dbf5ff');hat(f,8,4);return f;}
function deer(blink=false){const f=canvas();rect(f,5,2,1,7,ink);rect(f,2,3,4,1,ink);rect(f,3,1,1,3,ink);rect(f,19,2,1,7,ink);rect(f,19,3,4,1,ink);rect(f,21,1,1,3,ink);ellipse(f,4,11,4,3,ink);ellipse(f,20,11,4,3,ink);ellipse(f,4,11,3,2,light);ellipse(f,20,11,3,2,light);ellipse(f,12,15,9,8,ink);ellipse(f,12,15,8,7,brown);ellipse(f,12,19,5,3,white);rect(f,7,13,3,blink?1:4,ink);rect(f,15,13,3,blink?1:4,ink);if(!blink){rect(f,7,13,1,1,white);rect(f,15,13,1,1,white);}ellipse(f,12,17,2,2,red);hat(f,10,6);return f;}
function chomper(open=true){const f=canvas();ellipse(f,13,15,9,9,ink);ellipse(f,13,15,8,8,'#ffe13c');if(open){for(let y=10;y<21;y++)for(let x=14;x<25;x++)if(Math.abs(y-15)<(x-13)*.65)f[y*S+x]=bg;}else rect(f,15,15,9,1,ink);rect(f,13,10,1,2,ink);hat(f,4,4);return f;}
export function starterProjects(){
 const entries=[['capy','Капибара с монеткой',[capy()]],['bison','Бизон',[bison()]],['astronaut','Космонавт в шапке',[astronaut()]],['deer','Новогодний олень',[deer()]],['chomper','Жёлтый обжора',[chomper()]],['capy-animation','Прыгающая монетка',[capy(0),capy(1),capy(2),capy(1)]],['deer-animation','Олень подмигивает',[deer(),deer(),deer(true),deer()]],['chomper-animation','Обжора жуёт',[chomper(true),chomper(false)]]];
 return entries.map(([id,name,frames])=>({id:`pbase-${id}`,name,frames,interval:250,updatedAt:0}));
}
