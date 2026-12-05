// Sandbox prelude: minimal stand-ins for the foobar2000/JSplitter host objects that
// Georgia-ReBORN's colour engine touches. Runs both in Node (tests) and QJSEngine (plugin).
'use strict';
var __memfs = new Map();
function __makeStub(name) {
    var fn = function () { return __makeStub(name + '()'); };
    return new Proxy(fn, {
        get: function (t, k) {
            if (k === Symbol.toPrimitive) return function () { return 0; };
            if (k === 'toString' || k === 'valueOf') return function () { return 0; };
            if (k === Symbol.iterator || k === 'then' || k === 'length') return undefined;
            if (k in t) return t[k];
            return __makeStub(name + '.' + String(k));
        },
        construct: function () { return __makeStub('new ' + name); },
        set: function () { return true; },
    });
}
function __withFallback(obj, name) {
    var stub = __makeStub(name);
    return new Proxy(obj, { get: function (t, k) { return k in t ? t[k] : stub[k]; } });
}
var __fso = __withFallback({
    FileExists: function (f) { return __memfs.has(f); },
    FolderExists: function () { return true; },
    GetFile: function (f) {
        return { OpenAsTextStream: function () { return { ReadAll: function () { return __memfs.get(f) || ''; }, Close: function () {} }; },
                 DateLastModified: 0, Size: (__memfs.get(f) || '').length };
    },
    CreateTextFile: function (f) {
        var buf = '';
        return { Write: function (v) { buf += v; __memfs.set(f, buf); }, WriteLine: function (v) { buf += v + '\n'; __memfs.set(f, buf); }, Close: function () {} };
    },
}, 'fso');
var __ax = __makeStub('ActiveXObject');
function ActiveXObject(name) { return name === 'Scripting.FileSystemObject' ? __fso : __ax; }
var utils = __withFallback({
    IsFile: function (f) { return __memfs.has(f); }, IsDirectory: function () { return true; }, IsFolder: function () { return true; },
    ReadTextFile: function (f) { return __memfs.get(f) || ''; },
    WriteTextFile: function (f, v) { __memfs.set(f, String(v)); return true; },
    GetSystemMetrics: function () { return 0; }, Version: 0,
}, 'utils');
var window = __withFallback({ GetProperty: function (n, d) { return d; }, SetProperty: function () {}, Width: 1600, Height: 1000, ID: 1,
    Repaint: function () {}, RepaintRect: function () {} }, 'window');
var __fbState = { IsPlaying: true, IsPaused: false, PlaybackLength: 1 };
var fb = __withFallback(__fbState, 'fb');
var gdi = __makeStub('gdi');
var plman = __makeStub('plman');
var FbProfiler = __makeStub('FbProfiler');
var FbTitleFormat = function () { return { Eval: function () { return ''; }, EvalWithMetadb: function () { return ''; } }; };
var CollectGarbage = function () {};
var include = function () {};
var console = (typeof console !== 'undefined') ? console : { log: function () {} };
