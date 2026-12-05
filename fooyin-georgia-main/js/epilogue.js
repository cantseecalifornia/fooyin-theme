// Epilogue: wires up the colour managers and exposes a single entry point.
var pl  = { col: {}, font: {}, geo: {} };
var lib = __withFallback({ ui: { col: {} }, ex: __makeStub('lib.ex'), pop: __makeStub('lib.pop') }, 'lib');
var bio = __withFallback({ ui: { col: {} } }, 'bio');
var libSet = __withFallback({ theme: 0 }, 'libSet');
var bioSet = __withFallback({ theme: 0 }, 'bioSet');

var libImg = __makeStub('libImg');
grm.debug        = __makeStub('grm.debug');
grm.colorDebug   = new ColorDebug();
grm.details      = __makeStub('grm.details');
grm.peakBar      = __makeStub('grm.peakBar');
grm.colorSystem  = new ColorSystem();
grm.colorPalette = new ColorPalette();
grm.colorManager = new ColorManager();
grm.colorChameleon = new ChameleonColorSystem();
grm.colorThemes  = new ColorThemes();
grm.colorStyles  = new ColorStyles();
grm.day          = new ThemeDayNight();
// Every plain field the colour code reads from grm.ui must be real: the fallback stub is truthy,
// which once made noAlbumArtStub look set and picked text colours for the wrong background.
grm.ui = __withFallback({ albumArt: null, cachedAlbumArtColors: [], isStreaming: false, isPlayingCD: false,
    noAlbumArtStub: false, displayDetails: false, displayPlaylist: true, displayLibrary: false,
    displayBiography: false, displayLyrics: false, themeNotification: '', loadingThemeComplete: true,
    randomThemeAutoColorTimer: null, ww: 1600, wh: 1000, topMenuHeight: 40, lowerBarHeight: 120,
    initUIComponents: function () {}, }, 'grm.ui');

function __plain(o) {
    var r = {};
    for (var k in o) { var v = o[k]; if (typeof v === 'number' || typeof v === 'boolean' || typeof v === 'string') r[k] = v; }
    return r;
}

/**
 * scheme: [{col: 0xFFRRGGBB (signed int like GDI), freq: 0..1}, ...] as produced by GetColourSchemeJSONV2
 * settings: optional overrides for grSet (e.g. {theme: 'reborn'})
 * Returns { gr: grCol, pl: pl.col } as plain objects (colours are ARGB ints).
 */
function georgiaComputeColors(scheme, settings, playing) {
    if (settings) for (var k in settings) grSet[k] = settings[k];
    var hasArt = scheme && scheme.length > 0;
    __fbState.IsPlaying = playing === undefined ? true : !!playing;
    grm.ui.albumArt = hasArt ? { Width: 500, Height: 500 } : null;
    grm.ui.cachedAlbumArtColors = hasArt ? scheme.slice() : [];
    grm.ui.noAlbumArtStub = !hasArt && __fbState.IsPlaying;
    grAlias.update();
    if (hasArt) grm.colorManager.setAlbumArtThemeColors(grm.ui.albumArt, grm.ui.cachedAlbumArtColors);
    grAlias.update();
    grm.colorManager.generateRandomThemeColor();
    grm.colorManager.setImageBrightness();
    grm.colorManager.setImageLuminance();
    grm.colorManager.setBackgroundBrightnessRules();
    grm.colorThemes.initThemeColors();
    grm.colorStyles.initStyleColors();
    grm.colorManager.adjustThemeBrightness();
    var gr = __plain(grCol);
    gr.middleShadow = grm.colorManager.getMiddleShadowColor();
    return { gr: gr, pl: __plain(pl.col), lib: __plain(lib.ui.col) };
}
