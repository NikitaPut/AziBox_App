import {starterProjects} from './presets.mjs';
import {encodeFrame,MAX_FRAMES,SIDE} from './protocol.mjs';
export const LIBRARY_KEY='azibox.library.matrix8.v1';
export const MAX_PROJECTS=50;
export function validateProject(p){
 if(!p||typeof p.id!=='string'||!/^p[0-9a-z-]+$/.test(p.id)||typeof p.name!=='string'||!p.name.trim()||p.name.length>40||!Array.isArray(p.frames)||p.frames.length<1||p.frames.length>MAX_FRAMES||!Number.isInteger(p.interval)||p.interval<100||p.interval>2000||!Number.isFinite(p.updatedAt))throw new Error('Файл рисунков повреждён. Сохранение остановлено, чтобы не потерять работы.');
 const frames=p.frames.map(frame=>{
 if(typeof frame==='string'&&[64,256,625].some(n=>frame.length===n*6)&&/^[0-9a-f]+$/i.test(frame))frame=Array.from({length:frame.length/6},(_,i)=>'#'+frame.slice(i*6,i*6+6));
 if(Array.isArray(frame)&&[256,625].includes(frame.length)){if(frame.some(c=>typeof c!=='string'||!/^#[0-9a-fA-F]{6}$/.test(c)))throw new Error('Повреждён старый кадр');const n=Math.sqrt(frame.length);return Array.from({length:SIDE*SIDE},(_,i)=>frame[Math.floor(Math.floor(i/SIDE)*n/SIDE)*n+Math.floor(i%SIDE*n/SIDE)]);}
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
