import { settings } from './config.js';
import { DAY_MS, vnDate, dayStart, dateRange, formatTime, normalizeEvent, EVENT_LABELS, filterEvents, summarize, hourlyBuckets, deviceOnline, paginate } from './model.js';
import { createDemo } from './demo.js';
import { configured, connectFirebase } from './firebase-client.js';
import { downloadWorkbook } from './xlsx.js';

const $ = id => document.getElementById(id);
const state = { mode: settings.publicReadAccess ? 'live' : 'demo', view: 'overview', events: [], users: [], device: null,
  account: null, connected: false, loading: false, deviceLoaded: false,
  page: 1, pageSize: 10, search: '', type: 'all', range: null,
  lastSync: null, truncated: false, invalidCount: 0, error: '' };
let connection = null, toastTimer, connectionVersion = 0, demoLockVersion = 0;
const titles = {
  overview: ['Tổng quan hệ thống', 'Theo dõi lượt truy cập và trạng thái cửa của bạn.'],
  history: ['Lịch sử truy cập', 'Tra cứu từng lượt ghi nhận. Xuất báo cáo theo ngày.'],
  users: ['Thẻ người dùng', 'Danh sách thẻ đã đồng bộ từ thiết bị.'],
  device: ['Thiết bị', 'Kiểm tra kết nối và dữ liệu gần nhất của cửa.']
};

function node(tag, text = '', className = '') {
  const result = document.createElement(tag);
  result.textContent = text; if (className) result.className = className;
  return result;
}
function badge(type) { return node('span', EVENT_LABELS[type], `badge ${type === 'access_granted' ? 'success' : type === 'access_denied' ? 'danger' : 'button-badge'}`); }
function toast(message) { clearTimeout(toastTimer); $('toast').textContent = message; $('toast').hidden = false; toastTimer = setTimeout(() => $('toast').hidden = true, 4500); }
function setError(error) { state.error = error?.message || String(error); renderMessages(); }
function errorMessage(error) {
  if (error?.code === 'auth/invalid-credential') return 'Email hoặc mật khẩu không đúng.';
  if (error?.code === 'auth/too-many-requests') return 'Có quá nhiều lần thử. Vui lòng thử lại sau.';
  if (error?.code === 'auth/operation-not-allowed') return 'Chưa bật đăng nhập Email/Password trong Firebase Authentication.';
  if (error?.code === 'PERMISSION_DENIED' || /permission.denied/i.test(String(error?.message))) return settings.publicReadAccess ? 'Firebase đang chặn đọc. Hãy Publish rules cho phép đọc nhánh accessControl, rồi bấm Kết nối lại.' : 'Chưa có quyền đọc dữ liệu. Kiểm tra vai trò và Firebase Rules.';
  if (error?.code === 'auth/network-request-failed') return 'Không kết nối được Firebase. Kiểm tra mạng và cấu hình.';
  return error?.message || 'Không thể tải dữ liệu. Vui lòng thử lại.';
}

function renderMessages() {
  $('error-banner').hidden = !state.error; $('error-banner').textContent = state.error;
  const warnings = [];
  if (state.truncated) warnings.push(`Khoảng ngày vượt ${settings.maxEvents.toLocaleString('vi-VN')} sự kiện. Đang hiện các sự kiện mới nhất; hãy thu hẹp ngày để xem và xuất đầy đủ.`);
  if (state.invalidCount) warnings.push(`${state.invalidCount} bản ghi sai định dạng đã được bỏ qua. Kiểm tra hợp đồng dữ liệu trước khi dùng báo cáo.`);
  if (state.mode === 'live' && !state.connected && !state.loading && state.account) warnings.push('Trình duyệt đang mất kết nối Firebase. Dữ liệu đang hiển thị có thể đã cũ.');
  $('warning-banner').hidden = !warnings.length; $('warning-banner').textContent = warnings.join(' ');
  $('export-button').disabled = state.loading || state.truncated || state.invalidCount > 0 || Boolean(state.error) || (state.mode === 'live' && (!state.account || !state.connected));
}

function currentEvents(withSearch = true) {
  return filterEvents(state.events, { ...state.range, search: withSearch ? state.search : '', type: withSearch ? state.type : 'all' });
}

