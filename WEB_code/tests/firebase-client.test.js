import test from 'node:test';
import assert from 'node:assert/strict';
import { connectFirebase } from '../public/firebase-client.js';

function fakeSdk() {
  const listeners = [];
  const dbSDK = {
    getDatabase: () => ({}), ref: (_, path) => ({ path }),
    query: (target, ...options) => ({ ...target, options }),
    orderByChild: key => ['order',key], startAt: n => ['start',n], endBefore: n => ['end',n], limitToLast: n => ['limit',n],
    onValue: (target, callback, error) => {
      const subscription = { ...target, callback, error, stopped: false }; listeners.push(subscription);
      return () => { subscription.stopped = true; };
    },
    get: () => { throw new Error('Public mode must not read roles'); }
  };
  return { listeners, sdk: [{ getApps: () => [], initializeApp: () => ({}) }, dbSDK, null] };
}

test('public connection subscribes without auth SDK, credentials or roles and cleans up', async () => {
  const { sdk, listeners } = fakeSdk(), patches = [];
  const connection = await connectFirebase({ range:{start:100,end:200}, onState:p=>patches.push(p), onError:e=>{throw e;} },sdk);
  assert.equal(patches[0].account.role,'public');
  assert.equal(listeners.length,4);
  assert.ok(!listeners.some(l=>l.path.includes('roles')));
  const events = listeners.find(l=>l.path.includes('/events/'));
  const stamp = 1796433300000;
  events.callback({ size:1, forEach: fn=>fn({key:'card-01',val:()=>({timestamp:stamp,type:'access_denied',uid:'DEADBEEF'})}) });
  assert.equal(patches.at(-1).events[0].uid,'DEADBEEF');
  assert.equal(patches.at(-1).loading,false);
  connection.setRange({start:200,end:300});
  assert.equal(events.stopped,true);
  const count = patches.length;
  events.callback({size:0,forEach:()=>{}});
  assert.equal(patches.length,count,'old range callbacks must not replace current data');
  await connection.signOut();
  assert.ok(listeners.every(l=>l.stopped));
});

test('public permission errors clear loading and report failure instead of inventing data', async () => {
  const { sdk, listeners } = fakeSdk(), patches = [], errors = [];
  const connection = await connectFirebase({range:{start:100,end:200},onState:p=>patches.push(p),onError:e=>errors.push(e)},sdk);
  const error = new Error('permission_denied');
  listeners.find(l=>l.path.includes('/events/')).error(error);
  assert.equal(patches.at(-1).loading,false);
  assert.deepEqual(patches.at(-1).events,[]);
  assert.deepEqual(errors,[error]);
  connection.stop();
});
