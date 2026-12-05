// Loads Georgia-ReBORN colour code in a sandbox so it can serve as a reference oracle.
'use strict';
const fs = require('fs');
const vm = require('vm');
const path = require('path');

const BASE = process.env.GR_BASE || path.join(process.env.HOME, 'src/georgia-reborn-ref/profile/georgia-reborn/scripts');

function makeStub(name) {
    const fn = function () { return makeStub(name + '()'); };
    return new Proxy(fn, {
        get(t, k) {
            if (k === Symbol.toPrimitive) return () => 0;
            if (k === 'toString' || k === 'valueOf') return () => 0;
            if (k === Symbol.iterator) return undefined;
            if (k === 'then') return undefined;
            if (k in t) return t[k];
            return makeStub(name + '.' + String(k));
        },
        construct() { return makeStub('new ' + name); },
        set() { return true; },
    });
}

function load(files, extraGlobals = {}) {
    const sandbox = { console, Math, JSON, Date, Map, Set, Promise, Array, Object, Number, String, Boolean, Symbol, Error, parseInt, parseFloat, isNaN, isFinite, setTimeout, clearTimeout, setInterval, clearInterval, ...extraGlobals };
    for (const n of ['ActiveXObject', 'gdi', 'fb', 'utils', 'window', 'plman', 'Component', 'FbProfiler', 'FbTitleFormat', 'CollectGarbage', 'include', 'DT_CENTER', 'DT_VCENTER']) {
        if (!(n in sandbox)) sandbox[n] = makeStub(n);
    }
    sandbox.globalThis = sandbox;
    const ctx = vm.createContext(sandbox);
    // Concatenate so top-level const/class declarations share one script scope.
    let src = '';
    for (const f of files) src += fs.readFileSync(path.join(BASE, f), 'utf8') + '\n;\n';
    src += '\n;globalThis.__gr = { get grCol(){return typeof grCol!=="undefined"?grCol:undefined}, get pl(){return typeof pl!=="undefined"?pl:undefined} };';
    vm.runInContext(src, ctx, { filename: 'georgia-bundle.js' });
    return ctx;
}

module.exports = { load, makeStub, BASE };

if (require.main === module) {
    const ctx = load(['Base/gr-common.js', 'Base/gr-helpers.js', 'Base/gr-color.js']);
    console.log(typeof ctx.TintColor);
}