function renderChart(events) {
  const svg = $('activity-chart'); svg.replaceChildren();
  const buckets = hourlyBuckets(events), max = Math.max(1, ...buckets.map(b => b.granted + b.denied + b.buttons));
  const ns = 'http://www.w3.org/2000/svg';
  function el(tag, attrs, text) {
    const e = document.createElementNS(ns, tag);
    for (const [k,v] of Object.entries(attrs)) e.setAttribute(k, String(v));
    if (text !== undefined) e.textContent = text;
    svg.append(e); return e;
  }
  const chartMax = max < 4 ? 4 : Math.ceil(max / 4) * 4;
  for (let i = 0; i <= 4; i++) {
    const y = 205 - i * 45;
    el('line', { x1: 30, x2: 710, y1: y, y2: y, stroke: '#e9eff1', 'stroke-dasharray': i ? '3 4' : '0' });
    el('text', { x: 20, y: y + 4, fill: '#7c8e94', 'font-size': 12, 'text-anchor': 'end' }, String(chartMax * i / 4));
  }
  for (const b of buckets) {
    let bottom = 205;
    const x = 37 + b.hour * 28;
    for (const [key, color] of [['granted','#419d89'], ['denied','#df968a'], ['buttons','#92a9bc']]) {
      const height = b[key] / chartMax * 180;
      if (height) {
        const rect = el('rect', { x, y: bottom - height, width: 15, height, rx: 2, fill: color });
        const title = document.createElementNS(ns, 'title'); title.textContent = `${String(b.hour).padStart(2,'0')}h: ${b.granted} hợp lệ, ${b.denied} từ chối, ${b.buttons} nút`; rect.append(title);
      }
      bottom -= height;
    }
    if (b.hour % 3 === 0 || b.hour === 23) el('text', { x: x + 7, y: 229, fill: '#7c8e94', 'font-size': 12, 'text-anchor': 'middle' }, `${String(b.hour).padStart(2,'0')}h`);
  }
  $('chart-empty').hidden = events.length > 0 || state.loading;
  svg.setAttribute('aria-label', `Biểu đồ theo giờ: ${events.length} sự kiện trong khoảng ${state.from} đến ${state.to}.`);
}

function empty(container, message, columns = null) {
  if (columns) { const tr = node('tr'), td = node('td', message, 'empty-state'); td.colSpan = columns; tr.append(td); container.append(tr); }
  else container.append(node('div', message, 'empty-state'));
}

function renderRecent(events) {
  const list = $('recent-events'); list.replaceChildren();
  if (!events.length) return empty(list, state.loading ? 'Đang tải sự kiện…' : state.error ? 'Chưa đọc được dữ liệu. Xem thông báo phía trên.' : state.mode === 'live' && !state.account ? (settings.publicReadAccess ? 'Đang kết nối Firebase…' : 'Đăng nhập để xem dữ liệu thiết bị.') : 'Chưa có sự kiện trong khoảng ngày đã chọn.');
  for (const event of events.slice(0, 5)) {
    const item = node('div', '', 'recent-item');
    const icon = node('span', event.type === 'access_granted' ? '✓' : event.type === 'access_denied' ? '!' : '•', `recent-icon ${event.type === 'access_granted' ? 'green' : event.type === 'access_denied' ? 'red' : 'blue'}`);
    const main = node('div', '', 'recent-main');
    main.append(node('strong', event.type === 'button_open' ? 'Mở khóa bằng nút nhấn' : event.name || (event.type === 'access_denied' ? 'Thẻ chưa được chấp nhận' : 'Thẻ không tên')),
      node('span', event.uid ? `${event.uid}${event.reason ? ' · ' + event.reason : ''}` : 'Thao tác tại cửa · không gắn với UID'));
    item.append(icon, main, badge(event.type), node('time', formatTime(event.timestamp), 'recent-time'));
    list.append(item);
  }
}

function renderHistory() {
  const filtered = currentEvents(), result = paginate(filtered, state.page, state.pageSize);
  state.page = result.page;
  const rows = $('history-rows'); rows.replaceChildren();
  if (!result.items.length) empty(rows, state.loading ? 'Đang tải lịch sử…' : state.error ? 'Không thể tải dữ liệu. Xem thông báo lỗi phía trên.' : 'Không có sự kiện phù hợp với bộ lọc.', 5);
  for (const event of result.items) {
    const tr = node('tr'), time = node('td'), user = node('td'), status = node('td');
    time.append(node('strong', formatTime(event.timestamp)), node('span', vnDate(event.timestamp), 'subtext'));
    user.append(node('strong', event.type === 'button_open' ? 'Nút mở tại cửa' : event.name || 'Chưa có tên'), node('span', event.uid || 'Không gắn với thẻ', 'subtext uid'));
    status.append(badge(event.type));
    tr.append(time, user, status, node('td', event.openedAt ? formatTime(event.openedAt) : 'Chưa ghi nhận'), node('td', event.reason || '—'));
    rows.append(tr);
  }
  $('event-count').textContent = `${filtered.length.toLocaleString('vi-VN')} sự kiện`;
  $('page-summary').textContent = `${filtered.length ? (result.page - 1) * state.pageSize + 1 : 0}–${Math.min(result.page * state.pageSize, filtered.length)} / ${filtered.length} · Trang ${result.page}/${result.pages}`;
  $('prev-button').disabled = result.page <= 1; $('next-button').disabled = result.page >= result.pages;
}

