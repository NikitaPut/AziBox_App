// Browser workflow integration against a strict local API fixture, not physical hardware.
import assert from 'node:assert/strict';
import {createServer} from 'node:http';
import {readFile,writeFile} from 'node:fs/promises';
import {fileURLToPath} from 'node:url';
const {chromium,webkit}=await import(process.env.AZIBOX_PLAYWRIGHT||'playwright');
const root=fileURLToPath(new URL('../',import.meta.url)),key='0123456789abcdef01234567',calls=[];
let state={game:'snake',side:8,active:false,paused:true,over:false,won:false,score:0,level:1,lives:3,pixels:'0'.repeat(64)};
const server=createServer(async(req,res)=>{try{
 const url=new URL(req.url,'http://localhost'),path=url.pathname;let body='';for await(const chunk of req)body+=chunk;
 const json=(code,data)=>{res.writeHead(code,{'Content-Type':'application/json'});res.end(JSON.stringify(data));};
 if(!path.startsWith('/v1/')){const source=path==='/'?'web/index.html':path==='/app.js'||path==='/style.css'?'web'+path:['/protocol.mjs','/library.mjs','/paint.mjs','/presets.mjs'].includes(path)?'mobile/src'+path:null;if(!source){res.writeHead(404).end();return;}res.writeHead(200,{'Content-Type':path.endsWith('css')?'text/css':path==='/'?'text/html':'text/javascript'});res.end(await readFile(root+source));return;}
 if(path==='/v1/pair/start')return json(200,{nonce:123});
 if(path==='/v1/pair/status'){if(url.searchParams.get('nonce')!=='123')return json(410,{});res.setHeader('Set-Cookie',`azibox=${key}; Path=/; HttpOnly; SameSite=Strict`);return json(200,{v:2,id:'abc123',ssid:'AziBox-abc123',host:'192.168.4.1',password:'azibox888',key});}
 if(path==='/v1/browser'){if(req.headers['x-azibox-key']!==key)return json(401,{});res.setHeader('Set-Cookie',`azibox=${key}; Path=/; HttpOnly; SameSite=Strict`);return json(200,{ok:true});}
 if(req.headers['x-azibox-client']!=='web'||!req.headers.cookie?.includes('azibox='+key))return json(401,{});
 calls.push({path,query:url.search,body});
 if(path==='/v1/state')return json(200,{api:1,id:'abc123',frameSide:8,led:false});
 if(path==='/v1/frame'){assert.match(body,/^[a-f0-9]{384}$/);return json(200,{ok:true});}
 if(path==='/v1/game/save'){state.paused=true;return json(200,{v:1,game:state.game,data:'aabb'});}
 if(path==='/v1/game/load'){assert.equal(body,'aabb');state.paused=true;return json(200,state);}
 if(path==='/v1/game'){const action=url.searchParams.get('action');if(action==='start')state={...state,game:url.searchParams.get('name'),active:true,paused:false};if(action==='pause')state.paused=true;if(action==='resume')state.paused=false;if(action==='stop')state.active=false;return json(200,state);}
 return json(200,{ok:true});
 }catch(e){res.writeHead(500).end(String(e));}});
