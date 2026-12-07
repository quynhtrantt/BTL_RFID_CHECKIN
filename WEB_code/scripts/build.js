import { cp, mkdir, readFile } from 'node:fs/promises';
const source = new URL('../public/', import.meta.url);
const target = new URL('../dist/', import.meta.url);
for (const name of ['index.html', 'app.js', 'styles.css', 'config.js', 'model.js', 'xlsx.js', 'firebase-client.js', 'demo.js']) {
  await readFile(new URL(name, source));
}
await mkdir(target, { recursive: true });
await cp(source, target, { recursive: true });
console.log('Built static site: WEB_code/dist (Firebase Hosting uses public/).');