function renderUsers() {
  const rows = $('user-rows'); rows.replaceChildren();
  $('user-count').textContent = `${state.users.length} thẻ`;
  if (!state.users.length) return empty(rows, 'Chưa có danh sách thẻ được đồng bộ từ thiết bị.', 4);
  for (const user of state.users) {
    const tr = node('tr'), status = node('td');
    status.append(node('span', user.enabled ? 'Đang hoạt động' : 'Đã thu hồi', `badge ${user.enabled ? 'success' : 'neutral'}`));
    tr.append(node('td', user.name || 'Chưa có tên'), node('td', user.uid, 'uid'), status, node('td', formatTime(user.updatedAt, true)));
    rows.append(tr);
  }
}

function renderDevice() {
  const device = state.device;
  const online = deviceOnline(device?.lastSeen, Date.now(), settings.offlineAfterMs);
  const known = device && Number.isSafeInteger(device.lastSeen) && device.lastSeen > 0;
  const label = state.loading && !state.deviceLoaded ? 'Đang tải…' : !known ? 'Chưa có tín hiệu' : online ? 'Online' : 'Offline';
  $('device-badge').textContent = label;
  $('device-badge').className = `badge ${!known ? 'neutral' : online ? 'online' : 'offline'}`;
  const lockFresh = known && online && Number.isSafeInteger(device.lockUpdatedAt) && deviceOnline(device.lockUpdatedAt, Date.now(), settings.offlineAfterMs);
  $('lock-state').textContent = !lockFresh ? 'Chưa xác định' : device.lockOutput === 'on' ? 'Đang bật' : device.lockOutput === 'off' ? 'Đang tắt' : 'Chưa xác định';
  $('last-seen').textContent = formatTime(device?.lastSeen, true);
  const details = $('device-details'); details.replaceChildren();
  for (const [title, value] of [
    ['Tên thiết bị', typeof device?.name === 'string' ? device.name : settings.deviceName],
    ['Mã thiết bị', settings.deviceId], ['Kết nối thiết bị', `${label}${state.mode === 'demo' ? ' (mô phỏng)' : ''}`],
    ['Heartbeat cuối', formatTime(device?.lastSeen, true)], ['Đầu ra khóa PB15', $('lock-state').textContent],
    ['Cập nhật đầu ra cuối', formatTime(device?.lockUpdatedAt, true)],
    ['Trình duyệt / Firebase', state.mode === 'demo' ? 'Không kết nối — dữ liệu mẫu' : state.connected ? 'Đã kết nối' : 'Đang mất kết nối'],
    ['Nguồn dữ liệu', state.mode === 'demo' ? 'Mô phỏng trong trình duyệt' : 'STM32 → ESP8266 → Firebase']
  ]) { const div = node('div'); div.append(node('dt', title), node('dd', value)); details.append(div); }
  $('connection-description').textContent = state.mode === 'demo' ? 'Đang dùng dữ liệu mô phỏng, chưa kết nối thiết bị thật.' : !state.account ? (settings.publicReadAccess ? 'Đang kết nối Firebase công khai…' : 'Chưa đăng nhập tài khoản giám sát.') : !state.connected ? 'Không kết nối được Firebase; trạng thái lưu trước đó có thể đã cũ.' : !known ? 'Firebase đã kết nối nhưng chưa có heartbeat thiết bị.' : online ? 'Đang nhận heartbeat thiết bị. Không có cảm biến xác nhận trạng thái cửa thực tế.' : 'Không nhận được heartbeat mới trong thời hạn. Kiểm tra nguồn và kết nối ESP8266.';
}

