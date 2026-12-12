// Hand-drawn sprites for the actual 8x8 matrix.
const colors={'.':'#000000',r:'#ff2040',y:'#ffcc00',w:'#ffffff',b:'#2080ff',g:'#20e070'};
const sprite=rows=>rows.join('').split('').map(c=>colors[c]);
const heart=sprite(['........','.rr..rr.','rrrrrrrr','rrrrrrrr','.rrrrrr.','..rrrr..','...rr...','........']);
const smile=sprite(['..yyyy..','.yyyyyy.','yy.yy.yy','yyyyyyyy','y.yyyy.y','yy....yy','.yyyyyy.','..yyyy..']);
const star=sprite(['...yy...','...yy...','.yyyyyy.','..yyyy..','.yyyyyy.','.yy..yy.','yy....yy','........']);
const ship=sprite(['...ww...','...ww...','..wbbw..','..wbbw..','.wwwwww.','wwwwwwww','...rr...','..r..r..']);
const blink=smile.map((c,i)=>[18,21].includes(i)?'#ffcc00':c);
export function starterProjects(){return [
 ['heart','Сердце',[heart]],['smile','Улыбка',[smile]],['star','Звезда',[star]],['ship','Ракета',[ship]],
 ['pulse','Сердце бьётся',[heart,heart.map(c=>c==='#000000'?c:'#801020'),heart]],
 ['wink','Подмигивание',[smile,smile,blink,smile]],
 ['flight','Полёт ракеты',[ship,ship.map((c,i)=>i>=48?(c==='#000000'?'#ff6000':'#000000'):c)]],
 ['rainbow','Радуга',[0,1,2,3].map(shift=>Array.from({length:64},(_,i)=>['#ff2040','#ffcc00','#20e070','#2080ff'][(Math.floor(i/8)+shift)%4]))]
 ].map(([id,name,frames])=>({id:'pbase8-'+id,name,frames,interval:250,updatedAt:0}));}
