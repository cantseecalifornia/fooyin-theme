'use strict';
const fs = require('fs'), vm = require('vm'), path = require('path');
const ROOT = path.join(__dirname, '..');
const BASE = process.env.GR_BASE || path.join(process.env.HOME, 'src/georgia-reborn-ref/profile/georgia-reborn/scripts/Base');
const FILES = require(path.join(ROOT, 'js/files.json'));

function bundle() {
    let src = fs.readFileSync(path.join(ROOT, 'js/prelude.js'), 'utf8') + '\n;\n';
    for (const f of FILES) src += fs.readFileSync(path.join(BASE, f), 'utf8') + '\n;\n';
    src += fs.readFileSync(path.join(ROOT, 'js/epilogue.js'), 'utf8');
    // QJSEngine (Qt V4) lacks async functions and class fields, so lower the syntax.
    return require('esbuild').transformSync(src, { loader: 'js', target: 'es2016', legalComments: 'none', minifyWhitespace: false }).code;
}
function create() {
    const ctx = vm.createContext({ console: { log() {} } });
    vm.runInContext(bundle(), ctx, { filename: 'georgia-bundle.js' });
    return ctx;
}
module.exports = { bundle, create };
if (require.main === module) {
    const ctx = create();
    const scheme = JSON.parse(process.argv[2] || '[{"col":-13421773,"freq":0.5},{"col":-4194304,"freq":0.3},{"col":-16744320,"freq":0.2}]');
    ctx.__scheme = scheme;
    const out = vm.runInContext('georgiaComputeColors(__scheme)', ctx);
    const hex = (v) => '#' + ((v >>> 0) & 0xffffff).toString(16).padStart(6, '0') + (((v >>> 24) & 0xff) !== 0xff ? '/' + ((v >>> 24) & 0xff) : '');
    for (const k of ['primary', 'bg', 'lowerBarArtist', 'lowerBarTitle', 'progressBar', 'progressBarFill', 'transportEllipseBg', 'transportIconNormal', 'detailsBg', 'detailsText'])
        console.log('gr.' + k, hex(out.gr[k]));
    for (const k of ['bg', 'header_artist_normal', 'header_artist_playing', 'row_title_normal', 'row_nowplaying_bg', 'row_sideMarker'])
        console.log('pl.' + k, hex(out.pl[k]));
}