function render() {
  const events = currentEvents(false), stats = summarize(events);
  for (const key of ['granted','denied','unique','buttons']) $(`stat-${key}`).textContent = state.loading ? '—' : stats[key].toLocaleString('vi-VN');
  $('card-openings').textContent = state.loading ? '—' : `${stats.cardOpenings} lượt`;
  $('range-summary').textContent = state.view === 'users' || state.view === 'device' ? 'Thông tin hiện tại của thiết bị; bộ lọc ngày chỉ áp dụng cho sự kiện và báo cáo.' : `${state.from} đến ${state.to} · ${state.loading ? 'Đang tải' : events.length.toLocaleString('vi-VN') + ' sự kiện'} · Thống kê trong khoảng đã chọn`;
  $('mode-badge').textContent = state.mode === 'demo' ? 'Mô phỏng' : 'Dữ liệu thật';
  $('mode-badge').className = `badge ${state.mode === 'demo' ? 'demo-badge' : 'neutral'}`;
  $('mode-notice').hidden = state.mode !== 'demo';
  $('live-button').hidden = state.mode === 'live' && !!state.account && !state.error && state.connected;
  $('live-button').textContent = settings.publicReadAccess ? (state.mode === 'demo' ? 'Dữ liệu Firebase' : 'Kết nối lại') : 'Kết nối Firebase';
  $('demo-button').hidden = state.mode === 'demo';
  $('logout-button').hidden = settings.publicReadAccess || state.mode !== 'live' || !state.account;
  $('account-name').textContent = state.account?.email || 'Người giám sát';
  $('account-role').textContent = state.mode === 'demo' ? 'Chế độ mô phỏng' : settings.publicReadAccess ? 'Không cần đăng nhập' : state.account?.role === 'admin' ? 'Admin · giám sát v1' : state.account ? 'Quyền xem dữ liệu' : 'Chưa đăng nhập';
  $('sync-label').textContent = `${state.mode === 'demo' ? 'Mô phỏng' : 'Đồng bộ'} · ${state.lastSync ? formatTime(state.lastSync) : 'Chưa nhận dữ liệu'}`;
  renderMessages(); renderChart(events); renderRecent(events); renderHistory(); renderUsers(); renderDevice();
}

function switchView() {
  const view = location.hash.slice(1);
  state.view = Object.hasOwn(titles, view) ? view : 'overview';
  for (const key of Object.keys(titles)) $(`view-${key}`).hidden = key !== state.view;
  document.querySelectorAll('[data-view]').forEach(a => {
    const active = a.dataset.view === state.view;
    a.classList.toggle('active', active); active ? a.setAttribute('aria-current','page') : a.removeAttribute('aria-current');
  });
  [$('page-title').textContent, $('page-description').textContent] = titles[state.view];
  document.title = `${titles[state.view][0]} · Access Control`;
  render();
}

function applyDates() {
  let range;
  try { range = dateRange($('date-from').value, $('date-to').value, settings.maxRangeDays); }
  catch (error) { setError(error); return; }
  state.from = $('date-from').value; state.to = $('date-to').value;
  state.range = range; state.page = 1; state.error = '';
  if (state.mode === 'live' && connection) connection.setRange(range);
  render();
}

function quickDates(days) {
  const today = vnDate();
  $('date-from').value = vnDate(dayStart(today) - (days - 1) * DAY_MS);
  $('date-to').value = today; applyDates();
}

function loadDemo() {
  connectionVersion++; demoLockVersion++;
  if (connection) { const old = connection; connection = null; old.signOut().catch(() => {}); }
  Object.assign(state, createDemo(), { mode: 'demo', account: null, connected: false, loading: false, deviceLoaded: true, lastSync: Date.now(), truncated: false, invalidCount: 0, error: '', page: 1 });
  render();
}

async function startPublic() {
  const version = ++connectionVersion;
  if (connection) { connection.stop(); connection = null; }
  Object.assign(state, { mode: 'live', events: [], users: [], device: null, account: null, loading: true, deviceLoaded: false, connected: false, error: '', truncated: false, invalidCount: 0, lastSync: null });
  render();
  try {
    const result = await connectFirebase({ range: state.range,
      onState: patch => { if (version === connectionVersion) { Object.assign(state, patch); render(); } },
      onError: error => { if (version === connectionVersion) { state.loading = false; state.error = errorMessage(error); render(); } }
    });
    if (version !== connectionVersion) { result.stop(); return; }
    connection = result;
    connection.setRange(state.range);
  } catch (error) {
    if (version === connectionVersion) { state.loading = false; state.error = errorMessage(error); render(); }
  }
}

