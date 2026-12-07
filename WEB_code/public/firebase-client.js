import { firebaseConfig, settings } from './config.js';
import { normalizeEvent } from './model.js';

export function configured() {
  return Boolean(firebaseConfig.apiKey && firebaseConfig.appId && firebaseConfig.projectId && /^https:\/\//.test(firebaseConfig.databaseURL));
}

let sdkPromise;
async function loadSdk() {
  // Same pinned Web SDK version as the supplied ZIP; loaded only in real-data mode.
  if (!sdkPromise) sdkPromise = Promise.all([
    import('https://www.gstatic.com/firebasejs/11.10.0/firebase-app.js'),
    import('https://www.gstatic.com/firebasejs/11.10.0/firebase-database.js'),
    settings.publicReadAccess ? Promise.resolve(null) : import('https://www.gstatic.com/firebasejs/11.10.0/firebase-auth.js')
  ]).catch(error => { sdkPromise = null; throw error; });
  return sdkPromise;
}

export async function connectFirebase({ email, password, range, onState, onError }, sdkOverride = null) {
  if (!configured()) throw new Error('Chưa điền Firebase Web config trong public/config.js.');
  const [appSDK, dbSDK, authSDK] = sdkOverride || await loadSdk();
  const app = appSDK.getApps().length ? appSDK.getApp() : appSDK.initializeApp(firebaseConfig);
  const db = dbSDK.getDatabase(app), auth = authSDK ? authSDK.getAuth(app) : null;
  if (auth) await authSDK.setPersistence(auth, authSDK.browserSessionPersistence);
  let stopped = false, eventStop = () => {}, generation = 0;
  const stops = [];
  const emit = patch => { if (!stopped) onState(patch); };
  const fail = error => { if (!stopped) onError(error); };
  function stop() {
    stopped = true; generation++;
    eventStop(); stops.splice(0).forEach(fn => fn());
  }
  try {
    if (settings.publicReadAccess) {
      emit({ account: { email: 'Giám sát công khai', role: 'public' }, connected: false, loading: true });
    } else {
    await authSDK.signInWithEmailAndPassword(auth, email, password);
    const user = auth.currentUser;
    const roleSnapshot = await dbSDK.get(dbSDK.ref(db, `${settings.rootPath}/roles/${user.uid}`));
    const role = roleSnapshot.val();
    if (!['viewer', 'admin'].includes(role)) {
      await authSDK.signOut(auth);
      throw new Error('Tài khoản chưa được cấp vai trò viewer hoặc admin trong database.');
    }
    emit({ account: { email: user.email, role }, connected: false, loading: true });
    stops.push(authSDK.onAuthStateChanged(auth, current => {
      if (!current && !stopped) {
        emit({ events: [], users: [], device: null, account: null, connected: false, loading: false });
        fail(new Error('Phiên đăng nhập đã kết thúc. Hãy kết nối và đăng nhập lại.'));
        stop();
      }
    }));
    }
    stops.push(dbSDK.onValue(dbSDK.ref(db, '.info/connected'), s => emit({ connected: s.val() === true }), fail));
    stops.push(dbSDK.onValue(dbSDK.ref(db, `${settings.rootPath}/devices/${settings.deviceId}`), s => {
      emit({ device: s.val(), deviceLoaded: true });
    }, error => { emit({ device: null, deviceLoaded: true }); fail(error); }));
    stops.push(dbSDK.onValue(dbSDK.ref(db, `${settings.rootPath}/users/${settings.deviceId}`), s => {
      const users = [];
      s.forEach(c => {
        const value = c.val();
        if (value && /^[0-9a-fA-F]{8}$/.test(c.key)) users.push({ uid: c.key.toUpperCase(), name: typeof value.name === 'string' ? value.name.slice(0,80) : '', enabled: value.enabled === true, updatedAt: Number.isSafeInteger(value.updatedAt) ? value.updatedAt : null });
      });
      emit({ users });
    }, error => { emit({ users: [] }); fail(error); }));
    function setRange(nextRange) {
      eventStop();
      const currentGeneration = ++generation;
      emit({ events: [], loading: true, truncated: false, invalidCount: 0 });
      const query = dbSDK.query(dbSDK.ref(db, `${settings.rootPath}/events/${settings.deviceId}`),
        dbSDK.orderByChild('timestamp'), dbSDK.startAt(nextRange.start), dbSDK.endBefore(nextRange.end), dbSDK.limitToLast(settings.maxEvents + 1));
      eventStop = dbSDK.onValue(query, s => {
        if (currentGeneration !== generation) return;
        const events = []; let invalidCount = 0;
        s.forEach(c => { const e = normalizeEvent(c.key, c.val()); e ? events.push(e) : invalidCount++; });
        emit({ events: events.slice(-settings.maxEvents), loading: false, truncated: s.size > settings.maxEvents, invalidCount, lastSync: Date.now() });
      }, error => {
        if (currentGeneration !== generation) return;
        emit({ loading: false, events: [], invalidCount: 0 }); fail(error);
      });
    }
    setRange(range);
    return { setRange, stop, signOut: async () => { stop(); if (auth) await authSDK.signOut(auth); } };
  } catch (error) {
    stop();
    // A partially failed connection must not leave an authenticated session behind.
    if (auth) await authSDK.signOut(auth).catch(() => {});
    throw error;
  }
}