await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));const origin=`http://127.0.0.1:${server.address().port}`;
const engine=process.env.AZIBOX_BROWSER==='webkit'?webkit:chromium;
const browser=await engine.launch(process.env.AZIBOX_BROWSER==='webkit'?{headless:true,...(process.env.AZIBOX_WEBKIT?{executablePath:process.env.AZIBOX_WEBKIT}:{})}:{headless:true,executablePath:process.env.AZIBOX_CHROMIUM||'/usr/bin/chromium-browser',args:['--no-sandbox','--disable-gpu','--disable-dev-shm-usage']});
try{
 const context=await browser.newContext({viewport:{width:390,height:844},hasTouch:true,isMobile:true});const page=await context.newPage(),errors=[];page.on('pageerror',e=>errors.push(String(e)));page.on('dialog',d=>d.accept());
 await page.goto(origin+'/#'+key);await page.getByText('Бокс подключён',{exact:true}).waitFor();assert.equal(new URL(page.url()).hash,'');assert.equal(await page.evaluate(()=>document.cookie),'');assert.equal((await context.cookies())[0].httpOnly,true);
 assert.equal(await page.locator('#library .work').count(),8);
 await page.locator('#projectName').fill('Моя анимация');await page.locator('#drawing').click({position:{x:30,y:30}});await page.locator('#fill').click();await page.locator('#drawing').click({position:{x:100,y:100}});await page.locator('#addFrame').click();await page.locator('#saveProject').click();await page.getByText('Работа сохранена в этом браузере',{exact:true}).waitFor();
 await page.locator('#storeDrawing').click();await page.getByText('Работа сохранена в боксе и запущена',{exact:true}).waitFor();assert.equal(calls.filter(c=>c.path==='/v1/frame').length,2);assert.ok(calls.some(c=>c.path==='/v1/play'&&c.query.includes('persist=1')));
 const exported=page.waitForEvent('download');await page.locator('#exportProject').click();assert.match((await exported).suggestedFilename(),/json$/);
 await page.locator('#library .work').filter({hasText:'Ракета'}).getByRole('button',{name:'Удалить',exact:true}).click();await page.waitForFunction(()=>!document.getElementById('library').textContent.includes('Ракета'));
 await page.reload();await page.getByText('Бокс подключён',{exact:true}).waitFor();assert.equal(await page.locator('#library .work').count(),8);assert.equal(await page.getByText('Ракета',{exact:true}).count(),0);
 await page.getByRole('button',{name:'Написать',exact:true}).click();await page.locator('#textValue').fill('Привет, бокс!');await page.locator('#sendText').click();await page.getByText('Сообщение сохранено в боксе',{exact:true}).waitFor();assert.ok(calls.some(c=>c.path==='/v1/text'&&c.body==='Привет, бокс!'));
 await page.getByRole('button',{name:'Свет',exact:true}).click();await page.locator('#sendLight').click();await page.getByText('Цвет применён',{exact:true}).waitFor();
 await page.locator('#mirror').selectOption('1');await page.locator('#zigzag').selectOption('0');await page.locator('#layout').click();await page.getByText('Положение матрицы сохранено',{exact:true}).waitFor();assert.ok(calls.some(c=>c.path==='/v1/layout'&&c.query.includes('mirror=1')&&c.query.includes('zigzag=0')));
 await page.locator('#layoutTest').click();await page.getByText('Проверка на 30 секунд: красная линия сверху, зелёная слева, стрелка вправо',{exact:true}).waitFor();assert.ok(calls.some(c=>c.path==='/v1/layout/test'));
 if(process.env.AZIBOX_SCREENSHOTS)await page.screenshot({path:process.env.AZIBOX_SCREENSHOTS+'/light-'+(process.env.AZIBOX_BROWSER||'chromium')+'.png',fullPage:true});
 await page.getByRole('button',{name:'Играть',exact:true}).click();for(const name of ['snake','tetris','arkanoid','air','tanks','runner']){await page.locator('#gameName').selectOption(name);await page.locator('#startGame').click();await page.waitForFunction(n=>document.getElementById('score').textContent.includes(n),{snake:'Змейка',tetris:'Тетрис',arkanoid:'Арканоид',air:'Воздушные битвы',tanks:'Battle City',runner:'Lode Runner'}[name]);for(const dir of ['3','1']){const before=calls.length;await page.locator(`[data-dir="${dir}"]`).click();await page.waitForFunction(()=>!document.querySelector('[data-dir="1"]').disabled);assert.ok(calls.slice(before).some(c=>c.query.includes('action=input')&&c.query.includes('dir='+dir)),name+' direction '+dir);}
 await page.locator('#stopGame').click();await page.waitForTimeout(100);}
 await page.locator('#startGame').click();await page.waitForTimeout(150);await page.locator('[data-dir="1"]').dispatchEvent('click',{detail:0});await page.locator('#saveGame').click();await page.getByText('Партия сохранена в этом браузере',{exact:true}).waitFor();await page.locator('#loadGame').click();await page.getByText('Партия загружена. Нажмите «Пауза / продолжить».',{exact:true}).waitFor();assert.ok(calls.some(c=>c.path==='/v1/game/load'));
 for(const width of [320,390,768,1280]){await page.setViewportSize({width,height:900});assert.ok(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),`overflow at ${width}`);}
 assert.deepEqual(errors,[]);await context.clearCookies();await page.reload();await page.getByText('Подтверди подключение: нажми «Это мой бокс» и коснись его сенсора.',{exact:true}).waitFor();assert.equal(await page.locator('#startGame').isDisabled(),true);assert.equal(await page.locator('#gameCanvas').count(),0);await page.locator('#pairBox').click();await page.getByText('Бокс подключён',{exact:true}).waitFor();
 if(process.env.AZIBOX_AXE){
  const {default:AxeBuilder}=await import(process.env.AZIBOX_AXE);const results=[];
  for(const name of ['Рисовать','Играть','Написать','Свет']){await page.getByRole('button',{name,exact:true}).click();const result=await new AxeBuilder({page}).withTags(['wcag2a','wcag2aa','wcag21a','wcag21aa']).analyze();results.push({section:name,violations:result.violations});}
  await writeFile(process.env.AZIBOX_AXE_REPORT,JSON.stringify(results,null,2));
  assert.equal(results.reduce((n,r)=>n+r.violations.length,0),0,'Accessibility violations detected; see saved report');
 }
 console.log('PASS: browser auth, reload, 8x8 editor, fill, 2-frame upload, local library/deletion, export, text/light, six games, game save/load, 4 viewports, expired auth');
}finally{await browser.close();await new Promise(resolve=>server.close(resolve));}
