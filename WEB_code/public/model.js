export const TIME_ZONE = 'Asia/Ho_Chi_Minh';
export const DAY_MS = 86400000;
export const EVENT_LABELS = Object.freeze({ access_granted: 'Thẻ hợp lệ', access_denied: 'Thẻ bị từ chối', button_open: 'Mở bằng nút' });
const dateParts = new Intl.DateTimeFormat('en-CA', { timeZone: TIME_ZONE, year: 'numeric', month: '2-digit', day: '2-digit' });

export function vnDate(now = Date.now()) {
  const p = Object.fromEntries(dateParts.formatToParts(now).map(x => [x.type, x.value]));
  return `${p.year}-${p.month}-${p.day}`;
}

export function dayStart(value) {
  if (!/^\d{4}-\d{2}-\d{2}$/.test(value)) return NaN;
  const stamp = Date.parse(`${value}T00:00:00+07:00`);
  return Number.isFinite(stamp) && vnDate(stamp) === value ? stamp : NaN;
}

export function dateRange(from, to, maxDays = 31) {
  const start = dayStart(from), end = dayStart(to) + DAY_MS;
  if (!Number.isFinite(start) || !Number.isFinite(end)) throw new Error('Ngày không hợp lệ.');
  if (end <= start) throw new Error('Ngày kết thúc phải bằng hoặc sau ngày bắt đầu.');
  if (end - start > maxDays * DAY_MS) throw new Error(`Chọn tối đa ${maxDays} ngày cho mỗi lần xem hoặc xuất.`);
  return { start, end };
}

export function formatTime(stamp, full = false) {
  if (!Number.isFinite(stamp) || stamp <= 0) return 'Chưa có dữ liệu';
  return new Intl.DateTimeFormat('vi-VN', {
    timeZone: TIME_ZONE, ...(full ? { day: '2-digit', month: '2-digit', year: 'numeric' } : {}),
    hour: '2-digit', minute: '2-digit', second: '2-digit', hourCycle: 'h23'
  }).format(stamp);
}

export function normalizeUid(value) { return String(value ?? '').replace(/[\s:-]/g, '').toUpperCase(); }
export function normalizeEvent(id, raw) {
  if (!raw || typeof raw !== 'object' || !Object.hasOwn(EVENT_LABELS, raw.type)) return null;
  // The web contract uses Unix milliseconds only; seconds/RTC epoch are not guessed.
  if (!Number.isSafeInteger(raw.timestamp) || raw.timestamp < 946684800000 || raw.timestamp > 4102444799999) return null;
  const uid = normalizeUid(raw.uid);
  if (raw.type !== 'button_open' && (!/^[0-9A-F]{8,20}$/.test(uid) || uid.length % 2)) return null;
  if (raw.type === 'access_granted' && uid.length !== 8) return null;
  const openedAt = raw.type !== 'access_denied' && Number.isSafeInteger(raw.openedAt) && raw.openedAt >= raw.timestamp && raw.openedAt <= raw.timestamp + 60000 ? raw.openedAt : null;
  return {
    id: String(id), timestamp: raw.timestamp, type: raw.type,
    uid: raw.type === 'button_open' ? '' : uid,
    name: typeof raw.name === 'string' ? raw.name.slice(0, 80) : '',
    reason: typeof raw.reason === 'string' ? raw.reason.slice(0, 160) : '',
    direction: ['in', 'out'].includes(raw.direction) ? raw.direction : 'unknown',
    openedAt
  };
}

export function filterEvents(events, { start, end, search = '', type = 'all' }) {
  const needle = search.trim().toLocaleLowerCase('vi-VN');
  const compact = normalizeUid(search);
  return events.filter(e => e.timestamp >= start && e.timestamp < end &&
    (type === 'all' || e.type === type) && (!needle || `${e.name} ${e.uid} ${e.reason}`.toLocaleLowerCase('vi-VN').includes(needle) ||
      (compact && e.uid && e.uid.includes(compact))))
    .sort((a, b) => b.timestamp - a.timestamp || a.id.localeCompare(b.id));
}

export function summarize(events) {
  const granted = events.filter(e => e.type === 'access_granted');
  return {
    granted: granted.length, denied: events.filter(e => e.type === 'access_denied').length,
    buttons: events.filter(e => e.type === 'button_open').length,
    unique: new Set(granted.map(e => e.uid)).size,
    cardOpenings: granted.filter(e => e.openedAt !== null).length
  };
}

export function hourlyBuckets(events) {
  const result = Array.from({ length: 24 }, (_, hour) => ({ hour, granted: 0, denied: 0, buttons: 0 }));
  for (const event of events) {
    const hour = Math.floor((event.timestamp + 7 * 3600000) / 3600000) % 24;
    result[hour][event.type === 'access_granted' ? 'granted' : event.type === 'access_denied' ? 'denied' : 'buttons']++;
  }
  return result;
}

export function deviceOnline(lastSeen, now = Date.now(), threshold = 45000) {
  return Number.isSafeInteger(lastSeen) && lastSeen > 0 && now >= lastSeen - 5000 && now - lastSeen <= threshold;
}

export function paginate(items, page = 1, pageSize = 10) {
  const pages = Math.max(1, Math.ceil(items.length / pageSize));
  const current = Math.min(Math.max(1, page), pages);
  return { items: items.slice((current - 1) * pageSize, current * pageSize), page: current, pages, total: items.length };
}
