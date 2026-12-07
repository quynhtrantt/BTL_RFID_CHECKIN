// Firebase Web config is public metadata. Never put passwords or service-account keys here.
// Project selected by the user. Access-control data uses its own accessControl/ branch.
export const firebaseConfig = {
  apiKey: 'AIzaSyB7reiZI8xb7KfILcKXQJe6r2EMhX9kPOE',
  authDomain: 'test-a2bf5.firebaseapp.com',
  databaseURL: 'https://test-a2bf5-default-rtdb.asia-southeast1.firebasedatabase.app',
  projectId: 'test-a2bf5',
  storageBucket: 'test-a2bf5.firebasestorage.app',
  messagingSenderId: '80809704917',
  appId: '1:80809704917:web:a1c3eca6e4f85eb721d15c'
};
export const settings = Object.freeze({
  publicReadAccess: true, // Public demo database: no Firebase Authentication or roles required.
  deviceId: 'door-01',
  deviceName: 'Cửa chính',
  rootPath: 'accessControl',
  heartbeatIntervalMs: 15000,
  offlineAfterMs: 45000,
  maxEvents: 5000,
  maxRangeDays: 31
});
