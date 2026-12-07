// Local QA using an already-installed Chrome and Node's built-in WebSocket.
import { spawn } from 'node:child_process';
import { mkdir, writeFile, readdir, readFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import assert from 'node:assert/strict';

const root = fileURLToPath(new URL('../', import.meta.url));
const output = path.join(root, 'test-artifacts');
await mkdir(output, { recursive: true });
const downloads = path.join(output, `downloads-${Date.now()}`);
await mkdir(downloads, { recursive: true });
const pause = ms => new Promise(r => setTimeout(r, ms));
async function until(fn, label, ms = 15000) {
  const start = Date.now();
  while (Date.now() - start < ms) { const value = await fn(); if (value) return value; await pause(100); }
  throw new Error(`Timed out: ${label}`);
}
const server = spawn(process.execPath, ['scripts/serve.js'], { cwd: root, env: { ...process.env, PORT: '8089' }, windowsHide: true, stdio: ['ignore','pipe','pipe'] });
let serverReady = false;
server.stdout.on('data', b => { if (b.toString().includes('http://')) serverReady = true; });
server.stderr.on('data', b => process.stderr.write(b));
let chrome, ws;
const errors = [];
try {
  await until(() => serverReady, 'local server');
  const response = await fetch('http://127.0.0.1:8089'); assert.equal(response.status, 200);
  const chromePath = process.env.CHROME_PATH || 'C:/Program Files/Google/Chrome/Application/chrome.exe';
  chrome = spawn(chromePath, ['--headless=new','--disable-gpu','--no-first-run','--no-default-browser-check','--remote-debugging-port=0',`--user-data-dir=${path.join(output,'chrome-profile')}`, 'about:blank'], { windowsHide:true, stdio:['ignore','pipe','pipe'] });
  let socketUrl = '', chromeError;
  chrome.on('error', e => chromeError = e);
  chrome.stderr.on('data', b => { const match = b.toString().match(/DevTools listening on (ws:\/\/[^\s]+)/); if (match) socketUrl = match[1]; });
  await until(() => { if (chromeError) throw chromeError; return socketUrl; }, 'Chrome debug connection');
  ws = new WebSocket(socketUrl);
  await new Promise((resolve,reject) => { ws.addEventListener('open',resolve,{once:true}); ws.addEventListener('error',reject,{once:true}); });
  let sequence = 0; const pending = new Map();
  ws.addEventListener('message', e => {
    const message = JSON.parse(e.data);
    if (message.id && pending.has(message.id)) {
      const { resolve, reject, timeout } = pending.get(message.id); pending.delete(message.id); clearTimeout(timeout);
      message.error ? reject(new Error(JSON.stringify(message.error))) : resolve(message.result);
    }
    if (message.method === 'Runtime.exceptionThrown') errors.push(message.params.exceptionDetails.exception?.description || message.params.exceptionDetails.text);
  });
  function send(method, params = {}, sessionId) {
    const id = ++sequence;
    return new Promise((resolve,reject) => {
      const timeout = setTimeout(() => { pending.delete(id); reject(new Error(`CDP timeout: ${method}`)); },15000);
      pending.set(id,{resolve,reject,timeout}); ws.send(JSON.stringify({id,method,params,...(sessionId ? {sessionId} : {})}));
    });
  }
  const { targetId } = await send('Target.createTarget',{url:'about:blank'});
  const { sessionId } = await send('Target.attachToTarget',{targetId,flatten:true});
  const page = (method,params) => send(method,params,sessionId);
  async function evaluate(expression) {
    const value = await page('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true});
    if (value.exceptionDetails) throw new Error(value.exceptionDetails.exception?.description || 'Page evaluation failed');
    return value.result.value;
  }
  await page('Runtime.enable'); await page('Page.enable');
  await send('Browser.setDownloadBehavior',{behavior:'allow',downloadPath:downloads});
  await page('Emulation.setDeviceMetricsOverride',{width:1440,height:1100,deviceScaleFactor:1,mobile:false});
  await page('Page.navigate',{url:'http://127.0.0.1:8089/?demo=1'});
  await until(async () => (await evaluate(`document.querySelector('#stat-granted')?.textContent`))?.match(/^\d/), 'dashboard render');
  assert.equal(await evaluate(`document.querySelector('#mode-badge').textContent`),'Mô phỏng');
  assert.equal(await evaluate(`document.querySelector('#device-badge').textContent`),'Online');
  await evaluate(`document.querySelector('#week-button').click()`);
  assert.ok(Number(await evaluate(`document.querySelector('#stat-granted').textContent`)) > 50);
  async function screenshot(name) {
    const { data } = await page('Page.captureScreenshot',{format:'png',captureBeyondViewport:false});
    await writeFile(path.join(output,name),Buffer.from(data,'base64'));
  }
  await screenshot('desktop-overview.png');
  await evaluate(`location.hash = 'history'`);
  await until(() => evaluate(`document.querySelector('#view-history').hidden === false`),'history navigation');
  await evaluate(`document.querySelector('#type-filter').value='access_denied';document.querySelector('#type-filter').dispatchEvent(new Event('change'))`);
  assert.ok(await evaluate(`[...document.querySelectorAll('#history-rows tr')].every(r => r.textContent.includes('Thẻ bị từ chối'))`));
  await evaluate(`document.querySelector('#search-input').value='DOESNOTEXIST';document.querySelector('#search-input').dispatchEvent(new Event('input'))`);
  assert.ok(await evaluate(`document.querySelector('#history-rows').textContent.includes('Không có sự kiện')`));
  await evaluate(`document.querySelector('#search-input').value='';document.querySelector('#search-input').dispatchEvent(new Event('input'));document.querySelector('#type-filter').value='all';document.querySelector('#type-filter').dispatchEvent(new Event('change'))`);
  assert.equal(await evaluate(`document.querySelector('#history-rows').rows.length`),10);
  await evaluate(`document.querySelector('#next-button').click()`);
  assert.ok(await evaluate(`document.querySelector('#page-summary').textContent.includes('Trang 2/')`));
  await screenshot('desktop-history.png');
  await evaluate(`document.querySelector('#export-button').click()`);
  const downloaded = await until(async () => (await readdir(downloads)).find(n => n.endsWith('.xlsx')), 'Excel download');
  const xlsx = await readFile(path.join(downloads,downloaded)); assert.equal(xlsx.readUInt32LE(0),0x04034B50);
  console.log(`Excel downloaded: ${downloaded} (${xlsx.length} bytes)`);
  await evaluate(`document.querySelector('#date-from').value='2026-12-10';document.querySelector('#date-to').value='2026-12-01';document.querySelector('#filters').dispatchEvent(new Event('submit',{cancelable:true}))`);
  assert.equal(await evaluate(`document.querySelector('#error-banner').hidden`),false);
  assert.equal(await evaluate(`document.querySelector('#export-button').disabled`),true);
  await evaluate(`document.querySelector('#today-button').click();location.hash='users'`);
  await until(() => evaluate(`document.querySelector('#view-users').hidden === false`),'users navigation');
  assert.equal(await evaluate(`document.querySelector('#user-rows').rows.length`),3);
  // Data is inserted as text, never interpreted as HTML.
  await evaluate(`import('./model.js').then(m => {window.qaMalicious=m.normalizeEvent('x',{timestamp:Date.now(),type:'access_granted',uid:'A125E500',name:'<img src=x onerror=alert(1)>'});})`);
  assert.equal(await evaluate(`window.qaMalicious.name`),'<img src=x onerror=alert(1)>');
  await evaluate(`location.hash='overview'`);
  await until(() => evaluate(`document.querySelector('#view-overview').hidden === false`),'overview navigation');
  await evaluate(`document.querySelector('#toast').hidden=true`);
  await page('Emulation.setDeviceMetricsOverride',{width:390,height:844,deviceScaleFactor:1,mobile:true});
  await screenshot('mobile-overview.png');
  assert.equal(await evaluate(`document.documentElement.scrollWidth <= window.innerWidth`),true);
  await evaluate(`document.querySelector('#sample-button').click()`);
  assert.ok(await evaluate(`document.querySelector('#toast').textContent.includes('mô phỏng')`));
  await page('Emulation.setDeviceMetricsOverride',{width:1440,height:1100,deviceScaleFactor:1,mobile:false});
  await page('Page.navigate',{url:'http://127.0.0.1:8089'});
  try {
    await until(() => evaluate(`document.querySelector('#account-role')?.textContent === 'Không cần đăng nhập' && document.querySelector('#sync-label')?.textContent.includes('Đồng bộ') && !document.querySelector('#sync-label')?.textContent.includes('Chưa nhận')`),'public Firebase sync',30000);
  } catch (error) {
    console.log('Public Firebase diagnostics:', await evaluate(`JSON.stringify({error:document.querySelector('#error-banner').textContent,account:document.querySelector('#account-name').textContent,sync:document.querySelector('#sync-label').textContent,device:document.querySelector('#connection-description').textContent})`));
    await screenshot('firebase-public-error.png');
    throw error;
  }
  assert.equal(await evaluate(`document.querySelector('#mode-badge').textContent`),'Dữ liệu thật');
  assert.equal(await evaluate(`document.querySelector('#login-dialog').open`),false);
  assert.equal(await evaluate(`document.querySelector('#logout-button').hidden`),true);
  assert.equal(await evaluate(`document.querySelector('#error-banner').hidden`),true);
  await screenshot('firebase-public.png');
  assert.deepEqual(errors,[]);
  console.log('Browser QA passed: desktop/mobile, filters, Excel and real public Firebase sync without authentication.');
  await send('Browser.close');
} finally {
  ws?.close(); chrome?.kill(); server.kill();
}
