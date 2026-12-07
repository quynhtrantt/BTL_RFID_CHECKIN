import test from 'node:test';
import assert from 'node:assert/strict';
import { vnDate, dayStart, dateRange, normalizeEvent, filterEvents, summarize, hourlyBuckets, deviceOnline, paginate, DAY_MS } from '../public/model.js';
import { createDemo } from '../public/demo.js';
import { createWorkbook } from '../public/xlsx.js';

const start = dayStart('2026-12-05');
const event = (id, type, more = {}) => normalizeEvent(id, { timestamp: start + 3600000, type, uid: 'a1:25:e5:00', ...more });

test('Vietnam calendar boundary, inclusive end date and leap-date validation', () => {
  assert.equal(vnDate(Date.parse('2026-12-04T17:00:00Z')), '2026-12-05');
  assert.equal(start, Date.parse('2026-12-04T17:00:00Z'));
  assert.deepEqual(dateRange('2026-12-05', '2026-12-05'), { start, end: start + DAY_MS });
  assert.ok(Number.isNaN(dayStart('2026-02-30')));
  assert.throws(() => dateRange('2026-12-06', '2026-12-05'));
  assert.throws(() => dateRange('2026-01-01', '2026-03-01'));
});

test('events validate timestamp units and UID, preserve rejected unknown cards', () => {
  assert.equal(event('1','access_granted').uid, 'A125E500');
  assert.equal(event('1','access_denied', { uid: '0123456789ABCD' }).uid, '0123456789ABCD');
  assert.equal(event('1','access_granted', { uid: '0123456789ABCD' }), null);
  assert.equal(event('1','access_granted', { timestamp: 1796432400 }), null);
  assert.equal(event('1','not-supported'), null);
  assert.equal(event('1','access_denied', { uid: 'no card' }), null);
  assert.equal(event('1','button_open', { uid: undefined }).uid, '');
  assert.equal(event('1','access_denied', { openedAt: start + 3600300 }).openedAt, null);
  assert.equal(event('1','access_granted', { openedAt: start - 1 }).openedAt, null);
});

test('filter includes local start, excludes following midnight, searches normalized UID and type', () => {
  const values = [event('a','access_granted', { timestamp: start, name: 'Người dùng 01' }), event('b','access_denied'), event('c','button_open'), event('d','access_granted', { timestamp: start + DAY_MS })];
  const range = dateRange('2026-12-05','2026-12-05');
  assert.equal(filterEvents(values, range).length, 3);
  assert.equal(filterEvents(values, { ...range, search: 'A1:25:E5:00', type: 'access_granted' }).length, 1);
  assert.equal(filterEvents(values, { ...range, search: 'người dùng' }).length, 1);
  assert.equal(filterEvents(values, { ...range, type: 'button_open' }).length, 1);
});

test('statistics count unique accepted cards without treating button opens as people', () => {
  const values = [event('a','access_granted', { openedAt: start + 3600320 }), event('b','access_granted'), event('c','access_denied'), event('d','button_open')];
  assert.deepEqual(summarize(values), { granted: 2, denied: 1, buttons: 1, unique: 1, cardOpenings: 1 });
  const buckets = hourlyBuckets(values);
  assert.deepEqual(buckets[1], { hour:1, granted:2, denied:1, buttons:1 });
});

test('device status uses heartbeat, handles missing, stale, and implausible future values', () => {
  assert.equal(deviceOnline(start, start + 45000), true);
  assert.equal(deviceOnline(start, start + 45001), false);
  assert.equal(deviceOnline(null, start), false);
  assert.equal(deviceOnline(start + 60000, start), false);
});

test('pagination clamps after filtering, handles empty results', () => {
  assert.deepEqual(paginate([1,2,3], 9, 2), { items:[3], page:2, pages:2, total:3 });
  assert.deepEqual(paginate([], 5, 10), { items:[], page:1, pages:1, total:0 });
});

test('demo events fit the same contract and never use a future scan timestamp', () => {
  const now = start + 9 * 3600000, demo = createDemo(now);
  assert.ok(demo.events.length > 100);
  for (const e of demo.events) { assert.ok(normalizeEvent(e.id,e)); assert.ok(e.timestamp <= now); }
});

test('Excel is a real OOXML ZIP and encodes dangerous text as inline strings', () => {
  const data = createWorkbook([event('1','access_granted', { name: '=HYPERLINK("bad") <&>' })], { from:'2026-12-05',to:'2026-12-05',mode:'demo' });
  assert.equal(new DataView(data.buffer).getUint32(0,true),0x04034B50);
  const text = new TextDecoder().decode(data);
  assert.ok(text.includes('xl/worksheets/sheet1.xml'));
  assert.ok(text.includes('DỮ LIỆU MÔ PHỎNG'));
  assert.ok(text.includes('=HYPERLINK(&quot;bad&quot;) &lt;&amp;&gt;'));
  assert.ok(!text.includes('<f>'));
  assert.ok(text.includes('t="inlineStr"'));
});
