// Loudness trims for the artist style tabs: each preset is matched to the median loudness of the existing
// library presets that share its macro kit (keys to keys, 808s to 808s, pads to pads ...).
const fs = require('fs');
const D = require('../web/src/dsp.js')(); const T = require('../web/src/trims.json');
const L = require('../web/src/presets.js')(D, T);
const SR = 48000;
const NEW = ['Griselda Style', 'Travis Scott Style', 'Kanye Style', 'Don Toliver Style', 'MF DOOM Style', 'Lil Baby Style'];
const srcCache = {};
function meas(p, notes, win) {
  const e = new D.Engine(SR);
  for (const l of p.L) if (l.on && (l.mode === 'gran' || l.mode === 'sample')) {
    if (!srcCache[l.src]) srcCache[l.src] = D.renderSource(l.src, SR);
    const s = srcCache[l.src]; if (s) e.msg({ t: 'src', name: l.src, data: s.data, sr: s.sr, root: s.root, ls: s.ls, le: s.le });
  }
  e.msg({ t: 'patch', p }); D.seed(7);
  for (const n of notes) e.msg({ t: 'on', n, v: 0.8 });
  const N = Math.round(win * SR), a = new Float32Array(128), b = new Float32Array(128); let s = 0, c = 0, pk = 0, nan = 0;
  for (let o = 0; o < N; o += 128) { e.process(a, b, 128); for (let i = 0; i < 128; i++) { if (!isFinite(a[i])) nan++; s += a[i] * a[i] + b[i] * b[i]; c++; pk = Math.max(pk, Math.abs(a[i]), Math.abs(b[i])); } }
  return { rms: Math.sqrt(s / c / 2), pk, nan };
}
const hash = s => { let h = 7; for (const ch of s) h = (h * 31 + ch.charCodeAt(0)) >>> 0; return h; };
const sig = p => p.mac.map(m => m.n).join('/');
const notesFor = s => /Drive\/Length\/Punch/.test(s) || /^Cutoff\/Drive/.test(s) ? [36] : /Vibrato|Vowel/.test(s) ? [60] : /Length|Damping/.test(s) ? [60, 67] : [48, 51, 55, 58];
const ref = {};
for (const p of L.list) {
  if (NEW.includes(p.cat)) continue;
  const s = sig(p); (ref[s] = ref[s] || []);
  if (ref[s].length < 40 && (ref[s].length < 8 || (hash(p.name) % 10) < 3)) ref[s].push(p);
}
const median = a => { const b = a.slice().sort((x, y) => x - y); return b[b.length >> 1]; };
const target = {};
const out = {};
for (const p of L.list.filter(x => NEW.includes(x.cat))) {
  const s = sig(p);
  if (!(s in target)) target[s] = median((ref[s] || []).map(q => meas(q, notesFor(s), 1.5).rms));
  const trim0 = p.g.trim || 1; p.g.trim = 1;
  const m = meas(p, notesFor(s), 1.5);
  let trim = target[s] / Math.max(m.rms, 1e-6);
  trim = Math.min(8, Math.max(0.05, trim));
  if (m.pk * trim > 0.95) trim = 0.95 / m.pk;
  out[p.name] = +trim.toFixed(3);
  console.log([p.cat, p.name, s, m.rms.toFixed(4), m.pk.toFixed(3), trim.toFixed(3), m.nan].join(' | '));
}
fs.writeFileSync(__dirname + '/../web/src/trims.json', JSON.stringify(Object.assign({}, T, out)));
console.log('targets', JSON.stringify(target));