$('filters').addEventListener('submit', e => { e.preventDefault(); applyDates(); });
$('today-button').addEventListener('click', () => quickDates(1));
$('week-button').addEventListener('click', () => quickDates(7));
$('search-input').addEventListener('input', e => { state.search = e.target.value; state.page = 1; renderHistory(); });
$('type-filter').addEventListener('change', e => { state.type = e.target.value; state.page = 1; renderHistory(); });
$('page-size').addEventListener('change', e => { state.pageSize = Number(e.target.value); state.page = 1; renderHistory(); });
$('prev-button').addEventListener('click', () => { state.page--; renderHistory(); });
$('next-button').addEventListener('click', () => { state.page++; renderHistory(); });
$('export-button').addEventListener('click', () => {
  // History filters apply to history exports; overview exports all events in the applied range.
  const events = currentEvents(state.view === 'history');
  if (!events.length) return toast('Không có sự kiện để xuất trong bộ lọc hiện tại.');
  downloadWorkbook(events, { from: state.from, to: state.to, mode: state.mode });
  toast(`Đã xuất ${events.length} sự kiện ra file Excel${state.mode === 'demo' ? ' mô phỏng' : ''}.`);
});
$('sample-button').addEventListener('click', () => {
  if (state.mode !== 'demo') return;
  const now = Date.now(), kind = state.events.length % 3;
  const lockVersion = ++demoLockVersion;
  const event = normalizeEvent(`demo-click-${now}`, { timestamp: now, type: ['access_granted','access_denied','button_open'][kind], uid: kind === 1 ? 'DEADBEEF' : 'A125E500', name: kind === 0 ? 'Người dùng 01' : '', openedAt: kind !== 1 ? now : null, reason: kind === 1 ? 'Thẻ chưa đăng ký' : '' });
  state.events.push(event); state.lastSync = now;
  Object.assign(state.device, { lastSeen: now, lockOutput: kind !== 1 ? 'on' : 'off', lockUpdatedAt: now });
  render(); toast('Đã thêm sự kiện mô phỏng.');
  if (kind !== 1) setTimeout(() => {
    if (state.mode === 'demo' && demoLockVersion === lockVersion) { state.device.lockOutput = 'off'; state.device.lockUpdatedAt = Date.now(); renderDevice(); }
  }, 5000);
});
$('demo-button').addEventListener('click', loadDemo);
$('live-button').addEventListener('click', () => {
  if (settings.publicReadAccess) { startPublic(); return; }
  $('config-message').hidden = configured(); $('login-submit').disabled = !configured(); $('login-error').textContent = '';
  $('login-dialog').showModal();
});
$('close-dialog').addEventListener('click', () => $('login-dialog').close());
$('login-form').addEventListener('submit', async e => {
  e.preventDefault();
  const version = ++connectionVersion;
  $('login-submit').disabled = true; $('login-submit').textContent = 'Đang kết nối…'; $('login-error').textContent = '';
  try {
    if (connection) { await connection.signOut(); connection = null; }
    Object.assign(state, { mode: 'live', events: [], users: [], device: null, account: null, loading: true, deviceLoaded: false, connected: false, error: '', truncated: false, invalidCount: 0, lastSync: null });
    render();
    const result = await connectFirebase({ email: $('login-email').value.trim(), password: $('login-password').value,
      range: state.range,
      onState: patch => { if (version === connectionVersion) { Object.assign(state, patch); render(); } },
      onError: error => { if (version === connectionVersion) { state.error = errorMessage(error); render(); } }
    });
    if (version !== connectionVersion) { await result.signOut(); return; }
    connection = result;
    connection.setRange(state.range); // Account for date changes while sign-in was pending.
    $('login-password').value = ''; $('login-dialog').close();
  } catch (error) {
    if (version === connectionVersion) {
      state.loading = false; state.error = errorMessage(error); $('login-error').textContent = state.error; render();
    }
  } finally {
    $('login-submit').disabled = !configured(); $('login-submit').textContent = 'Đăng nhập và giám sát';
  }
});
$('logout-button').addEventListener('click', async () => {
  connectionVersion++;
  if (connection) { const old = connection; connection = null; try { await old.signOut(); } catch (error) { toast(errorMessage(error)); } }
  Object.assign(state, { events: [], users: [], device: null, account: null, loading: false, connected: false, lastSync: null, error: '', truncated: false, invalidCount: 0 });
  render();
});
window.addEventListener('hashchange', switchView);
setInterval(() => {
  if (state.mode === 'demo') { state.device.lastSeen = Date.now(); state.device.lockUpdatedAt = Date.now(); }
  renderDevice();
}, 5000);
state.from = state.to = vnDate(); state.range = dateRange(state.from, state.to);
$('date-from').value = state.from; $('date-to').value = state.to;
if (new URLSearchParams(location.search).get('demo') === '1' || !settings.publicReadAccess) {
  loadDemo(); switchView();
} else {
  switchView(); startPublic();
}
