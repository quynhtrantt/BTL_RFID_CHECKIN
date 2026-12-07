import { dayStart, vnDate, DAY_MS } from './model.js';

export function createDemo(now = Date.now()) {
  const users = [
    { uid: 'A125E500', name: 'Người dùng 01' },
    { uid: 'C774EAA9', name: 'Người dùng 02' },
    { uid: '862915F8', name: 'Người dùng 03' }
  ];
  const events = [];
  const start = dayStart(vnDate(now));
  for (let day = 6; day >= 0; day--) {
    for (let i = 0; i < 22; i++) {
      const timestamp = start - day * DAY_MS + (7 + i % 12) * 3600000 + ((i * 7 + day * 3) % 60) * 60000;
      if (timestamp > now) continue;
      const type = i % 9 === 0 ? 'button_open' : i % 5 === 0 ? 'access_denied' : 'access_granted';
      const user = users[i % users.length];
      events.push({ id: `demo-${day}-${i}`, timestamp, type,
        uid: type === 'button_open' ? '' : type === 'access_denied' ? 'DEADBEEF' : user.uid,
        name: type === 'access_granted' ? user.name : '',
        reason: type === 'access_denied' ? 'Thẻ chưa đăng ký' : '',
        direction: 'unknown', openedAt: type === 'access_denied' ? null : timestamp + 320 });
    }
  }
  // A recent sample makes the last activity legible even early in the day.
  events.push({ id: 'demo-latest', timestamp: now - 20000, type: 'access_granted', ...users[0], reason: '', direction: 'unknown', openedAt: now - 19680 });
  return {
    events,
    users: users.map(u => ({ ...u, enabled: true, updatedAt: now - DAY_MS })),
    device: { name: 'Cửa chính', lastSeen: now, lockOutput: 'off', lockUpdatedAt: now }
  };
}
