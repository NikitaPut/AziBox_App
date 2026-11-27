export function floodFill(frame,start,color){
 const side=Math.sqrt(frame.length);if(!Number.isInteger(side)||start<0||start>=frame.length)return [...frame];
 const result=[...frame],target=frame[start];
 if(target===color)return result;
 const pending=[start];result[start]=color;
 while(pending.length){const i=pending.pop();for(const j of [i%side>0?i-1:-1,i%side<side-1?i+1:-1,i-side,i+side])if(j>=0&&j<frame.length&&result[j]===target){result[j]=color;pending.push(j);}}
 return result;
}
export function hsvHex(h,s,v){
 const c=v*s,x=c*(1-Math.abs((h/60)%2-1)),m=v-c;
 const rgb=h<60?[c,x,0]:h<120?[x,c,0]:h<180?[0,c,x]:h<240?[0,x,c]:h<300?[x,0,c]:[c,0,x];
 return '#'+rgb.map(n=>Math.round((n+m)*255).toString(16).padStart(2,'0')).join('');
}
export function hexHsv(hex){
 const [r,g,b]=[1,3,5].map(i=>parseInt(hex.slice(i,i+2),16)/255),v=Math.max(r,g,b),d=v-Math.min(r,g,b);
 const h=d===0?0:v===r?60*(((g-b)/d)%6):v===g?60*((b-r)/d+2):60*((r-g)/d+4);
 return [(h+360)%360,v===0?0:d/v,v];
}
