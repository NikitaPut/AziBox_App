export interface Project {id:string;name:string;frames:string[][];interval:number;updatedAt:number}
export const LIBRARY_KEY:string;
export const MAX_PROJECTS:number;
export function decodeLibrary(raw:string|null):Project[];
export function validateProject(p:unknown):Project;
export function putProject(projects:Project[],project:Project):Project[];
export function writeLibrary(storage:{setItem(key:string,value:string):Promise<void>},projects:Project[]):Promise<void>;

export function withStarters(projects:Project[]):Project[];
