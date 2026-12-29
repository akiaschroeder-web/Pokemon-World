// Pokémon World (web build): draws Unova's real 3D maps (converted from Pokémon Black by
// tools/pokemon_world/import_bw.py) with WebGL, under the game's own 2D picture.
//
// PW3D.setScene(zone, matrix, season): which BW zone (for its camera) and map matrix is on screen.
// The matrix (unova/matrices/m<id>.json) says which chunk file is in each cell; chunks near the
// camera are fetched (unova/chunks/<c>.bin + .json) with the season's textures and drawn.
// PW3D.draw(target, sprites) draws the map seen by BW's field camera looking at `target`
// (world units in the matrix: x east, y up, z south; a chunk is 512), then each sprite as a
// billboard standing at its world position, so they sit inside the scene (in front of / behind
// buildings) the way BW's do. A sprite is {x, y, z, w, h, image: RGBA Uint8Array of w*h pixels};
// its bottom centre is the point on the ground. 16 world units = one tile = 16 GBA pixels.
(function () {
  'use strict';
  var PW3D = window.PW3D = {};
  var gl, canvas, prog, spriteProg, quadBuf;
  var zones = null;      // unova/zones.json: per zone {matrix, camera, name}
  var scene = { zone: 0, matrix: -1, season: 0, cells: null, width: 0, height: 0 };
  var chunks = {};       // file name -> {state: 'loading' | 'ready', groups, vbuf, ibuf, info}
  var textures = {};     // url + wrap -> WebGL texture (or a promise of one)
  var images = {};       // url -> Promise<Image>
  var uintIndices = null;
  PW3D.base = 'unova/';
  PW3D.game = 1;         // 1 Black's Unova (unova/), 2 Black 2's later Unova (unova2/), 3 Sinnoh's Battle Frontier
                         // from Platinum (sinnoh_frontier/): the game says which
  PW3D.spriteTilt = 40;  // degrees the map sprites lean back (0 = upright; 40 keeps their GBA proportions)

  var VS = [
    'attribute vec3 aPos; attribute vec2 aUV; attribute vec4 aCol;',
    'uniform mat4 uMVP; uniform vec3 uOffset; uniform vec2 uUVOff; varying vec2 vUV; varying vec4 vCol;',
    'void main() { gl_Position = uMVP * vec4(aPos * 0.125 + uOffset, 1.0); vUV = aUV + uUVOff; vCol = aCol; }'].join('\n');
  var FS = [
    'precision mediump float; varying vec2 vUV; varying vec4 vCol;',
    'uniform sampler2D uTex; uniform float uTextured; uniform float uAlpha; uniform float uAlphaTest;',
    'void main() {',
    '  vec4 t = uTextured > 0.5 ? texture2D(uTex, vUV) : vec4(1.0);',
    '  vec4 c = vec4(t.rgb * vCol.rgb, t.a * uAlpha);',
    '  if (c.a < uAlphaTest) discard;',
    '  gl_FragColor = c;',
    '}'].join('\n');
  // FS with a light colour (Black's battle models, PW3D.drawBattle; 1 elsewhere)
  var FSL = FS.replace('uniform float uAlphaTest;', 'uniform float uAlphaTest; uniform vec3 uLight;')
    .replace('vec4(t.rgb * vCol.rgb,', 'vec4(min(t.rgb * vCol.rgb * uLight, 1.0),');
  var SVS = [
    'attribute vec4 aAt; attribute vec4 aBox; uniform mat4 uMVP; uniform vec3 uRight; uniform vec3 uUp;',
    'uniform vec3 uEye; uniform vec3 uStand; varying vec2 vUV;',
    // aAt: the feet, and unused; aBox: how far right and up of them this corner is, and its place in the picture
    'void main() { vec3 uPos = aAt.xyz; vec3 p = uPos + uRight * aBox.x + uUp * aBox.y;',
    // depth-tested as if all of it stood at its feet: leaning back, its top reaches into the square
    // north of it, where a building's front hid the head (BW's sprites face the camera instead)
    '  vec4 c = uMVP * vec4(p, 1.0); vec4 f = uMVP * vec4(uPos, 1.0);',
    // Sinnoh's Battle Frontier: as if it stood upright at its feet (uStand: which way is north), so a wall right
    // behind somebody, higher than the ground they're on, doesn't cut through them
    '  if (uStand != vec3(0.0)) { vec3 d = p - uEye; f = uMVP * vec4(uEye + d * (dot(uPos - uEye, uStand) / dot(d, uStand)), 1.0); }',
    '  gl_Position = vec4(c.xy, (f.z / f.w - 0.0004) * c.w, c.w); vUV = aBox.zw; }'].join('\n');
  var FADE_VS = 'attribute vec2 aCorner; void main() { gl_Position = vec4(aCorner * 2.0 - 1.0, 0.0, 1.0); }';
  var FADE_FS = 'precision mediump float; uniform vec4 uColor; void main() { gl_FragColor = uColor; }';
  var fadeProg;
  var SFS = [
    'precision mediump float; varying vec2 vUV; uniform sampler2D uTex;',
    'void main() { vec4 c = texture2D(uTex, vUV); if (c.a < 0.5) discard; gl_FragColor = c; }'].join('\n');

  function compile(vs, fs) {
    function sh(type, src) {
      var s = gl.createShader(type); gl.shaderSource(s, src); gl.compileShader(s);
      if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(s));
      return s;
    }
    var p = gl.createProgram();
    gl.attachShader(p, sh(gl.VERTEX_SHADER, vs)); gl.attachShader(p, sh(gl.FRAGMENT_SHADER, fs));
    gl.linkProgram(p);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(p));
    return p;
  }

  // where a program's uniforms and attributes are: asked for once (asking WebGL each frame is slow)
  function uloc(p, name) { var l = p.ulocs || (p.ulocs = {}); return name in l ? l[name] : (l[name] = gl.getUniformLocation(p, name)); }
  function aloc(p, name) { var l = p.alocs || (p.alocs = {}); return name in l ? l[name] : (l[name] = gl.getAttribLocation(p, name)); }

  PW3D.init = function (c) {
    canvas = c;
    gl = canvas.getContext('webgl', { alpha: false, antialias: true, premultipliedAlpha: false });
    if (!gl) return false;
    prog = compile(VS, FS);
    spriteProg = compile(SVS, SFS);
    fadeProg = compile(FADE_VS, FADE_FS);
    quadBuf = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, quadBuf);
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([0, 0, 1, 0, 0, 1, 1, 1]), gl.STATIC_DRAW);
    uintIndices = gl.getExtension('OES_element_index_uint');
    fetch(PW3D.base + 'zones.json').then(function (r) { return r.json(); }).then(function (z) { zones = z; });
    return true;
  };

  function loadImage(url) {
    if (!images[url]) images[url] = new Promise(function (resolve) {
      var img = new Image();
      // decoded off the main thread first: handing WebGL an undecoded picture stops the game while it decodes
      img.onload = function () { (img.decode ? img.decode() : Promise.resolve()).then(function () { resolve(img); }, function () { resolve(img); }); };
      img.onerror = function () { resolve(null); };
      img.src = url;
    });
    return images[url];
  }

  // the pictures of newly reached places go to the graphics card a few a frame, not all in one (a hitch at each
  // chunk's edge)
  var waiting = [], pumping = false;
  function turn(x) {
    return new Promise(function (resolve) {
      waiting.push(function () { resolve(x); });
      if (!pumping) { pumping = true; pump(); }
    });
  }
  function pump() {
    for (var i = 0; i < (quiet ? 24 : 4) && waiting.length; i++) waiting.shift()();
    if (waiting.length) setTimeout(pump, 8); else pumping = false;
  }
  var quiet = true;      // nothing to disturb: the map isn't on screen yet (a fade-in waits for it)

  var WRAP;
  function texture(url, wrapS, wrapT) {
    var k = url + ':' + wrapS + ':' + wrapT;
    if (textures[k]) return textures[k];
    WRAP = WRAP || [gl.CLAMP_TO_EDGE, gl.REPEAT, gl.MIRRORED_REPEAT];
    textures[k] = loadImage(url).then(turn).then(function (img) {
      if (!img) return null;
      var t = gl.createTexture();
      gl.bindTexture(gl.TEXTURE_2D, t);
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, img);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, WRAP[wrapS]);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, WRAP[wrapT]);
      return (textures[k] = t);
    });
    return textures[k];
  }

  // the game moved between Black's and Black 2's Unova: their files (and their zone, matrix and chunk
  // numbers) are separate, so what was loaded for the other one is let go
  PW3D.setGame = function (g) {
    if (g === PW3D.game) return;
    PW3D.game = g;
    PW3D.base = g === 3 ? 'sinnoh_frontier/' : g === 2 ? 'unova2/' : 'unova/';
    zones = null; chunks = {}; scene.matrix = -1; scene.cells = null;
    propModels = {}; propState = {}; gimSets = null; gimSet = {}; demos = {};
    battle = { state: 'none', models: {} };
    fetch(PW3D.base + 'zones.json').then(function (r) { return r.json(); }).then(function (z) { if (PW3D.game === g) zones = z; });
  };

  PW3D.setScene = function (zid, matrix, season) {
    scene.zone = zid;
    if (scene.matrix === matrix && scene.season === season) return;
    if (scene.season !== season) chunks = {};      // their textures differ by season
    scene.matrix = matrix; scene.season = season; scene.cells = null;
    fetch(PW3D.base + 'matrices/m' + matrix + '.json').then(function (r) { return r.json(); }).then(function (m) {
      if (scene.matrix !== matrix) return;
      // the season's chunk swaps (Black's map-replace condition 0, bw/mapreplace.py write_seasons)
      scene.cells = (m.seasonCells && m.seasonCells[season]) || m.cells; scene.width = m.width; scene.height = m.height;
    });
  };

  // the box around each group of a chunk (world units from the chunk's corner) and around all of them, to skip what
  // the camera can't see
  function groupBoxes(groups, pos, idx) {
    var all = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9];
    groups.forEach(function (g) {
      var b = g.box = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9];
      for (var i = g.first; i < g.first + g.count; i++) {
        var o = idx[i] * 10;
        for (var k = 0; k < 3; k++) { var v = pos[o + k] * 0.125; if (v < b[k]) b[k] = v; if (v > b[k + 3]) b[k + 3] = v; }
      }
      for (var k2 = 0; k2 < 3; k2++) { all[k2] = Math.min(all[k2], b[k2]); all[k2 + 3] = Math.max(all[k2 + 3], b[k2 + 3]); }
    });
    return all;
  }
  // is any of box b, moved by (ox, oz), in view? (false only if all its corners are beyond one side of the picture)
  function inView(m, b, ox, oz) {
    var out = 63;
    for (var i = 0; i < 8 && out; i++) {
      var x = b[i & 1 ? 3 : 0] + ox, y = b[i & 2 ? 4 : 1], z = b[i & 4 ? 5 : 2] + oz;
      var X = m[0] * x + m[4] * y + m[8] * z + m[12], Y = m[1] * x + m[5] * y + m[9] * z + m[13];
      var Z = m[2] * x + m[6] * y + m[10] * z + m[14], W = m[3] * x + m[7] * y + m[11] * z + m[15];
      out &= (X < -W ? 1 : 0) | (X > W ? 2 : 0) | (Y < -W ? 4 : 0) | (Y > W ? 8 : 0) | (Z < -W ? 16 : 0) | (Z > W ? 32 : 0);
    }
    return !out;
  }

  // the chunks and textures of places left behind are let go, or a long trip fills the graphics memory
  var MAX_CHUNKS = 90, useCount = 0;
  function dropOldChunks() {
    var names = Object.keys(chunks);
    if (names.length <= MAX_CHUNKS) return;
    names.filter(function (n) { return chunks[n].state === 'ready' && !chunks[n].texPending; })
      .sort(function (a, b) { return chunks[a].used - chunks[b].used; }).slice(0, names.length - MAX_CHUNKS + 20)
      .forEach(function (n) { gl.deleteBuffer(chunks[n].vbuf); gl.deleteBuffer(chunks[n].ibuf); delete chunks[n]; });
  }

  function loadChunk(name) {
    dropOldChunks();
    var c = chunks[name] = { state: 'loading', used: ++useCount };
    var base = PW3D.base + 'chunks/' + name;
    var season = scene.season;
    Promise.all([fetch(base + '.json').then(function (r) { return r.json(); }),
                 fetch(base + '.bin').then(function (r) { return r.arrayBuffer(); })]).then(function (res) {
      var info = res[0], buf = res[1], dv = new DataView(buf);
      var ng = dv.getUint32(4, true), nv = dv.getUint32(8, true), ni = dv.getUint32(12, true);
      var groups = [];
      for (var g = 0; g < ng; g++) {
        var o = 16 + 16 * g;
        groups.push({ tex: dv.getUint16(o, true), wrapS: dv.getUint8(o + 2), wrapT: dv.getUint8(o + 3),
          alpha: dv.getUint8(o + 4) / 31, cull: dv.getUint8(o + 5), flags: dv.getUint8(o + 6),
          first: dv.getUint32(o + 8, true), count: dv.getUint32(o + 12, true), gltex: null });
      }
      var vo = 16 + 16 * ng, io = vo + 20 * nv, big = nv > 0xFFFF;
      if (big && !uintIndices) { c.state = 'failed'; return; }
      c.vbuf = gl.createBuffer();
      gl.bindBuffer(gl.ARRAY_BUFFER, c.vbuf);
      gl.bufferData(gl.ARRAY_BUFFER, new Uint8Array(buf, vo, 20 * nv), gl.STATIC_DRAW);
      c.ibuf = gl.createBuffer();
      gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, c.ibuf);
      gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, big ? new Uint32Array(buf.slice(io, io + 4 * ni)) : new Uint16Array(buf.slice(io, io + 2 * ni)), gl.STATIC_DRAW);
      c.indexType = big ? gl.UNSIGNED_INT : gl.UNSIGNED_SHORT;
      c.indexSize = big ? 4 : 2;
      c.box = groupBoxes(groups, new Int16Array(buf.slice(vo, vo + 20 * nv)), big ? new Uint32Array(buf.slice(io, io + 4 * ni)) : new Uint16Array(buf.slice(io, io + 2 * ni)));
      var set = info.mapTextures[season % info.mapTextures.length];
      c.texPending = 0;     // its textures still loading (PW3D.sceneReady waits for them too)
      groups.forEach(function (g) {
        if (g.tex === 0xFFFF) return;
        var t = info.textures[g.tex];
        var url = PW3D.base + 'tex/' + (t.kind === 'map' ? set : info.buildingTextures) + '/' + t.name + '.png';
        c.texPending++;
        Promise.resolve(texture(url, g.wrapS, g.wrapT)).then(function (tex) { g.gltex = tex; },
          function () {}).then(function () { c.texPending--; });
      });
      c.groups = groups; c.info = info; c.state = 'ready';
    }).catch(function (e) { c.state = 'failed'; console.log('[chunk] ' + name + ' ' + e); });
  }

  // Is the map around world (x, z) - the chunk there and the 8 around it, with their textures - loaded?
  // The game holds a map's fade-in until it is (src/platform/web3d.c Web3D_SceneReady), so the player
  // doesn't arrive before the ground and buildings (whose heights place everyone) are there.
  PW3D.sceneReady = function (x, z) {
    if (!zones || !scene.cells) return false;
    nearChunks(x, z, 0, 2);     // starts loading them
    var cx = Math.floor(x / 512), cz = Math.floor(z / 512);
    for (var j = -1; j <= 1; j++) for (var i = -1; i <= 1; i++) {
      var X = cx + i, Z = cz + j;
      if (X < 0 || Z < 0 || X >= scene.width || Z >= scene.height) continue;
      var name = scene.cells[Z * scene.width + X], c = name && chunks[name];
      if (!name) continue;
      if (!c || c.state === 'loading' || (c.state === 'ready' && c.texPending > 0)) return false;
    }
    return true;
  };

  // the chunks around world (x, z) within `draw` cells: [{chunk, ox, oz}]; loads those within `load`
  function nearChunks(x, z, draw, load) {
    var out = [];
    if (!scene.cells) return out;
    var cx = Math.floor(x / 512), cz = Math.floor(z / 512);
    for (var j = -load; j <= load; j++) for (var i = -load; i <= load; i++) {
      var X = cx + i, Z = cz + j;
      if (X < 0 || Z < 0 || X >= scene.width || Z >= scene.height) continue;
      var name = scene.cells[Z * scene.width + X];
      if (!name) continue;
      if (!chunks[name]) loadChunk(name); else chunks[name].used = ++useCount;
      if (Math.abs(i) <= draw && Math.abs(j) <= draw && chunks[name].state === 'ready')
        out.push({ chunk: chunks[name], name: name, ox: X * 512, oz: Z * 512 });
    }
    return out;
  }

  // --- matrices (column-major Float32Array(16), as WebGL wants) ---
  function perspective(fovy, aspect, near, far) {
    var f = 1 / Math.tan(fovy / 2), nf = 1 / (near - far);
    return new Float32Array([f / aspect, 0, 0, 0, 0, f, 0, 0, 0, 0, (far + near) * nf, -1, 0, 0, 2 * far * near * nf, 0]);
  }
  function lookAt(eye, at, up) {
    var z = norm(sub(eye, at)), x = norm(cross(up, z)), y = cross(z, x);
    return new Float32Array([x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0,
      -dot(x, eye), -dot(y, eye), -dot(z, eye), 1]);
  }
  function mul(a, b) {
    var o = new Float32Array(16);
    for (var c = 0; c < 4; c++) for (var r = 0; r < 4; r++) {
      var s = 0; for (var k = 0; k < 4; k++) s += a[k * 4 + r] * b[c * 4 + k]; o[c * 4 + r] = s;
    }
    return o;
  }
  function sub(a, b) { return [a[0] - b[0], a[1] - b[1], a[2] - b[2]]; }
  function dot(a, b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
  function cross(a, b) { return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]; }
  function norm(a) { var l = Math.sqrt(dot(a, a)) || 1; return [a[0] / l, a[1] / l, a[2] / l]; }

  // a map's own moving textures (Black 2's a/0/6/8): map_scroll.json, texture set -> texture -> [u, v], 1/128ths of a
  // texture per 30 fps tick. Only the World Tournament's stadium has its set there (bw/b2_worldscreen.py).
  var mapScrolls = null;
  function mapScroll(c, g) {
    if (PW3D.base !== 'unova2/' || g.tex === 0xFFFF) return null;
    if (!mapScrolls) {
      mapScrolls = {};
      fetch(PW3D.base + 'gimmicks/map_scroll.json').then(function (r) { return r.json(); }).then(function (j) { mapScrolls = j; }).catch(function () {});
    }
    var set = mapScrolls[c.info.mapTextures[0]];
    return (set && set[c.info.textures[g.tex].name]) || null;
  }

  PW3D.camera = null;     // the last camera: {eye, at, mvp}

  // The camera comes from the game (cam3: eye, at in world units, halfFov a BW angle), which models
  // Black's field camera and the scripts' event camera (src/platform/web3d.c); without it, the
  // zone's field camera looking at `target`.
  // PW3D.blackFov: Black's own field of view (twice the camera's half angle, a/0/6/0 +0x12);
  // false = the converter's older reading of that value (radians), which shows more of the map.
  PW3D.blackFov = true;
  function viewOf(cam, target) {
    var at = [target[0] + cam.target[0], target[1] + cam.target[1], target[2] + cam.target[2]];
    var pitch = cam.pitch * Math.PI / 180, yaw = cam.yaw * Math.PI / 180, d = cam.distance;
    return { at: at, eye: [at[0] + d * Math.cos(pitch) * Math.sin(yaw), at[1] + d * Math.sin(pitch), at[2] + d * Math.cos(pitch) * Math.cos(yaw)] };
  }

  // The 3D picture's size: the screen's own pixels, up to MAX_PIXELS of them (a phone's or a 4K screen's full size
  // costs a lot for pictures this coarse), and fewer while the computer can't keep up with the game's 60 frames.
  var MAX_PIXELS = 1280 * 854, detail = 1, lastDraw = 0, slow = 0, timed = 0, good = 0, holdOff = 5, raised = false;
  function fitCanvas() {
    var now = performance.now(), dt = now - lastDraw;
    lastDraw = now;
    if (!(window.Module && Module.pwTurbo) && dt < 200) {      // (a longer gap is a menu, a battle or another tab)
      timed++;
      if (dt > 21) slow++;
      if (timed >= 120) {
        if (slow > 40) {
          if (raised) holdOff = Math.min(60, holdOff * 2);      // sharper was too much: longer until the next try
          detail = Math.max(0.5, detail * 0.8); good = 0; raised = false;
        } else if (slow > 4) good = 0;
        else if (detail < 1 && ++good >= holdOff) { detail = Math.min(1, detail / 0.8); good = 0; raised = true; }   // keeping up again
        timed = slow = 0;
      }
    }
    var d = window.devicePixelRatio || 1, w = canvas.clientWidth * d, h = canvas.clientHeight * d;
    var k = Math.min(1, Math.sqrt(MAX_PIXELS / Math.max(1, w * h))) * detail;
    w = Math.max(1, Math.round(w * k)); h = Math.max(1, Math.round(h * k));
    if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
  }
  PW3D.detail = function () { return [canvas.width, canvas.height, detail]; };

  // fadeY 0..16 and fadeColor (RGB555): the game's palette fade, applied to the 3D picture too.
  PW3D.draw = function (target, sprites, fadeY, fadeColor, cam3) {
    if (!gl) return;
    fitCanvas();
    quiet = fadeY >= 16;
    gl.viewport(0, 0, canvas.width, canvas.height);
    gl.clearColor(0, 0, 0, 1);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    var cam = zones && zones[scene.zone] && zones[scene.zone].camera;
    if (!cam) return;
    var view = cam3 || viewOf(cam, target);
    if (PW3D.debugView) view = PW3D.debugView;   // testing: {eye, at} in world units
    var at = view.at, eye = view.eye;
    var fovy = cam3 && PW3D.blackFov ? cam3.halfFov * 2 * 360 / 65536 : cam.fov;
    var proj = perspective(fovy * Math.PI / 180, canvas.width / canvas.height, Math.max(cam.near, 1), cam.far);
    var mvp = mul(proj, lookAt(eye, at, [0, 1, 0]));
    // a room that is a picture in Platinum too (zones.json `flat`: how many pixels of it are seen, top to
    // bottom): looked at from straight above, the people lying on it, the southernmost on top
    var flat = zones[scene.zone].flat;
    if (flat) {
      var fh = flat / 2, fw = fh * canvas.width / canvas.height;
      mvp = new Float32Array([1 / fw, 0, 0, 0, 0, 0, -0.001, 0, 0, -1 / fh, 0, 0, -at[0] / fw, at[2] / fh, 0, 1]);
      sprites = (sprites || []).map(function (s) {
        return { x: s.x, y: 1, z: s.z + 8, w: s.w, h: s.h, scale: s.scale, order: s.order, image: s.image };
      });
    }
    PW3D.camera = { eye: eye, at: at, mvp: mvp };

    gl.useProgram(prog);
    gl.uniformMatrix4fv(uloc(prog, 'uMVP'), false, mvp);
    var aPos = aloc(prog, 'aPos'), aUV = aloc(prog, 'aUV'), aCol = aloc(prog, 'aCol');
    var uTextured = uloc(prog, 'uTextured'), uAlpha = uloc(prog, 'uAlpha'),
      uAlphaTest = uloc(prog, 'uAlphaTest'), uOffset = uloc(prog, 'uOffset'), uMapUV = uloc(prog, 'uUVOff');
    gl.enableVertexAttribArray(aPos); gl.enableVertexAttribArray(aUV); gl.enableVertexAttribArray(aCol);
    gl.enable(gl.DEPTH_TEST);
    gl.frontFace(gl.CCW);
    var near = nearChunks(at[0], at[2], 1, 2);    // around where the camera looks (an event camera may look away from the player)
    // opaque and alpha-tested first, translucent after (without writing depth); only what's in view
    var seen = [];
    near.forEach(function (n) {
      if (!inView(mvp, n.chunk.box, n.ox, n.oz)) return;
      var v = { n: n, passes: [[], []] };
      n.chunk.groups.forEach(function (g) { if (g.cull !== 3 && inView(mvp, g.box, n.ox, n.oz)) v.passes[g.flags & 2 ? 1 : 0].push(g); });
      seen.push(v);
    });
    [false, true].forEach(function (pass) {
      seen.forEach(function (v) {
        var n = v.n, c = n.chunk, groups = v.passes[pass ? 1 : 0];
        if (!groups.length) return;
        gl.bindBuffer(gl.ARRAY_BUFFER, c.vbuf);
        gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, c.ibuf);
        gl.vertexAttribPointer(aPos, 3, gl.SHORT, false, 20, 0);
        gl.vertexAttribPointer(aUV, 2, gl.FLOAT, false, 20, 8);
        gl.vertexAttribPointer(aCol, 4, gl.UNSIGNED_BYTE, true, 20, 16);
        gl.uniform3fv(uOffset, [n.ox, 0, n.oz]);
        groups.forEach(function (g) {
          var translucent = pass;
          if (g.tex !== 0xFFFF && !(g.gltex instanceof WebGLTexture)) return;   // texture still loading
          if (g.cull === 0) gl.disable(gl.CULL_FACE);
          else { gl.enable(gl.CULL_FACE); gl.cullFace(g.cull === 1 ? gl.BACK : gl.FRONT); }
          if (g.gltex) { gl.bindTexture(gl.TEXTURE_2D, g.gltex); gl.uniform1f(uTextured, 1); } else gl.uniform1f(uTextured, 0);
          var sc = mapScroll(c, g), st = Math.floor(propFrame / 2);
          gl.uniform2f(uMapUV, sc && sc[0].length ? -sc[0][st % sc[0].length] / 128 : 0, sc && sc[1].length ? sc[1][st % sc[1].length] / 128 : 0);
          gl.uniform1f(uAlpha, g.alpha);
          gl.uniform1f(uAlphaTest, translucent ? 0.02 : 0.5);
          if (translucent) { gl.enable(gl.BLEND); gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA); gl.depthMask(false); }
          gl.drawElements(gl.TRIANGLES, g.count, c.indexType, g.first * c.indexSize);
          gl.disable(gl.BLEND); gl.depthMask(true);
        });
      });
    });
    gl.disableVertexAttribArray(aPos); gl.disableVertexAttribArray(aUV); gl.disableVertexAttribArray(aCol);
    gl.disable(gl.CULL_FACE);
    nearNow = near;
    drawProps(near, mvp);
    drawGimmicks(mvp);

    if (sprites && sprites.length) drawSprites(sprites, eye, at, mvp, flat);
    if (fadeY) {
      gl.disable(gl.DEPTH_TEST);
      gl.enable(gl.BLEND); gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
      gl.useProgram(fadeProg);
      gl.uniform4fv(uloc(fadeProg, 'uColor'),
        [(fadeColor & 31) / 31, ((fadeColor >> 5) & 31) / 31, ((fadeColor >> 10) & 31) / 31, Math.min(fadeY, 16) / 16]);
      var a = aloc(fadeProg, 'aCorner');
      gl.bindBuffer(gl.ARRAY_BUFFER, quadBuf);
      gl.enableVertexAttribArray(a); gl.vertexAttribPointer(a, 2, gl.FLOAT, false, 0, 0);
      gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
      gl.disableVertexAttribArray(a);
      gl.disable(gl.BLEND);
    }
  };

  function drawSprites(sprites, eye, at, mvp, flat) {
    // billboards facing the camera horizontally, standing on their feet but leaning back (top away
    // from the camera) by PW3D.spriteTilt degrees, so the flat GBA sprites don't look like upright
    // cardboard cut-outs from BW's high camera (fully facing the camera would be the camera's pitch)
    var right = norm(cross([0, 1, 0], sub(eye, at)));
    var away = norm([at[0] - eye[0], 0, at[2] - eye[2]]), t = PW3D.spriteTilt * Math.PI / 180;
    var up = [away[0] * Math.sin(t), Math.cos(t), away[2] * Math.sin(t)];
    if (flat) { right = [1, 0, 0]; up = [0, 0, -1]; }
    gl.useProgram(spriteProg);
    gl.uniformMatrix4fv(uloc(spriteProg, 'uMVP'), false, mvp);
    gl.uniform3fv(uloc(spriteProg, 'uRight'), right);
    gl.uniform3fv(uloc(spriteProg, 'uUp'), up);
    gl.uniform3fv(uloc(spriteProg, 'uEye'), eye);
    gl.uniform3fv(uloc(spriteProg, 'uStand'), PW3D.game === 3 && !flat ? away : [0, 0, 0]);
    // Everyone's picture goes into one texture, sent only when a picture or its place changed, and all are drawn
    // at once: a texture upload and a draw each, every frame, is what made crowds slow on weak graphics chips.
    // The 3D map hides them where it's in front; among themselves they keep the GBA's order (OAM slot: lower is
    // in front), so the highest slot comes first and none writes depth.
    var list = sprites.slice().sort(function (a, b) { return b.order - a.order; });
    var n = packSprites(list), v = spriteVerts, o = 0;
    if (!n) return;
    for (var i = 0; i < n; i++) {
      var s = list[i], x = s.x, y = s.y, z = s.z, lift = PW3D.game === 3 && !flat ? slopeLift(s.x, s.z) : 0;
      if (lift) { var d = norm(sub(eye, [x, y, z])); x += d[0] * lift; y += d[1] * lift; z += d[2] * lift; }
      var hw = s.w * (s.scale || 1) / 2, h = s.h * (s.scale || 1);
      var u0 = atlasAt[2 * i] / ATLAS_W, v0 = atlasAt[2 * i + 1] / ATLAS_H, u1 = u0 + s.w / ATLAS_W, v1 = v0 + s.h / ATLAS_H;
      for (var k = 0; k < 6; k++) {
        var right1 = k === 1 || k === 3 || k === 4, low = k === 2 || k === 4 || k === 5;   // two triangles
        v[o++] = x; v[o++] = y; v[o++] = z; v[o++] = 1;
        v[o++] = right1 ? hw : -hw; v[o++] = low ? 0 : h; v[o++] = right1 ? u1 : u0; v[o++] = low ? v1 : v0;
      }
    }
    var aAt = aloc(spriteProg, 'aAt'), aBox = aloc(spriteProg, 'aBox');
    if (!spriteBuf) spriteBuf = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, spriteBuf);
    gl.bufferData(gl.ARRAY_BUFFER, v.subarray(0, o), gl.DYNAMIC_DRAW);
    gl.enableVertexAttribArray(aAt); gl.vertexAttribPointer(aAt, 4, gl.FLOAT, false, 32, 0);
    gl.enableVertexAttribArray(aBox); gl.vertexAttribPointer(aBox, 4, gl.FLOAT, false, 32, 16);
    gl.depthMask(false);
    gl.drawArrays(gl.TRIANGLES, 0, 6 * n);
    gl.disableVertexAttribArray(aAt); gl.disableVertexAttribArray(aBox);
    gl.depthMask(true);
  }

  // The people's pictures side by side in one texture, a clear pixel between them (64 of up to 64x64 fit).
  // Two textures take turns, so the graphics card never waits for the one it's still drawing from.
  var ATLAS_W = 512, ATLAS_H = 1024, MAX_ATLAS = 128;
  var spriteVerts = new Float32Array(MAX_ATLAS * 48), spriteBuf = null;
  var atlasAt = new Uint16Array(MAX_ATLAS * 2), atlasTex = null, atlasTurn = 0, atlasKey = '';
  var atlas = new Uint8Array(ATLAS_W * ATLAS_H * 4), atlas32 = new Uint32Array(atlas.buffer), atlasTall = 0;
  function packSprites(list) {
    var x = 0, y = 0, row = 0, n = 0, key = '', i, r, c;
    for (i = 0; i < list.length && n < MAX_ATLAS; i++) {
      var s = list[i];
      if (x + s.w > ATLAS_W) { x = 0; y += row + 1; row = 0; }
      if (y + s.h > ATLAS_H) break;
      atlasAt[2 * n] = x; atlasAt[2 * n + 1] = y;
      key += s.w + 'x' + s.h + ',';
      x += s.w + 1; row = Math.max(row, s.h); n++;
    }
    var tall = y + row, changed = key !== atlasKey;
    if (changed) { atlas32.fill(0, 0, ATLAS_W * Math.max(tall, atlasTall)); atlasKey = key; atlasTall = tall; }
    for (i = 0; i < n; i++) {
      var im = list[i].image, w = list[i].w, h = list[i].h, from = new Uint32Array(im.buffer, im.byteOffset, w * h), at = atlasAt[2 * i + 1] * ATLAS_W + atlasAt[2 * i];
      for (r = 0; r < h; r++) for (c = 0; c < w; c++) {
        var q = from[r * w + c], to = at + r * ATLAS_W + c;
        if (atlas32[to] !== q) { atlas32[to] = q; changed = true; }
      }
    }
    if (!atlasTex) {
      atlasTex = [0, 1].map(function () {
        var t = gl.createTexture();
        gl.bindTexture(gl.TEXTURE_2D, t);
        gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, ATLAS_W, ATLAS_H, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
        return t;
      });
      changed = true;
    }
    if (changed && tall) {
      atlasTurn ^= 1;
      gl.bindTexture(gl.TEXTURE_2D, atlasTex[atlasTurn]);
      gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, ATLAS_W, tall, gl.RGBA, gl.UNSIGNED_BYTE, atlas.subarray(0, ATLAS_W * tall * 4));
    } else gl.bindTexture(gl.TEXTURE_2D, atlasTex[atlasTurn]);
    return n;
  }

  // Height of the ground at world (x, z): the converter samples the map model at each tile's centre.
  // Where that chunk hasn't loaded yet: the last height found (not 0, which is up in the air or under the
  // ground on maps whose ground isn't at 0 - Castelia's is at -111 - and put people on the buildings).
  // A chunk's `levels` are the tiles with a bridge or walkway over them, {tile: [low, high]}: `up` is whether who
  // stands there is on the upper one (src/platform/web3d.c: the engine's elevation).
  var lastGround = 0;
  function tileHeight(x, z, up) {
    if (!scene.cells) return lastGround;
    var cx = Math.floor(x / 512), cz = Math.floor(z / 512);
    if (cx < 0 || cz < 0 || cx >= scene.width || cz >= scene.height) return lastGround;
    var c = chunks[scene.cells[cz * scene.width + cx]];
    if (!c || c.state !== 'ready') return lastGround;
    var tx = Math.max(0, Math.min(31, Math.floor((x - cx * 512) / 16))), tz = Math.max(0, Math.min(31, Math.floor((z - cz * 512) / 16)));
    var t = tz * 32 + tx, two = c.info.levels && c.info.levels[t];
    return (lastGround = two ? two[up ? 1 : 0] : c.info.heights[t]);
  }

  // Between two tiles whose heights differ by a step, people walk along the slope (stairs, ramps; Sinnoh's Battle
  // Frontier has steep steps crossed sideways). A ledge (more than a step) stays an edge.
  var STEP = 24;
  PW3D.groundHeight = function (x, z, up) {
    var h = tileHeight(x, z, up), step = PW3D.game === 3 ? STEP : 17;
    var dx = ((x % 16) + 16) % 16 - 8, dz = ((z % 16) + 16) % 16 - 8, r = h, n;
    if (dx) {
      n = tileHeight(x + (dx < 0 ? -16 : 16), z, up);
      if (Math.abs(n - h) <= step) r += (n - h) * Math.abs(dx) / 16;
    }
    if (dz) {
      n = tileHeight(x, z + (dz < 0 ? -16 : 16), up);
      if (Math.abs(n - h) <= step) r += (n - h) * Math.abs(dz) / 16;
    }
    return (lastGround = r);
  };
  // how far a person on such a slope is drawn towards the camera, so the ground rising beside them doesn't cut them
  function slopeLift(x, z) {
    var h = tileHeight(x, z), most = 0;
    [-16, 16].forEach(function (d) {
      var e = Math.abs(tileHeight(x + d, z) - h);
      if (e <= STEP) most = Math.max(most, e);
    });
    return most * 1.5;
  }

  // --- BW's 3D cutscenes (Call3DDemo), converted by tools/pokemon_world/bw/demos.py ---
  // unova/demos/d<id>.json: frames, camera [pitch, yaw, roll (degrees), x, y, z] per frame, models;
  // a model's mesh (PWD1: f32 bone-local positions, a bone slot per vertex) and baked bone matrices
  // (3x4 rows per bone, every `step` frames). Each draw call has its own list of up to 60 bones.
  var DVS = [
    'attribute vec3 aPos; attribute float aBone; attribute vec2 aUV; attribute vec4 aCol;',
    'uniform mat4 uVP; uniform vec4 uBones[180]; uniform vec2 uUVOff; uniform vec2 uUVRot; varying vec2 vUV; varying vec4 vCol;',
    'void main() { int i = int(aBone) * 3; vec4 p = vec4(aPos, 1.0);',
    '  vec3 w = vec3(dot(uBones[i], p), dot(uBones[i + 1], p), dot(uBones[i + 2], p));',
    '  gl_Position = uVP * vec4(w, 1.0); vec2 t = aUV - 0.5;',
    '  vUV = vec2(t.x * uUVRot.x - t.y * uUVRot.y, t.x * uUVRot.y + t.y * uUVRot.x) + 0.5 + uUVOff; vCol = aCol; }'].join('\n');
  var demoProg = null, demos = {};

  // a model with baked bone matrices (bw/demos.py's write_model): mesh PWD1 + .anim
  function loadModel(base, m) {
    return Promise.all([fetch(base + m.mesh).then(function (r) { return r.arrayBuffer(); }),
                        fetch(base + m.anim).then(function (r) { return r.arrayBuffer(); })]).then(function (bufs) {
      var dv = new DataView(bufs[0]), ng = dv.getUint32(4, true), nv = dv.getUint32(8, true), ni = dv.getUint32(12, true);
      var groups = [];
      for (var g = 0; g < ng; g++) {
        var o = 16 + 16 * g;
        groups.push({ tex: dv.getUint16(o, true), ws: dv.getUint8(o + 2), wt: dv.getUint8(o + 3), alpha: dv.getUint8(o + 4),
                      cull: dv.getUint8(o + 5), flags: dv.getUint8(o + 6), first: dv.getUint32(o + 8, true), count: dv.getUint32(o + 12, true) });
      }
      var vo = 16 + 16 * ng, io = vo + 28 * nv;
      var vbuf = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, vbuf);
      gl.bufferData(gl.ARRAY_BUFFER, new Uint8Array(bufs[0], vo, 28 * nv), gl.STATIC_DRAW);
      var big = nv > 65535, ibuf = gl.createBuffer(); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ibuf);
      gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, big ? new Uint32Array(bufs[0].slice(io, io + 4 * ni)) : new Uint16Array(bufs[0].slice(io, io + 2 * ni)), gl.STATIC_DRAW);
      return { info: m, groups: groups, vbuf: vbuf, ibuf: ibuf, big: big, anim: new Float32Array(bufs[1]),
               tex: m.textures.map(function (t) { return base + 'tex/' + t; }) };
    });
  }

  // pictures the game draws itself onto a model (the World Tournament stadium's screen: the entrants' faces
  // and names). PW3D.setTextures(version, [{name, w, h, data}]): name ends a texture file's name
  var gameTex = {}, gameTexVersion = 0;
  PW3D.setTextures = function (version, list) {
    if (!gl || version === gameTexVersion) return;
    gameTexVersion = version;
    Object.keys(gameTex).forEach(function (k) { gl.deleteTexture(gameTex[k]); });
    gameTex = {};
    list.forEach(function (t) {
      var x = gameTex[t.name] = gl.createTexture();
      gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, x);
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, t.w, t.h, 0, gl.RGBA, gl.UNSIGNED_BYTE, t.data);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    });
  };
  function gameTexture(url) {
    if (url.indexOf('/stadium_') < 0) return null;
    return gameTex[url.slice(url.lastIndexOf('/') + 1, -4)] || null;
  }

  // draws models: list of {model, frame, vp} (vp: the full view-projection-world matrix)
  var modelPalette = null;
  function drawModels(list) {
    if (!list.length) return;
    if (!demoProg) demoProg = compile(DVS, FSL);
    if (!modelPalette) modelPalette = new Float32Array(180 * 4);
    var palette = modelPalette;
    gl.useProgram(demoProg);
    var uVP = uloc(demoProg, 'uVP');
    var aPos = aloc(demoProg, 'aPos'), aBone = aloc(demoProg, 'aBone'),
      aUV = aloc(demoProg, 'aUV'), aCol = aloc(demoProg, 'aCol');
    var uBones = uloc(demoProg, 'uBones'), uUVOff = uloc(demoProg, 'uUVOff'), uUVRot = uloc(demoProg, 'uUVRot'),
      uTextured = uloc(demoProg, 'uTextured'), uAlpha = uloc(demoProg, 'uAlpha'),
      uAlphaTest = uloc(demoProg, 'uAlphaTest'), uLight = uloc(demoProg, 'uLight');
    [aPos, aBone, aUV, aCol].forEach(function (a) { if (a >= 0) gl.enableVertexAttribArray(a); });
    gl.enable(gl.DEPTH_TEST);
    [false, true].forEach(function (pass) {
      list.forEach(function (it) {
        var m = it.model, info = m.info, nb = info.bones, step = info.step || 2, f = it.frame;
        if (pass && !it.alphas && !m.groups.some(function (g0) { return g0.flags & 2; })) return;
        gl.uniformMatrix4fv(uVP, false, it.vp);
        // a zone gimmick's model (drawGimmicks): its joints from one of its animations (it.anim, its own
        // step and frame) and its texture patterns / scrolling from others (it.pats / it.scrolls: [data, frame])
        var A = it.anim || m.anim, fj = it.anim ? it.animFrame : f;
        if (it.anim) step = it.animStep || 1;
        var nfr = A.length / (12 * nb), fk = Math.max(0, Math.min(nfr - 1, fj / step)), k0 = Math.floor(fk), k1 = Math.min(nfr - 1, k0 + 1), g = fk - k0;
        // a visibility animation (BVA0, baked as matrices: a hidden node's bones have zero scale): which bones it hides now
        var V = it.vis, vk = -1;
        if (V) vk = Math.max(0, Math.min(V.length / (12 * nb) - 1, Math.floor(it.visFrame / (it.visStep || 1))));
        gl.bindBuffer(gl.ARRAY_BUFFER, m.vbuf);
        gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, m.ibuf);
        gl.vertexAttribPointer(aPos, 3, gl.FLOAT, false, 28, 0);
        gl.vertexAttribPointer(aBone, 1, gl.UNSIGNED_SHORT, false, 28, 12);
        gl.vertexAttribPointer(aUV, 2, gl.FLOAT, false, 28, 16);
        gl.vertexAttribPointer(aCol, 4, gl.UNSIGNED_BYTE, true, 28, 24);
        m.groups.forEach(function (grp, gi) {
          var translucent = (grp.flags & 2) !== 0, alpha = grp.alpha;
          // a material animation (BMA0): the polygons' transparency at its frame (0: not drawn)
          (it.alphas || []).forEach(function (aa) {
            var al = aa[0][gi];
            if (al) { alpha = al[Math.min(al.length - 1, Math.floor(aa[1]))]; if (alpha < 31) translucent = true; }
          });
          if (translucent !== pass || !alpha) return;
          var bones = info.draws[gi] || [];
          for (var b = 0; b < bones.length && b < 60; b++) {
            var a0 = (k0 * nb + bones[b]) * 12, a1 = (k1 * nb + bones[b]) * 12;
            for (var q = 0; q < 12; q++) palette[b * 12 + q] = A[a0 + q] + (A[a1 + q] - A[a0 + q]) * g;
            if (vk >= 0) {
              var v0 = (vk * nb + bones[b]) * 12, lin = 0;   // rows of 4: the 3 x 3 part all zero
              for (var q2 = 0; q2 < 12; q2++) if ((q2 & 3) !== 3) lin += Math.abs(V[v0 + q2]);
              if (lin < 1e-6) for (var q3 = 0; q3 < 12; q3++) palette[b * 12 + q3] = 0;
            }
          }
          gl.uniform4fv(uBones, palette.subarray(0, 12 * Math.max(1, Math.min(60, bones.length))));
          var ti = grp.tex, pat = info.patterns[gi];
          if (pat) { for (var p = 0; p < pat.length; p++) if (pat[p][0] <= f) ti = pat[p][1]; }
          (it.pats || []).forEach(function (pp) {
            var pt = pp[0][gi];
            if (pt) for (var p2 = 0; p2 < pt.length; p2++) if (pt[p2][0] <= pp[1]) ti = pt[p2][1];
          });
          var sc = info.scroll[gi], uo = 0, vo = 0, turn = 0;
          if (sc) { if (sc[0].length) uo = sc[0][Math.floor(f) % sc[0].length]; if (sc[1].length) vo = sc[1][Math.floor(f) % sc[1].length]; }
          (it.scrolls || []).forEach(function (ss) {
            var s2 = ss[0][gi], sf = Math.floor(ss[1]);
            if (s2) { if (s2[0].length) uo = s2[0][sf % s2[0].length]; if (s2[1].length) vo = s2[1][sf % s2[1].length]; if (s2[2]) turn = s2[2][sf % s2[2].length]; }
          });
          // the files keep 1/128ths of a texture; Black moves the coordinates by -u, v (arm9 0x0206aea4 in Black 2)
          gl.uniform2f(uUVOff, -uo / 128, vo / 128); gl.uniform2f(uUVRot, Math.cos(turn), Math.sin(turn));
          var over = it.over && ti !== 0xFFFF && m.tex[ti] ? overTexture(it.over, m.tex[ti]) : null;   // a battle entrance's pictures
          var tex = over ? over : ti !== 0xFFFF && m.tex[ti] ? gameTexture(m.tex[ti]) || texture(m.tex[ti], grp.ws, grp.wt) : null;
          if (tex && !(tex instanceof WebGLTexture)) return;     // still loading
          gl.uniform1f(uTextured, tex ? 1 : 0);
          if (tex) { gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, tex); }
          gl.uniform1f(uAlpha, alpha / 31);
          // Black's lit battle models (bw/battlebg.py): colours baked at half scale, times twice the light
          var lc = it.light || [1, 1, 1];
          gl.uniform3fv(uLight, info.lit && info.lit[gi] ? [2 * lc[0], 2 * lc[1], 2 * lc[2]] : [1, 1, 1]);
          gl.uniform1f(uAlphaTest, over || (grp.flags & 1) ? 0.5 * alpha / 31 : 0.0);
          if (grp.cull === 0) gl.disable(gl.CULL_FACE); else { gl.enable(gl.CULL_FACE); gl.cullFace(grp.cull === 1 ? gl.BACK : grp.cull === 2 ? gl.FRONT : gl.FRONT_AND_BACK); }
          if (translucent) { gl.enable(gl.BLEND); gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA); gl.depthMask(false); }
          else { gl.disable(gl.BLEND); gl.depthMask(true); }
          gl.drawElements(gl.TRIANGLES, grp.count, m.big ? gl.UNSIGNED_INT : gl.UNSIGNED_SHORT, grp.first * (m.big ? 4 : 2));
        });
      });
    });
    gl.depthMask(true); gl.disable(gl.BLEND); gl.disable(gl.CULL_FACE);
    [aPos, aBone, aUV, aCol].forEach(function (a) { if (a >= 0) gl.disableVertexAttribArray(a); });
  }

  // --- BW's animated buildings ("static props": doors, fountains, the PC...), bw/buildings.py ---
  // a chunk lists its props: {key, uid, type, kind, m: 3x4 placement}; unova/props/<key>.json has
  // the building's clips (one per animation). kind 1: always playing, all its clips together (0x0218c040);
  // 3: always playing the clip of the time of day (0x0218c154; 0 morning, 1 day, 2 evening, 3 night);
  // 2: still on clip 0's first frame until the game plays a clip (PW3D.propCommand).
  var propModels = {};    // key -> {state, kind, type, clips: [model]}
  var propState = {};     // chunk name + index -> {clip, start, inverse, playing}
  var propFrame = 0;      // frames drawn (BW's props run at 30 frames a second: half our rate)
  var propBusy = 0;
  function loadProp(key) {
    if (propModels[key]) return propModels[key];
    var p = propModels[key] = { state: 'loading' };
    var base = PW3D.base + 'props/';
    fetch(base + key + '.json').then(function (r) { return r.json(); }).then(function (j) {
      p.kind = j.kind; p.type = j.type; p.frames = j.clips.map(function (c) { return c.frames; });
      return Promise.all(j.clips.map(function (c) { return loadModel(base, c); }));
    }).then(function (clips) { p.clips = clips; p.state = 'ready'; }).catch(function (e) { p.state = 'failed'; console.log('[prop] ' + key + ' ' + e); });
    return p;
  }
  // a kind 1 building's clips played together: the texture pattern's model (or the first clip's), moved by
  // the joint clip and scrolled by the others
  function propTogether(p, now) {
    var at = function (k) { return now % Math.max(1, p.frames[k]); }, base = 0, it;
    p.clips.forEach(function (c, k) { if (c.info.magic === 'BTP0') base = k; });
    it = { model: p.clips[base], frame: at(base), scrolls: [] };
    p.clips.forEach(function (c, k) {
      if (k === base) return;
      if (c.info.magic === 'BCA0') { it.anim = c.anim; it.animStep = c.info.step || 2; it.animFrame = at(k); }
      else if (c.info.magic === 'BTA0') it.scrolls.push([c.info.scroll, at(k)]);
    });
    return it;
  }
  PW3D.timeOfDay = 1;
  function propWorld(m, ox, oz) {   // column-major 4x4 of placement m (3x4 rows) moved by (ox, 0, oz)
    return new Float32Array([m[0], m[4], m[8], 0, m[1], m[5], m[9], 0, m[2], m[6], m[10], 0, m[3] + ox, m[7], m[11] + oz, 1]);
  }
  // a building's box, wide enough for anything it moves
  var PROP_BOX = [-320, -320, -320, 320, 640, 320];
  function drawProps(near, mvp) {
    if (PW3D.noProps) return;          // testing
    var list = [], now = propFrame / 2;
    propBusy = 0;
    near.forEach(function (n) {
      var props = n.chunk.info.props || [];
      props.forEach(function (pr, i) {
        var p = loadProp(pr.key);
        if (p.state !== 'ready') return;
        if (PW3D.propHidden.length && propHiddenAt(pr, n)) return;
        var show = inView(mvp, [PROP_BOX[0], PROP_BOX[1] + pr.m[7], PROP_BOX[2], PROP_BOX[3], PROP_BOX[4] + pr.m[7], PROP_BOX[5]], n.ox + pr.m[3], n.oz + pr.m[11]);
        var st = propState[n.name + ':' + i], clip = 0, f = 0;
        if (!show && !st) return;
        if (p.kind === 1 && p.clips.length > 1) {
          var both = propTogether(p, now);
          both.vp = mul(mvp, propWorld(pr.m, n.ox, n.oz));
          list.push(both);
          return;
        }
        if (p.kind === 1 || (p.kind === 3 && !st)) {
          if (p.kind === 3) clip = Math.min(PW3D.timeOfDay, p.clips.length - 1);
          var len = Math.max(1, p.frames[clip]); f = now % len;
        } else if (st) {
          clip = Math.min(st.clip, p.clips.length - 1);
          var len2 = Math.max(1, p.frames[clip]), t = Math.min(len2 - 1, now - st.start);
          if (st.loop) t = Math.floor(now - st.start) % len2;   // op 4: looping (the PC's screen, Black 0x021c97b8)
          else if (st.playing && now - st.start >= len2 - 1) st.playing = false;
          if (st.playing && !st.loop) propBusy++;
          f = st.inverse ? len2 - 1 - t : t;
        }
        if (show) list.push({ model: p.clips[clip], frame: f, vp: mul(mvp, propWorld(pr.m, n.ox, n.oz)) });
      });
    });
    balls.forEach(function (b) {      // the machine's balls (ops 6-8): clip 0's first frame until played
      var p = propModels[b.key], n = near.filter(function (nn) { return nn.name === b.chunk; })[0], f = 0;
      if (!n || !p || p.state !== 'ready') return;
      if (b.start >= 0) {
        var len = Math.max(1, p.frames[0]);
        f = Math.min(len - 1, now - b.start);
        if (b.playing && now - b.start >= len - 1) b.playing = false;
        if (b.playing) propBusy++;
      }
      list.push({ model: p.clips[0], frame: f, vp: mul(mvp, propWorld(b.m, n.ox, n.oz)) });
    });
    drawModels(list);
    propFrame++;
  }
  // the kind the scripts name a building by: its resource type through Black's table (Black 2 0x0218357c,
  // table 0x021ca920; Black's the same at 0x021d3dc4) - the League's lift, type 11, is kind 8, the PC's
  // type 7 kind 4, doors (1, 2, 3, 13-15) kind 1
  var PROP_KIND = [0, 1, 1, 1, 2, 0, 3, 4, 5, 6, 7, 8, 9, 1, 1, 1];
  function propKind(t) { return t < 16 ? PROP_KIND[t] : 0; }
  // hidden props (Black's BMSetVisible): the game's rules by type and matrix tile (pokeworld.js reads
  // them from Web_GetPropVis each frame into PW3D.propHidden: [type, x, z, ...])
  PW3D.propHidden = [];
  function propHiddenAt(pr, n) {
    var h = PW3D.propHidden, tx = (n.ox + pr.m[3]) / 16, tz = (n.oz + pr.m[11]) / 16;
    for (var k = 0; k + 2 < h.length; k += 3)
      if (h[k] === propKind(pr.type) && Math.abs(tx - h[k + 1] - 0.5) < 1.5 && Math.abs(tz - h[k + 2] - 0.5) < 1.5) return true;
    return false;
  }
  // the game asks for a prop's animation (src/bw_script.c): op 1 play clip `anim`, 2 the same backwards,
  // 3 pause, 4 play it looping; the prop of the scripts' kind `type` (propKind; 0xFFFF: any, 0xFFFE: a
  // door of type 1 or 2) standing on matrix tile (x, z)
  // ops 6-8, the healing / Hall of Fame machines (src/bw_cmds_a.inc BwMachineStep): 6 sets ball `anim` on
  // the machine of kind `type` within 5 tiles - building 98 of the machine's pack, at Black's offset from
  // it (0x021da098), unturned - 7 removes the balls, 8 plays their clip 0 and the machine's clip `anim`
  var BALL_AT = [[-4, 14, -3], [4, 14, -3], [9, 14, 4], [4, 14, 8], [-4, 14, 8], [-9, 14, 4]];
  var balls = [], ballHost = null;   // {key, chunk, m, start}; the machine's propState id
  var propSeq = -1, nearNow = [];
  PW3D.propCommand = function (seq, op, type, x, z, anim) {
    if (seq === propSeq) return propBusy;
    propSeq = seq;
    if (op === 7) { balls = []; ballHost = null; return propBusy; }
    if (op === 8) {
      balls.forEach(function (b) { b.start = propFrame / 2; b.playing = true; });
      if (ballHost) propState[ballHost] = { clip: anim, start: propFrame / 2, inverse: false, playing: true, loop: false };
      return propBusy + 1;
    }
    var best = null, bestD = op === 6 ? 5.5 : 3, bestPr = null, bestN = null;
    nearNow.forEach(function (n) {
      (n.chunk.info.props || []).forEach(function (pr, i) {
        var p = propModels[pr.key];
        if (type === 0xFFFE ? (pr.type !== 1 && pr.type !== 2) : (type !== 0xFFFF && propKind(pr.type) !== type)) return;
        var tx = (n.ox + pr.m[3]) / 16, tz = (n.oz + pr.m[11]) / 16;
        var d = Math.max(Math.abs(tx - x - 0.5), Math.abs(tz - z - 0.5));
        if (d < bestD) { bestD = d; best = n.name + ':' + i; bestPr = pr; bestN = n; }
      });
    });
    if (!best) return propBusy;
    if (op === 6) {
      var o = BALL_AT[anim % 6], key = bestPr.key.replace(/_\d+$/, '_98');
      if (anim === 0) balls = [];
      ballHost = best;
      loadProp(key);
      balls.push({ key: key, chunk: bestN.name, start: -1, playing: false,
                   m: [1, 0, 0, bestPr.m[3] + o[0], 0, 1, 0, bestPr.m[7] + o[1], 0, 0, 1, bestPr.m[11] + o[2]] });
      return propBusy;
    }
    if (op === 3) { if (propState[best]) propState[best].playing = false; return propBusy; }
    propState[best] = { clip: anim, start: propFrame / 2, inverse: op === 2, playing: true, loop: op === 4 };
    return op === 4 ? propBusy : propBusy + 1;
  };
  PW3D.propBusy = function () { return propBusy; };
  PW3D.debugProps = function () {   // testing: the near props, type @ matrix tile and whether hidden
    var out = [];
    nearNow.forEach(function (n) {
      (n.chunk.info.props || []).forEach(function (pr) {
        out.push(pr.key + ' t' + pr.type + ' @' + ((n.ox + pr.m[3]) / 16).toFixed(1) + ',' + ((n.oz + pr.m[11]) / 16).toFixed(1) + (propHiddenAt(pr, n) ? ' hidden' : ''));
      });
    });
    return out;
  };

  // --- Black's zone gimmick models (bw/gimmicks.py): the gyms' curtains and switches, N's Castle's Light
  // Stone, the Poke Balls of the scenes... The game keeps their state as Black's FLD_EXP_OBJ does
  // (src/bw_cmds_b.inc, Web_GetGimmicks): per object hidden, position (fx32 world), yaw; per animation
  // valid and its frame (fx32). An object draws its bind pose, its valid joint animation's pose at that
  // frame, and its valid texture patterns / scrolling at theirs.
  var gimSets = null, gimSet = {};
  PW3D.gimmicks = null;     // {set, objs: [{hidden, pos, yaw, anims: [[valid, frame]]}]}, from the game
  function loadGimSet(id) {
    if (!gimSets) {
      gimSets = 'loading';
      fetch(PW3D.base + 'gimmicks/sets.json').then(function (r) { return r.json(); })
        .then(function (j) { gimSets = j; }).catch(function (e) { console.log('[gimmick] ' + e); });
    }
    if (!(gimSets instanceof Array) || !gimSets[id]) return null;
    var name = gimSets[id];
    if (gimSet[name]) return gimSet[name];
    var s = gimSet[name] = { state: 'loading' }, base = PW3D.base + 'gimmicks/';
    fetch(base + name + '.json').then(function (r) { return r.json(); }).then(function (j) {
      s.objs = j.objs;
      return Promise.all(j.models.map(function (m) {
        return Promise.all([loadModel(base, m)].concat(m.anims.map(function (a) {
          return a.file ? fetch(base + a.file).then(function (r) { return r.arrayBuffer(); }).then(function (b) { return new Float32Array(b); }) : null;
        }))).then(function (r) { return { model: r[0], anims: m.anims, joints: r.slice(1) }; });
      }));
    }).then(function (models) { s.models = models; s.state = 'ready'; })
      .catch(function (e) { s.state = 'failed'; console.log('[gimmick] ' + name + ' ' + e); });
    return s;
  }
  function drawGimmicks(mvp) {
    var g = PW3D.gimmicks;
    if (!g || !g.set) return;
    var s = loadGimSet(g.set);
    if (!s || s.state !== 'ready') return;
    var list = [];
    g.objs.forEach(function (o, k) {
      if (o.hidden || k >= s.objs.length) return;
      var mk = s.models[s.objs[k]], it = { model: mk.model, frame: 0, pats: [], scrolls: [], alphas: [] };
      mk.anims.forEach(function (a, j) {
        var st = o.anims[j];
        if (!st || !st[0]) return;
        var f = st[1] / 4096;
        if (a.kind === 'jnt' && mk.joints[j] && !it.anim) { it.anim = mk.joints[j]; it.animStep = a.step || 1; it.animFrame = f; }
        else if (a.kind === 'vis' && mk.joints[j] && !it.vis) { it.vis = mk.joints[j]; it.visStep = a.step || 1; it.visFrame = f; }
        else if (a.kind === 'pat' && a.patterns) it.pats.push([a.patterns, f]);
        else if (a.kind === 'srt' && a.scroll) it.scrolls.push([a.scroll, f]);
        else if (a.kind === 'mat' && a.alpha) it.alphas.push([a.alpha, f]);
      });
      var c = Math.cos(o.yaw * Math.PI / 32768), sn = Math.sin(o.yaw * Math.PI / 32768);
      it.vp = mul(mvp, new Float32Array([c, 0, -sn, 0, 0, 1, 0, 0, sn, 0, c, 0, o.pos[0] / 4096, o.pos[1] / 4096, o.pos[2] / 4096, 1]));
      list.push(it);
    });
    drawModels(list);
  }

  // --- Black's battle entrances ("enceff": tools/pokemon_world/bw/enceff.py; the game picks one and counts its
  // frames, src/pw_unova_entrance.c). As one starts, the shown picture - the 3D map and the game's own over
  // it - is taken; the screen flashes white twice, then that picture folds, tears, ripples or breaks up, or a
  // cut-in runs over it, and it all fades to white or black. Black's field runs at 30 frames a second, its fades at 60
  // e: {kind (1 sheet, 2 tiles, 3 ripple, 4 cut-in), id, white (fades to white), face, hero, up, down (pictures)}
  var SHEETS = ['yasei1', 'yasei2', 'trnor', 'trmizu', 'symbol', 'zoroark'];
  var FLASH = 64, FADE = 48;
  var entr = {}, shot = null, shotCanvas = null, flatProg = null, flatBuf = null, run = null;
  function overTexture(over, url) {
    for (var k in over) if (url.slice(-k.length - 5) === '_' + k + '.png' || url.indexOf('_' + k + '_') > 0) return over[k];
    return null;
  }
  function loadEntrances() {
    var base = PW3D.base + 'enceff/', l = entr[base];
    if (l) return l;
    l = entr[base] = { state: 'loading', base: base, models: {} };
    fetch(base + 'enceff.json').then(function (r) { return r.json(); }).then(function (j) { l.info = j; l.state = 'ready'; })
      .catch(function (e) { l.state = 'failed'; console.log('[entrance] ' + e); });
    return l;
  }
  function entranceModel(l, info) {
    var m = l.models[info.anims.length ? info.mesh + info.anims[0].frames : info.mesh];
    if (m) return m;
    m = l.models[info.anims.length ? info.mesh + info.anims[0].frames : info.mesh] = { state: 'loading' };
    Promise.all([loadModel(l.base, info)].concat(info.anims.map(function (a) {
      return a.file ? fetch(l.base + a.file).then(function (r) { return r.arrayBuffer(); }).then(function (b) { return new Float32Array(b); }) : null;
    }))).then(function (x) {
      m.model = x[0]; m.data = x.slice(1); m.info = info; m.state = 'ready';
      m.frames = Math.max.apply(null, info.anims.map(function (a) { return a.frames; }));
      m.model.tex.forEach(function (t, i) { m.model.groups.forEach(function (g) { if (g.tex === i) texture(t, g.ws, g.wt); }); });
    }).catch(function (e) { m.state = 'failed'; console.log('[entrance] ' + info.mesh + ' ' + e); });
    return m;
  }
  function entranceParts(e) {
    var l = loadEntrances();
    if (l.state !== 'ready') return l.state === 'failed' ? null : 'loading';
    if (e.kind === 2 || e.kind === 3) return [];
    var list = e.kind === 1 ? [{ model: l.info.mesh[SHEETS[e.id]], delay: 0 }] : (l.info.cut[e.id] || {}).models;
    if (!list || !list[0].model) return null;
    var out = list.map(function (x) { return { m: entranceModel(l, x.model), delay: x.delay }; });
    if (out.some(function (x) { return x.m.state === 'failed'; })) return null;
    return out.some(function (x) { return x.m.state !== 'ready'; }) ? 'loading' : out;
  }
  // the sheets, ahead of the first battle
  PW3D.warmEntrances = function () {
    var l = loadEntrances();
    if (l.warm || l.state !== 'ready') return;
    l.warm = true;
    SHEETS.forEach(function (n) { entranceModel(l, l.info.mesh[n]); });
  };
  // 'loading', 'ready' or 'failed'
  PW3D.entranceState = function (e) {
    if (!gl) return 'failed';
    var p = entranceParts(e);
    if (p === null) return 'failed';
    if (p === 'loading') return p;
    var f = facesOf(e), wait = false;
    for (var k in f) if (f[k] instanceof Promise) wait = true;
    return wait ? 'loading' : 'ready';
  };
  // the texture names of the VS scenes -> their pictures
  var HEROES = ['', 'unova/enceff/face/f0', 'unova/enceff/face/f1', 'unova2/enceff/face/f47', 'unova2/enceff/face/f50'];
  function facesOf(e) {
    var o = {}, l = loadEntrances(), f = e.kind === 4 && l.info && (l.info.cut[e.id] || {}).faces;
    if (e.kind !== 4) return o;
    if (e.face) o.trwb_face001 = texture(l.base + 'face/f' + (e.face - 1) + '.png', 0, 0);
    for (var k in f) o[k] = texture(l.base + 'face/' + f[k] + '.png', 0, 0);
    var h = e.hero ? texture(HEROES[e.hero] + '.png', 0, 0) : gameTex.ee_hero;
    if (h) { o.trwb_hero_ine = h; o.trsw_hero01 = h; }
    if (!e.hero && gameTex.ee_hero2) o.trsw_hero02 = gameTex.ee_hero2;
    if (e.hero > 2 && o.trsw_lead01) {        // Iris's scene shows all of them
      o.trsw_hero01 = texture('unova2/enceff/face/f' + (e.hero === 3 ? 48 : 51) + '.png', 0, 0);
      o.trsw_hero02 = texture('unova2/enceff/face/f' + (e.hero === 3 ? 49 : 52) + '.png', 0, 0);
    }
    if (gameTex.ee_name_up) o.name_up = gameTex.ee_name_up;
    if (gameTex.ee_name_down) o.name_down = gameTex.ee_name_down;
    return o;
  }
  // takes the shown picture: call right after it was drawn
  PW3D.takeShot = function (over) {
    if (!shotCanvas) { shotCanvas = document.createElement('canvas'); shotCanvas.width = shotCanvas.height = 1024; }
    var c = shotCanvas.getContext('2d');
    c.imageSmoothingEnabled = false;
    c.drawImage(canvas, 0, 0, 1024, 768);        // the models' texture is 256 x 256, the screen its top 192 rows
    c.drawImage(over, 0, 0, 1024, 768);
    if (!shot) shot = gl.createTexture();
    gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, shot);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, shotCanvas);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    run = null;
  };
  // triangles of [x, y, z, u, v] with the taken picture, or one colour
  function flat(data, vp, color) {
    if (!flatProg) {
      flatProg = compile('attribute vec3 aP; attribute vec2 aT; uniform mat4 uM; varying vec2 v; void main() { gl_Position = uM * vec4(aP, 1.0); v = aT; }',
        'precision mediump float; varying vec2 v; uniform sampler2D uS; uniform vec4 uC; void main() { gl_FragColor = uC.a > 1.5 ? vec4(texture2D(uS, v).rgb, 1.0) : uC; }');
      flatBuf = gl.createBuffer();
    }
    var aP = aloc(flatProg, 'aP'), aT = aloc(flatProg, 'aT');
    gl.useProgram(flatProg);
    gl.uniformMatrix4fv(uloc(flatProg, 'uM'), false, vp);
    gl.uniform4fv(uloc(flatProg, 'uC'), color || [0, 0, 0, 2]);
    gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, shot);
    gl.bindBuffer(gl.ARRAY_BUFFER, flatBuf);
    gl.bufferData(gl.ARRAY_BUFFER, data instanceof Float32Array ? data : new Float32Array(data), gl.DYNAMIC_DRAW);
    gl.enableVertexAttribArray(aP); gl.enableVertexAttribArray(aT);
    gl.vertexAttribPointer(aP, 3, gl.FLOAT, false, 20, 0); gl.vertexAttribPointer(aT, 2, gl.FLOAT, false, 20, 12);
    if (color) { gl.enable(gl.BLEND); gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA); } else gl.disable(gl.BLEND);
    gl.drawArrays(gl.TRIANGLES, 0, data.length / 5);
    gl.disableVertexAttribArray(aP); gl.disableVertexAttribArray(aT); gl.disable(gl.BLEND);
  }
  var IDENT = new Float32Array([1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]);
  var SCREEN = [-1, 1, 0, 0, 0, -1, -1, 0, 0, 0.75, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, -1, -1, 0, 0, 0.75, 1, -1, 0, 1, 0.75];
  function whole(color) { gl.disable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE); flat(SCREEN, IDENT, color); }
  function view(dist) {          // Black's 40 degree camera, straight on, `dist` away; its 4:3 picture fills ours
    var P = perspective(2 * Math.asin(1398 / 4096), 4 / 3, 1, 4096);
    return mul(P, new Float32Array([1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, -dist, 1]));
  }
  // the tiles (overlays 77, 79, 81): 7: 32-pixel ones turn over one after another; 8: 16-pixel ones fly off, from
  // three places outwards. true once all are gone
  function stepTiles(r) {
    var n = r.cols * r.rows, i, t;
    if (r.id === 7) { if (r.tick < n) r.tiles[r.tick].on = true; }
    else if (r.tick % 2 === 0) {
      var next = r.tick ? [] : [0x33, 0x95, 0x5B];
      if (r.tick) r.edge.forEach(function (k) {
        var x = k % r.cols;
        if (x) next.push(k - 1);
        if (x < r.cols - 1) next.push(k + 1);
        if (k >= r.cols) next.push(k - r.cols);
        if (k < n - r.cols) next.push(k + r.cols);
      });
      r.edge = next.filter(function (k) { if (r.tiles[k].on) return false; return (r.tiles[k].on = true); });
    }
    r.tick++;
    var left = 0;
    for (i = 0; i < n; i++) {
      t = r.tiles[i];
      if (t.on && !t.done) {
        if (r.id === 7) {        // once round, then half a turn more: its back can't be seen
          t.turn += 0x1000;
          if (t.turn >= 0x18000) t.done = true;
        } else {
          t.z += t.speed; t.speed += 1; t.turn = Math.min(0x8000, t.turn + 0x200);
          if (t.z >= 256) t.done = true;
        }
      }
      if (!t.done) left++;
    }
    return !left;
  }
  function drawTiles(r) {
    var d = [], w = 256 / r.cols, h = 192 / r.rows;
    r.tiles.forEach(function (t, k) {
      if (t.done) return;
      var a = t.turn / 0x10000 * 2 * Math.PI, c = Math.cos(a), s = Math.sin(a), x = k % r.cols, y = Math.floor(k / r.cols);
      if (r.id === 7 && c <= 0) return;
      var cx = (x + 0.5) * w - 128, cy = 96 - (y + 0.5) * h;
      function v(i, j) { d.push(cx + (i - 0.5) * w * c, cy + (0.5 - j) * h, t.z - (i - 0.5) * w * s, (x + i) / r.cols, (y + j) / r.rows * 0.75); }
      v(0, 0); v(0, 1); v(1, 0); v(1, 0); v(0, 1); v(1, 1);
    });
    if (d.length) flat(d, view(264.4));
  }
  // the ripple (overlay 78): a sheet of 33 x 25 points, its middle pushed up seven times
  function stepRipple(r) {
    var h = r.h, v = r.v, x, y, k, o = h.slice();
    if (r.pushes < 7 && r.tick % r.every === 0) { o[412] = h[412] = r.push; r.pushes++; }
    for (y = 1; y < 24; y++) for (x = 1; x < 32; x++) {
      k = y * 33 + x;
      v[k] += (o[k - 1] + o[k + 1] + o[k - 33] + o[k + 33]) / 4 - o[k];
      h[k] = Math.max(-1, Math.min(1, o[k] + v[k]));
    }
    r.tick++;
  }
  function drawRipple(r) {
    var d = new Float32Array(32 * 24 * 30), n = 0;
    function v(x, y) { d[n++] = x - 16; d[n++] = 12 - y; d[n++] = Math.min(r.h[y * 33 + x] * 64, 31); d[n++] = x / 32; d[n++] = y / 24 * 0.75; }
    for (var y = 0; y < 24; y++) for (var x = 0; x < 32; x++) { v(x, y); v(x, y + 1); v(x + 1, y); v(x + 1, y); v(x, y + 1); v(x + 1, y + 1); }
    flat(d, view(33.05));
  }
  function newRun(e) {
    var r = { e: e, id: e.id, tick: 0, over: false }, i;
    if (e.kind === 2) {
      r.cols = e.id === 7 ? 8 : 16; r.rows = e.id === 7 ? 6 : 12; r.tiles = []; r.edge = [];
      for (i = 0; i < r.cols * r.rows; i++) r.tiles.push({ on: false, done: false, turn: 0, z: 0, speed: 1 });
    } else if (e.kind === 3) {
      r.h = new Array(825).fill(0); r.v = new Array(825).fill(0); r.pushes = 0;
      r.every = e.id === 2 ? 8 : 2; r.push = e.id === 2 ? 0.25 : 0x555 / 4096;
    }
    return r;
  }
  // draws frame t (the game's, 60 a second); true once it is over (the screen is then all white or black)
  PW3D.drawEntrance = function (e, t) {
    fitCanvas();
    gl.viewport(0, 0, canvas.width, canvas.height);
    var end = e.white ? 1 : 0, parts = entranceParts(e), fade = -1;     // fade: frames since the last fade began
    gl.depthMask(true);
    gl.clearColor(e.kind === 2 || e.kind === 3 ? end : 0, e.kind === 2 || e.kind === 3 ? end : 0, e.kind === 2 || e.kind === 3 ? end : 0, 1);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    if (t < FLASH) {
      var q = t % 32;
      whole(); whole([1, 1, 1, (q < 16 ? q : 32 - q) / 16]);
      return false;
    }
    if (!run) run = newRun(e);
    var f = (t - FLASH) / 2, want = Math.floor(f);
    if (e.kind === 2) {
      while (run.tick < want && !run.over) { run.over = stepTiles(run); if (run.over) run.endAt = run.tick * 2; }
      gl.enable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE);
      drawTiles(run);
      if (run.over) fade = 3 * (t - FLASH - run.endAt);
    } else if (e.kind === 3) {
      while (run.tick < want) stepRipple(run);
      gl.enable(gl.DEPTH_TEST); gl.disable(gl.CULL_FACE);
      drawRipple(run);
      fade = t - FLASH - 2 * (e.id === 2 ? 50 : 55);
    } else if (e.kind === 1) {
      var m = parts[0].m, turn = new Float32Array([1, 0, 0, 0, 0, 0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1]);
      drawModels([{ model: m.model, frame: 0, vp: mul(view(528), turn), anim: m.data[0], animStep: m.info.anims[0].step || 1,
                    animFrame: Math.min(f, m.frames - 1), over: { direct: shot } }]);
      fade = t - FLASH - 2 * (m.frames - 20);
    } else {
      whole();
      gl.clear(gl.DEPTH_BUFFER_BIT);
      // the cut-ins' camera is flat, 96 units high (and 128 wide; ours is as wide as the picture)
      var hw = 48 * canvas.width / canvas.height, over = facesOf(e), last = 0;
      var vp = new Float32Array([1 / hw, 0, 0, 0, 0, 1 / 48, 0, 0, 0, 0, -1 / 512, 0, 0, 0, 0, 1]);
      drawModels(parts.map(function (p) {
        var it = { model: p.m.model, frame: 0, vp: vp, over: over, alphas: [], pats: [], scrolls: [] };
        last = Math.max(last, p.m.frames + p.delay);
        p.m.info.anims.forEach(function (a, i) {
          var af = Math.max(0, Math.min(f - p.delay, a.frames - 1));
          if (a.kind === 'jnt') { it.anim = p.m.data[i]; it.animStep = a.step || 1; it.animFrame = af; }
          else if (a.kind === 'vis') { it.vis = p.m.data[i]; it.visStep = a.step || 1; it.visFrame = af; }
          else if (a.kind === 'mat') it.alphas.push([a.alpha, af]);
          else if (a.kind === 'pat') it.pats.push([a.patterns, af]);
          else if (a.kind === 'srt') it.scrolls.push([a.scroll, af]);
        });
        return it;
      }));
      fade = t - FLASH - 2 * last;
    }
    if (fade >= 0) whole([end, end, end, Math.min(16, Math.floor(fade / 3)) / 16]);
    return fade >= FADE;
  };

  PW3D.demoFov = 40;          // degrees
  PW3D.demoCamMode = 0;       // camera convention (see demoCamera)

  function loadDemo(id) {
    if (demos[id]) return demos[id];
    var d = demos[id] = { state: 'loading' };
    var base = PW3D.base + 'demos/';
    fetch(base + 'd' + id + '.json').then(function (r) { return r.json(); }).then(function (j) {
      d.info = j;
      return Promise.all(j.models.map(function (m) { return loadModel(base, m); }));
    }).then(function (models) { d.models = models; d.state = 'ready'; }).catch(function (e) { d.state = 'failed'; console.log('[demo] ' + e); });
    return d;
  }

  // BW's demo camera: pitch, yaw, roll in degrees, then the camera's position.
  // Orientation R = Ry(yaw) Rx(pitch) Rz(roll); the camera looks down its -z axis.
  function demoCamera(c) {
    var D = Math.PI / 180, px = c[0] * D, py = c[1] * D, pz = c[2] * D;
    var cx = Math.cos(px), sx = Math.sin(px), cy = Math.cos(py), sy = Math.sin(py), cz = Math.cos(pz), sz = Math.sin(pz);
    function m3(a, b) { var o = []; for (var r = 0; r < 3; r++) for (var k = 0; k < 3; k++) o[r * 3 + k] = a[r * 3] * b[k] + a[r * 3 + 1] * b[3 + k] + a[r * 3 + 2] * b[6 + k]; return o; }
    var RY = [cy, 0, sy, 0, 1, 0, -sy, 0, cy], RX = [1, 0, 0, 0, cx, -sx, 0, sx, cx], RZ = [cz, -sz, 0, sz, cz, 0, 0, 0, 1];
    var R = PW3D.demoCamMode === 1 ? m3(m3(RX, RY), RZ) : m3(m3(RY, RX), RZ);
    var e = [c[3], c[4], c[5]];
    return new Float32Array([R[0], R[1], R[2], 0, R[3], R[4], R[5], 0, R[6], R[7], R[8], 0,   // view = R^T (p - e)
      -(R[0] * e[0] + R[3] * e[1] + R[6] * e[2]), -(R[1] * e[0] + R[4] * e[1] + R[7] * e[2]), -(R[2] * e[0] + R[5] * e[1] + R[8] * e[2]), 1]);
  }

  PW3D.demoReady = function (id) { return loadDemo(id).state === 'ready'; };

  // draws cutscene `id` at `frame` (its own 30 fps frames); until it has loaded the screen is black
  PW3D.drawDemo = function (id, frame) {
    if (!gl) return;
    fitCanvas();
    gl.viewport(0, 0, canvas.width, canvas.height);
    gl.clearColor(0, 0, 0, 1);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    var d = loadDemo(id);
    if (d.state !== 'ready') return;
    if (!demoProg) demoProg = compile(DVS, FS);
    var cams = d.info.camera, f = Math.max(0, Math.min(cams.length - 1, frame));
    var c0 = cams[Math.floor(f)], c1 = cams[Math.min(cams.length - 1, Math.floor(f) + 1)], t = f - Math.floor(f);
    var cam = c0.map(function (v, i) { return v + (c1[i] - v) * t; });
    // near plane: a person is ~3 units tall here - at 4 a low camera (Black 2's cargo plane on the
    // runway) lost the ground in front of it; far: the largest scenes reach ~3000 units
    var vp = mul(perspective(PW3D.demoFov * Math.PI / 180, canvas.width / canvas.height, 0.5, 12000), demoCamera(cam));
    var season = new Date().getMonth() % 4;     // like BW: January is spring
    drawModels(d.models.filter(function (m) { return m.info.season === undefined || m.info.season === season; })
      .map(function (m) { return { model: m, frame: f, vp: vp }; }));
  };

  // --- Black's battle backgrounds and platforms (bw/battlebg.py; the game picks them as Black does,
  // src/platform/web3d.c's Web3D battle piece). unova/battle/battle.json: bgs / stages [per season a
  // model key], models {key: model}, camera: Black's default battle camera and the platforms' places.
  // Black 2's (later Unova, its zone numbers with bit 16 set) are in unova2/battle/: its platforms are
  // {player, foe}, each side its own model
  var battles = {};
  var battle = null;
  PW3D.battleBase = 'unova/';
  function loadBattle(base) {
    battle = battles[base] = battles[base] || { state: 'none', models: {}, base: base };
    PW3D.battleBase = base;
    var b = battle;
    if (b.state !== 'none') return b;
    b.state = 'loading';
    fetch(base + 'battle/battle.json').then(function (r) { return r.json(); })
      .then(function (j) { b.info = j; b.state = 'ready'; })
      .catch(function (e) { b.state = 'failed'; console.log('[battle] ' + e); });
    return b;
  }
  function battleModel(key) {
    var m = battle.models[key];
    if (!m) {
      m = battle.models[key] = { state: 'loading' };
      loadModel(battle.base + 'battle/', battle.info.models[key]).then(function (mm) { m.model = mm; m.state = 'ready'; })
        .catch(function (e) { m.state = 'failed'; console.log('[battle] ' + key + ' ' + e); });
    }
    return m.state === 'ready' ? m.model : null;
  }
  function translate(m, p) {     // m * T(p), column-major
    var t = new Float32Array([1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, p[0], p[1], p[2], 1]);
    return mul(m, t);
  }
  // Black's battle camera sees a 256x192 screen (aspect 1.35); ours is 240x160 (1.5) and its Pokémon
  // stand where pokeemerald-expansion puts them. So Black's camera is kept (its vertical field of
  // view over our 160 lines, square pixels) and only its picture is moved, so that the foe's
  // platform centre comes under our foe (PW3D.battleFit.foe, GBA pixels). The player's platform then
  // lands where Black has it too: at our player's x, its centre just below the screen (Black: below
  // its 192 lines), the text box covering the rest.
  PW3D.battleFit = { foe: [176, 72] };
  function battleProjection(cam) {
    var proj = perspective(2 * Math.atan2(cam.sin, cam.cos), cam.aspect, cam.near, cam.far);
    var vp = mul(proj, lookAt(cam.eye, cam.at, [0, 1, 0]));
    function ndc(p) {
      var x = vp[0] * p[0] + vp[4] * p[1] + vp[8] * p[2] + vp[12], y = vp[1] * p[0] + vp[5] * p[1] + vp[9] * p[2] + vp[13],
        w = vp[3] * p[0] + vp[7] * p[1] + vp[11] * p[2] + vp[15];
      return [x / w, y / w];
    }
    var f = ndc(cam.foe), fit = PW3D.battleFit;
    var tf = [fit.foe[0] / 120 - 1, 1 - fit.foe[1] / 80];
    var sx = cam.aspect / 1.5, sy = 1;
    var ox = tf[0] - sx * f[0], oy = tf[1] - sy * f[1];
    var screen = new Float32Array([sx, 0, 0, 0, 0, sy, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]);
    var shift = new Float32Array([1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, ox, oy, 0, 1]);
    PW3D.battleFitScale = [sx, sy];
    return mul(shift, mul(screen, vp));
  }
  // Black's battle light for an outdoor background (bw/battlebg.py's notes, 0x0201493c): the zone's
  // light table (or its weather's), the entry whose time is the first after now (0x02014a80)
  PW3D.battleTime = null;     // testing: [hour, minute] instead of the clock
  PW3D.battleSeason = null;   // testing: a season (0 spring .. 3 winter) instead of the month
  function battleLight(L, zone, season) {
    var w = L.zoneWeather[zone] || 0, name = w && L.weather[w] ? L.weather[w] : (L.zones[zone] || [])[season];
    var t = L.files[name];
    if (!t || !t.length) return null;
    var d = new Date(), hm = PW3D.battleTime || [d.getHours(), d.getMinutes()];
    var now = hm[0] * 3600 + hm[1] * 60, prev = 0, i;
    for (i = 0; i < t.length; i++) {
      var ti = L.hours[season][t[i][0]] * 3600 + t[i][1] * 60;
      if (prev <= now && ti > now) break;
      prev = ti;
    }
    var c = t[i % t.length][2];
    return [(c & 31) / 31, ((c >> 5) & 31) / 31, ((c >> 10) & 31) / 31];
  }

  // bg / stage: Black's background and platform numbers; flags: 1 the background type is seasonal
  // ([1] of a/1/5/2 file 0), 2 outdoor ([0]: lit by the field's light); frame: the game's frame
  // counter (60 per second; Black's models run at 30); zone: Black's zone (its light)
  PW3D.drawBattle = function (bg, stage, flags, frame, zone, fadeY, fadeColor) {
    if (!gl) return;
    fitCanvas();
    gl.viewport(0, 0, canvas.width, canvas.height);
    gl.clearColor(0, 0, 0, 1);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    var b = loadBattle(zone & 0x10000 ? 'unova2/' : 'unova/');
    zone &= 0xFFFF;
    if (b.state !== 'ready') return;
    var info = b.info, cam = info.camera;
    var realSeason = PW3D.battleSeason !== null ? PW3D.battleSeason : new Date().getMonth() % 4;   // like Black: January is spring
    var season = (flags & 1) ? realSeason : 0;
    var light = (flags & 2) && info.light ? battleLight(info.light, zone, realSeason) : null;
    var vp = battleProjection(cam), list = [];
    function add(key, pos) {
      if (!key) return;
      var m = battleModel(key);
      if (!m) return;
      var nf = m.info.frames || 0, f = frame / 2;
      list.push({ model: m, frame: nf > 0 ? f % nf : 0, vp: pos ? translate(vp, pos) : vp, light: light });
    }
    var bgs = info.bgs[bg], st = info.stages[stage];
    add(bgs && bgs[season], null);
    if (st && !Array.isArray(st)) {     // Black 2's: a model per side
      add(st.foe[season], cam.foe);
      add(st.player[season], cam.player);
    } else {
      add(st && st[season], cam.foe);
      add(st && st[season], cam.player);
    }
    drawModels(list);
    if (fadeY) {
      gl.disable(gl.DEPTH_TEST);
      gl.enable(gl.BLEND); gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
      gl.useProgram(fadeProg);
      gl.uniform4fv(uloc(fadeProg, 'uColor'),
        [(fadeColor & 31) / 31, ((fadeColor >> 5) & 31) / 31, ((fadeColor >> 10) & 31) / 31, Math.min(fadeY, 16) / 16]);
      var a = aloc(fadeProg, 'aCorner');
      gl.bindBuffer(gl.ARRAY_BUFFER, quadBuf);
      gl.enableVertexAttribArray(a); gl.vertexAttribPointer(a, 2, gl.FLOAT, false, 0, 0);
      gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
      gl.disableVertexAttribArray(a);
      gl.disable(gl.BLEND);
    }
  };
})();
