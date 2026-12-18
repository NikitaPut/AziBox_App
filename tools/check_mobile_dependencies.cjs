'use strict';
const assert=require('node:assert/strict');const path=require('node:path');const fs=require('node:fs');
const root=path.resolve(__dirname,'../mobile');const load=name=>require(require.resolve(name,{paths:[root]}));
(async()=>{
 const glob=load('glob');assert.ok(glob.sync('assets/*.png',{cwd:root}).length>0);assert.ok((await glob.glob('assets/*.png',{cwd:root})).length>0);
 const mm=load('minimatch');assert.ok(mm.minimatch('icon.png','*.png'));
 const size=load('image-size');const buffer=fs.readFileSync(path.join(root,'assets/icon.png'));const info=size.default(buffer);assert.ok(info.width>0&&info.height>0);
 const assets=require(path.join(root,'node_modules/metro/src/Assets.js'));const asset=await assets.getAssetData(path.join(root,'assets/icon.png'),'assets/icon.png',[],null,'/assets');assert.equal(asset.width,info.width);assert.equal(asset.height,info.height);assert.equal(assets.getAssetSize('png',buffer,'icon.png').width,info.width);
 const TestExclude=load('test-exclude');const exclude=new TestExclude({cwd:root,include:['src/**/*.tsx'],exclude:[]});assert.ok((await exclude.glob()).some(n=>n.endsWith('Games.tsx')));
 const spawn=load('cross-spawn');const result=spawn.sync(process.execPath,['-e','process.stdout.write("ok")'],{encoding:'utf8'});assert.equal(result.status,0);assert.equal(result.stdout,'ok');
 const edge=load('chromium-edge-launcher');assert.equal(typeof edge.launch,'function');assert.equal(typeof load('tar').x,'function');
 console.log('PASS: patched dependency APIs (glob sync/async, minimatch, image-size default, test-exclude, cross-spawn, Edge launcher, tar)');
})().catch(error=>{console.error(error);process.exitCode=1;});
