const vm = require('vm'), fs = require('fs');
const o = require('./oracle.js');
let seed = 12345; const rnd = () => (seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff;
const schemes = [];
for (let i = 0; i < 200; i++) {
  const n = 3 + Math.floor(rnd() * 11); let rem = 1; const s = [];
  for (let j = 0; j < n; j++) { const f = j === n - 1 ? rem : rem * rnd() * 0.6; rem -= f;
    const r = Math.floor(rnd() * 256), g = Math.floor(rnd() * 256), b = Math.floor(rnd() * 256);
    s.push({ col: (0xff000000 | (r << 16) | (g << 8) | b) | 0, freq: f }); }
  schemes.push(s);
}
fs.writeFileSync(process.argv[2], JSON.stringify(schemes));
const ctx = o.create(); ctx.__s = schemes;
fs.writeFileSync(process.argv[3], vm.runInContext('JSON.stringify(__s.map(function(s){return georgiaComputeColors(s)}))', ctx));
