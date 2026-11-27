import {starterProjects} from './presets.mjs';
import {encodeFrame,MAX_FRAMES,SIDE} from './protocol.mjs';
export const LIBRARY_KEY='azibox.library.v1';
export const MAX_PROJECTS=50;
export function validateProject(p){
 if(!p||typeof p.id!=='string'||!/^p[0-9a-z-]+$/.test(p.id)||typeof p.name!=='string'||!p.name.trim()||p.name.length>40||!Array.isArray(p.frames)||p.frames.length<1||p.frames.length>MAX_FRAMES||!Number.isInteger(p.interval)||p.interval<100||p.interval>2000||!Number.isFinite(p.updatedAt))throw new Error('Файл рисунков повреждён. Сохранение остановлено, чтобы не потерять работы.');
 const frames=p.frames.map(frame=>{
 if(typeof frame==='string'&&frame.length===SIDE*SIDE*6&&/^[0-9a-f]+$/i.test(frame))frame=Array.from({length:SIDE*SIDE},(_,i)=>'#'+frame.slice(i*6,i*6+6));
 if(Array.isArray(frame)&&frame.length===256){if(frame.some(c=>typeof c!=='string'||!/^#[0-9a-fA-F]{6}$/.test(c)))throw new Error('Повреждён старый кадр');const result=Array(SIDE*SIDE).fill('#000000');const offset=Math.floor((SIDE-16)/2);for(let y=0;y<16;y++)for(let x=0;x<16;x++)result[(y+offset)*SIDE+x+offset]=frame[y*16+x];return result;}
 encodeFrame(frame);return [...frame];});
 return {id:p.id,name:p.name,frames,interval:p.interval,updatedAt:p.updatedAt};
}
export function decodeLibrary(raw){
 if(raw===null)return [];
 const doc=JSON.parse(raw);
 if(![1,2].includes(doc?.v)||!Array.isArray(doc.projects)||doc.projects.length>MAX_PROJECTS)throw new Error('Не удалось прочитать библиотеку рисунков');
 const projects=doc.projects.map(validateProject);
 if(new Set(projects.map(p=>p.id)).size!==projects.length)throw new Error('Повторяющиеся записи в библиотеке');
 return projects;
}
export function putProject(projects,project){
 const p=validateProject(project);const next=[p,...projects.filter(x=>x.id!==p.id)];
 if(next.length>MAX_PROJECTS)throw new Error('В библиотеке уже 50 работ. Удалите ненужную работу.');
 return next;
}
export async function writeLibrary(storage,projects){
 const value=JSON.stringify({v:2,projects:projects.map(p=>{const valid=validateProject(p);return {...valid,frames:valid.frames.map(encodeFrame)};})});
 if(projects.length>MAX_PROJECTS)throw new Error('Библиотека переполнена');
 await storage.setItem(LIBRARY_KEY,value);
}

export function withStarters(projects){const ids=new Set(projects.map(p=>p.id));return [...projects,...starterProjects().filter(p=>!ids.has(p.id)).slice(0,MAX_PROJECTS-projects.length)];}
