// Pokémon World web build: the page side of the game (loaded before the game code).
// Draws frames, paces the game at 60 frames a second, reads keys and touch buttons,
// and keeps the save in the browser.

var Module = typeof Module !== 'undefined' ? Module : {};

(function () {
  var W = 240, H = 160;
  var FRAME_MS = 1000 / 59.7275; // the GBA's frame rate
  var SAVE_KEY = 'pokemon-world-save-v1';

  // GBA key bits
  var KEY = { A: 1, B: 2, SELECT: 4, START: 8, RIGHT: 16, LEFT: 32, UP: 64, DOWN: 128, R: 256, L: 512 };
  var keyboard = {
    ArrowUp: KEY.UP, ArrowDown: KEY.DOWN, ArrowLeft: KEY.LEFT, ArrowRight: KEY.RIGHT,
    KeyZ: KEY.A, KeyX: KEY.B, Enter: KEY.START, Backspace: KEY.SELECT, ShiftRight: KEY.SELECT,
    KeyA: KEY.L, KeyS: KEY.R,
    KeyW: KEY.UP, KeyK: KEY.A, KeyJ: KEY.B
  };
  var heldKeyboard = 0, heldTouch = 0, heldScript = 0, scriptFrames = 0, sentKeys = -1;

  function sendKeys() {
    var k = heldKeyboard | heldTouch | heldScript;
    if (k !== sentKeys && Module._Web_SetKeys) {
      Module._Web_SetKeys(k);
      sentKeys = k;
    }
  }

  window.addEventListener('keydown', function (e) {
    var bit = keyboard[e.code];
    if (bit) { heldKeyboard |= bit; sendKeys(); e.preventDefault(); }
  });
  window.addEventListener('keyup', function (e) {
    var bit = keyboard[e.code];
    if (bit) { heldKeyboard &= ~bit; sendKeys(); e.preventDefault(); }
  });
  window.addEventListener('blur', function () { heldKeyboard = 0; heldTouch = 0; sendKeys(); });

  // On-screen buttons: any element with data-key="A", "UP", ... (several fingers at once).
  function touchKeys(touches) {
    var k = 0;
    for (var i = 0; i < touches.length; i++) {
      var el = document.elementFromPoint(touches[i].clientX, touches[i].clientY);
      while (el && el !== document.body) {
        if (el.dataset && el.dataset.key) {
          el.dataset.key.split(' ').forEach(function (n) { k |= KEY[n] || 0; });
          break;
        }
        el = el.parentElement;
      }
    }
    return k;
  }
  function onTouch(e) {
    if (!e.target.closest || !e.target.closest('.pad')) return;
    var k = touchKeys(e.touches);
    if (k !== heldTouch && navigator.vibrate && (k & ~heldTouch)) navigator.vibrate(8);
    heldTouch = k;
    document.querySelectorAll('[data-key]').forEach(function (b) {
      var bits = 0;
      b.dataset.key.split(' ').forEach(function (n) { bits |= KEY[n] || 0; });
      b.classList.toggle('down', (heldTouch & bits) === bits && bits !== 0);
    });
    sendKeys();
    e.preventDefault();
  }
  ['touchstart', 'touchmove', 'touchend', 'touchcancel'].forEach(function (t) {
    document.addEventListener(t, onTouch, { passive: false });
  });
  // Mouse, for trying the buttons on a computer.
  document.addEventListener('mousedown', function (e) {
    var b = e.target.closest && e.target.closest('[data-key]');
    if (!b) return;
    var bits = 0;
    b.dataset.key.split(' ').forEach(function (n) { bits |= KEY[n] || 0; });
    heldTouch |= bits; sendKeys();
    var up = function () { heldTouch &= ~bits; sendKeys(); window.removeEventListener('mouseup', up); };
    window.addEventListener('mouseup', up);
  });

  // Frames
  var canvas, ctx, image;
  Module.pwPresentFrame = function (ptr) {
    if (!canvas) {
      canvas = document.getElementById('screen');
      ctx = canvas.getContext('2d');
      image = ctx.createImageData(W, H);
    }
    image.data.set(HEAPU8.subarray(ptr, ptr + W * H * 4));
    ctx.putImageData(image, 0, 0);
    draw3D();
  };

  // Unova (src/platform/web3d.c, platform/web/unova3d.js): the game says which BW zone is on
  // screen, where its camera is and which map sprites it left out of the picture; draw them in 3D.
  var stack3D, on3D = false, ok3D = null;
  var PLAYER_SCALE = 1.25;   // Unova: how much bigger the player's sprite is drawn
  var FRONTIER_SCALE = 1.2;  // Sinnoh's Battle Frontier: the same for the Gen 3 sprites among Platinum's people
  var SPRITE_FOOT = 8;        // a map sprite's feet are this far above its bottom edge (GBA pixels)
  function draw3D() {
    if (!Module._Web_Get3DScene || !window.PW3D) return;
    var p = Module._Web_Get3DScene() >> 2, u = HEAPU32, s = HEAP32;
    var raw = u[p], zone = raw & 0xFFFF;
    // the zone's bit 16: Black 2's later Unova (its own files, unova2/), else Black's (src/platform/web3d.c)
    // bit 17: Sinnoh's Battle Frontier, Platinum's (sinnoh_frontier/)
    if (PW3D.setGame && (raw || u[p + 31])) PW3D.setGame(raw & 0x20000 ? 3 : (raw || u[p + 35]) & 0x10000 ? 2 : 1);
    if (!stack3D) stack3D = document.getElementById('screen-stack');
    // a battle in Unova: Black's battle background and platforms (words 31-35: background + 1,
    // platform, flags (1 seasonal, 2 outdoor), frame, zone), behind the battle's picture (src/platform/web3d.c)
    if (!raw && u[p + 31]) {
      if (ok3D === null) ok3D = PW3D.init(document.getElementById('screen3d'));
      if (!ok3D) return;
      if (!on3D) { stack3D.classList.add('three-d'); on3D = true; }
      stack3D.classList.remove('demo');
      PW3D.drawBattle(u[p + 31] - 1, u[p + 32], u[p + 33], u[p + 34], u[p + 35] & 0x1FFFF, u[p + 3], u[p + 4]);
      return;
    }
    if (!raw) {
      if (on3D) { stack3D.classList.remove('three-d'); on3D = false; }
      return;
    }
    if (ok3D === null) ok3D = PW3D.init(document.getElementById('screen3d'));
    if (!ok3D) { u[p + 19] = 1; return; }     // no 3D: nothing to wait for
    if (!on3D) { stack3D.classList.add('three-d'); on3D = true; }
    var season = new Date().getMonth() % 4;   // like Black/White: January is spring
    PW3D.setScene(zone, u[p + 8], season);
    // screen pixel -> world units in BW's map matrix (the map's tile (0, 0) is map tile (7, 7),
    // and its top-left chunk is at (chunkX, chunkY) in the matrix)
    var camX = s[p + 1] - 7 * 16 + u[p + 9] * 512, camY = s[p + 2] - 7 * 16 + u[p + 10] * 512;
    // word 19 back: the map around the player has loaded (the game holds a map's fade-in until it has)
    u[p + 19] = PW3D.sceneReady(camX + 120, camY + 96) ? 1 : 0;
    var count = u[p + 5], sp = u[p + 6], px = u[p + 7];
    var sprites = [];
    for (var i = 0; i < count; i++) {
      var o = sp + 28 * i;      // struct Web3DSprite (src/platform/web3d.c)
      var x = HEAP16[o >> 1], y = HEAP16[(o >> 1) + 1], w = HEAPU16[(o >> 1) + 2], h = HEAPU16[(o >> 1) + 3];
      var off = u[(o >> 2) + 2], order = HEAPU16[(o >> 1) + 6], flags = HEAPU16[(o >> 1) + 7];
      var wx = camX + x + w / 2, wz = camY + y + h - SPRITE_FOOT;
      // flag 16: on a rail, moved onto the rail's exact position (the point the camera follows)
      if (flags & 16) { wx += s[(o >> 2) + 5] / 4096; wz += s[(o >> 2) + 6] / 4096; }
      // the player's GBA sprite is drawn a bit bigger in Unova, to stand as tall as BW's people
      var scale = !(flags & 1) ? 1 : PW3D.game === 3 ? FRONTIER_SCALE : PLAYER_SCALE;
      // on one of Black's rails (flag 2) a sprite stands at the rail's own height (src/bw_rail.c)
      // flag 4: a Black boulder (or someone on a filled hole) stands at the ground of the tile the boulder
      // started on, word 4 = its offset in pixels (x << 16 | y); flag 8: 26 units lower, a boulder Black
      // has dropped into a hole (the hole's walls hide the rest)
      var g = s[(o >> 2) + 4];
      // flag 32: on a bridge or walkway, not under it
      var up = flags & 32;
      var wy = (flags & 2) ? g / 4096 : (flags & 4) ? PW3D.groundHeight(wx + (g >> 16), wz + ((g << 16) >> 16), up)
                                                    : PW3D.groundHeight(wx, wz, up);
      if (flags & 8) wy -= 26;
      sprites.push({ x: wx, z: wz, y: wy, w: w, h: h, scale: scale, order: order,
                     image: HEAPU8.subarray(px + 4 * off, px + 4 * (off + w * h)) });
    }
    var tx = camX + 120, tz = camY + 80 + 16;      // the player: centre of the screen
    // a battle's entrance (src/pw_unova_entrance.c): word 36 which one (0 none), 37 its frame, 38 the portraits;
    // word 39 back: 1 loaded and the picture taken, 2 over, 3 it can't be shown
    var en = null;
    if (u[p + 36]) {
      var ew = u[p + 36];
      en = { kind: ew & 0xFF, id: ew >> 8 & 0xFF, white: ew >> 16 & 1, face: u[p + 38] & 0xFF, hero: u[p + 38] >> 8 & 0xFF };
      if (u[p + 39] === 1 || u[p + 39] === 2) {
        stack3D.classList.add('demo');
        if (PW3D.drawEntrance(en, u[p + 37])) u[p + 39] = 2;
        return;
      }
    }
    // BW's 3D cutscenes (Call3DDemo): words 20-22; the page draws them instead of the map, without
    // the GBA picture, and tells the game (word 22) once the cutscene's files have loaded
    if (u[p + 20]) {
      stack3D.classList.add('demo');
      if (PW3D.demoReady(u[p + 20] - 1)) u[p + 22] = 1;
      PW3D.drawDemo(u[p + 20] - 1, u[p + 21] / 16);
      return;
    }
    stack3D.classList.remove('demo');
    // BW's camera this frame (src/platform/web3d.c's model of Black's field camera, which the
    // scripts' event camera commands drive): words 11-18, eye and look-at in fx32, half the fov
    var cam3 = u[p + 11] ? { eye: [s[p + 12] / 4096, s[p + 13] / 4096, s[p + 14] / 4096],
                             at: [s[p + 15] / 4096, s[p + 16] / 4096, s[p + 17] / 4096], halfFov: u[p + 18] } : null;
    // BW's animated buildings: words 24-29 a request from the scripts, word 30 back: how many play
    u[p + 30] = PW3D.propCommand(u[p + 24], u[p + 25], u[p + 26], s[p + 27], s[p + 28], u[p + 29]);
    // hidden buildings (BMSetVisible): count, then type, x, z each
    var hp = Module._Web_GetPropVis ? Module._Web_GetPropVis() >> 2 : 0, hid = [];
    for (var hk = 0; hp && hk < s[hp] * 3; hk++) hid.push(s[hp + 1 + hk]);
    PW3D.propHidden = hid;
    if (Module._Web_GetTimeOfDay) PW3D.timeOfDay = Module._Web_GetTimeOfDay();
    // Black's zone gimmick models (src/bw_cmds_b.inc's BwG3d state: set, count, anims per object, then per
    // object hidden, x, y, z, yaw and per animation valid, frame)
    PW3D.gimmicks = null;
    var gp = Module._Web_GetGimmicks ? Module._Web_GetGimmicks() >> 2 : 0;
    if (gp && u[gp]) {
      var gn = u[gp + 1], ga = u[gp + 2], objs = [];
      for (var k = 0; k < gn; k++) {
        var q = gp + 3 + k * (5 + 2 * ga), an = [];
        for (var j = 0; j < ga; j++) an.push([s[q + 5 + 2 * j], s[q + 6 + 2 * j]]);
        objs.push({ hidden: s[q], pos: [s[q + 1], s[q + 2], s[q + 3]], yaw: s[q + 4] & 0xFFFF, anims: an });
      }
      PW3D.gimmicks = { set: u[gp], objs: objs };
      // the pictures drawn onto them (src/platform/web3d.c's Web3D_GimmickTexture): version, count, then per
      // picture its file's name (32 bytes), width, height, the address of its RGBA
      gameTextures();
    }
    PW3D.draw([tx, PW3D.groundHeight(tx, tz), tz], sprites, u[p + 3], u[p + 4], cam3);
    if (PW3D.warmEntrances && PW3D.game !== 3) PW3D.warmEntrances();
    if (en && !u[p + 39]) {
      gameTextures();
      var st = PW3D.entranceState(en);
      if (st === 'ready') { PW3D.takeShot(canvas); u[p + 39] = 1; }
      else if (st === 'failed') u[p + 39] = 3;
    }
  }
  function gameTextures() {
    var u = HEAPU32, tp = Module._Web_GetGimmickTextures ? Module._Web_GetGimmickTextures() >> 2 : 0, tl = [];
    for (var t = 0; tp && t < u[tp + 1]; t++) {
      var tq = tp + 2 + 11 * t, nm = '';
      for (var b = tq << 2; HEAPU8[b]; b++) nm += String.fromCharCode(HEAPU8[b]);
      tl.push({ name: nm, w: u[tq + 8], h: u[tq + 9], data: HEAPU8.subarray(u[tq + 10], u[tq + 10] + 4 * u[tq + 8] * u[tq + 9]) });
    }
    if (tp) PW3D.setTextures(u[tp], tl);
  }

  // Testing aids (tools/web/drive.js): hold keys for an exact number of frames, and
  // "turbo" (?turbo in the address, or Module.pwTurbo = true): run as fast as possible
  // instead of at the GBA's speed.
  Module.pwKeyBits = keyboard;
  Module.pwHoldKeys = function (bits, frames) {
    heldScript = bits; scriptFrames = frames; sendKeys();
  };
  if (/[?&]turbo\b/.test(location.search)) Module.pwTurbo = true;
  var turboChannel = null, turboResolve = null;

  var nextFrameAt = 0;
  Module.pwFrameCount = 0;
  Module.pwWaitForNextFrame = function () {
    Module.pwFrameCount++;
    if (scriptFrames && --scriptFrames === 0) { heldScript = 0; sendKeys(); }
    if (Module.pwTurbo) {
      if (!turboChannel) {
        turboChannel = new MessageChannel();
        turboChannel.port1.onmessage = function () { var r = turboResolve; turboResolve = null; r && r(); };
      }
      return new Promise(function (resolve) { turboResolve = resolve; turboChannel.port2.postMessage(0); });
    }
    return new Promise(function (resolve) {
      function tick(now) {
        if (document.hidden) { requestAnimationFrame(tick); return; }
        if (!nextFrameAt || now - nextFrameAt > 70) nextFrameAt = now; // after a slow moment or a pause, don't rush to catch up
        if (now + 1 >= nextFrameAt) {
          nextFrameAt += FRAME_MS;
          resolve();
        } else {
          requestAnimationFrame(tick);
        }
      }
      requestAnimationFrame(tick);
    });
  };

  // Saves: the 128 KB save chip, kept in localStorage as base64.
  function toBase64(bytes) {
    var s = '';
    for (var i = 0; i < bytes.length; i += 0x8000)
      s += String.fromCharCode.apply(null, bytes.subarray(i, i + 0x8000));
    return btoa(s);
  }
  function fromBase64(b64) {
    var s = atob(b64), out = new Uint8Array(s.length);
    for (var i = 0; i < s.length; i++) out[i] = s.charCodeAt(i);
    return out;
  }
  Module.pwLoadSave = function (ptr, size) {
    try {
      var b64 = localStorage.getItem(SAVE_KEY);
      if (!b64) return;
      var bytes = fromBase64(b64);
      HEAPU8.set(bytes.subarray(0, size), ptr);
      return bytes.length;   // 0x20000: the old 32-sector layout, which the game converts
    } catch (e) { console.warn('Could not load the save', e); }
    return 0;
  };
  Module.pwStoreSave = function (ptr, size) {
    try {
      localStorage.setItem(SAVE_KEY, toBase64(HEAPU8.subarray(ptr, ptr + size)));
      Module.pwOnSaved && Module.pwOnSaved();
    } catch (e) { console.warn('Could not store the save', e); }
  };
  Module.pwReload = function () { location.reload(); };

  // Save file export/import (also works with .sav files from emulators of the GBA version).
  Module.pwExportSave = function () {
    var b64 = localStorage.getItem(SAVE_KEY);
    if (!b64) { alert('No save yet.'); return; }
    var blob = new Blob([fromBase64(b64)], { type: 'application/octet-stream' });
    var a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = 'pokemon-world.sav';
    a.click();
  };
  Module.pwImportSave = function (file) {
    var r = new FileReader();
    r.onload = function () {
      var bytes = new Uint8Array(r.result);
      // any length from 0x20000 up: this game's save (kept whole; the game reads or converts older ones) (0x22000-0x26000: before the Shadow/Purify Chamber/extra/Black 2/Pokéstar sectors, read as they are); 0x20000 (or a
      // shorter GBA .sav): the old layout, converted on load
      if (bytes.length < 0x20000) {
        var full = new Uint8Array(0x20000); full.fill(0xFF); full.set(bytes); bytes = full;
      }
      localStorage.setItem(SAVE_KEY, toBase64(bytes.subarray(0, Math.min(bytes.length, 0x100000))));
      location.reload();
    };
    r.readAsArrayBuffer(file);
  };

  // Sound. Each V-blank the game hands over one frame of sound (stereo float samples at
  // 42048 Hz, src/platform/sound_mixer.c). It goes into a small queue that a Web Audio node
  // (an AudioWorklet, or a ScriptProcessorNode where there is none) plays from, resampled to
  // the device's rate. The queue absorbs the uneven timing of frames; its length is kept near
  // the target by playing very slightly faster or slower. Browsers (Safari above all) only
  // allow sound to start from a touch or key press, so the AudioContext is made then.
  // Without Web Audio the game just runs silently. In turbo mode sound is dropped.
  // The same queue code runs inside the worklet, so it must not use anything from outside.
  function makeAudioQueue(srcRate, dstRate, targetSec) {
    var N = 1 << 15, buf = new Float32Array(N * 2); // 0.78 s of stereo samples
    var written = 0, read = 0, playing = false, target = Math.round(targetSec * srcRate);
    var q = { underruns: 0, dropped: 0 };
    q.push = function (s) { // s: interleaved stereo
      var n = s.length >> 1;
      if (written + n - read > N - 4) { q.dropped++; read = written + n - target; } // far behind: skip ahead
      for (var i = 0; i < n; i++) {
        var j = ((written + i) & (N - 1)) * 2;
        buf[j] = s[i * 2]; buf[j + 1] = s[i * 2 + 1];
      }
      written += n;
    };
    q.buffered = function () { return written - read; };
    q.pull = function (L, R) {
      var n = L.length, i = 0, avail = written - read;
      if (!playing && avail >= target) playing = true;
      if (playing) {
        // drift correction: up to ±0.3% faster or slower
        var adj = (avail - target) / target * 0.003;
        var step = srcRate / dstRate * (1 + Math.max(-0.003, Math.min(0.003, adj)));
        for (; i < n; i++) {
          if (written - read < 2) { playing = false; q.underruns++; break; }
          var k = Math.floor(read), f = read - k, a = (k & (N - 1)) * 2, b = ((k + 1) & (N - 1)) * 2;
          L[i] = buf[a] + (buf[b] - buf[a]) * f;
          R[i] = buf[a + 1] + (buf[b + 1] - buf[a + 1]) * f;
          read += step;
        }
      }
      for (; i < n; i++) { L[i] = 0; R[i] = 0; }
    };
    return q;
  }

  var AUDIO_TARGET_SEC = 0.07; // ~4 frames of sound queued
  var audio = { ctx: null, send: null, mode: 'none', failed: false, info: null, starting: false };
  var audioStats = { frames: 0, sumSq: 0, peak: 0, nonZero: 0, cryFrames: 0, cryRms: 0, ds: 0, cgb: 0 };

  function setUpAudioOutput(ctx) {
    var srcRate = 42048;
    function useScriptProcessor() {
      var q = makeAudioQueue(srcRate, ctx.sampleRate, AUDIO_TARGET_SEC + 4096 / ctx.sampleRate);
      var sp = ctx.createScriptProcessor(2048, 1, 2); // (older WebKit wants an input channel)
      sp.onaudioprocess = function (e) { q.pull(e.outputBuffer.getChannelData(0), e.outputBuffer.getChannelData(1)); };
      sp.connect(ctx.destination);
      audio.sp = sp; // keep it from being collected
      audio.send = function (s) { q.push(s); };
      audio.info = function () { return { buffered: q.buffered(), underruns: q.underruns, dropped: q.dropped }; };
      audio.mode = 'scriptprocessor';
    }
    if (!ctx.audioWorklet || typeof AudioWorkletNode === 'undefined' || !window.Blob || !window.URL) {
      useScriptProcessor();
      return;
    }
    var src = makeAudioQueue.toString() +
      'class PwAudio extends AudioWorkletProcessor {' +
      ' constructor(o) { super(); var p = o.processorOptions, self = this;' +
      '  this.q = makeAudioQueue(p.srcRate, sampleRate, p.target); this.n = 0;' +
      '  this.port.onmessage = function (e) { self.q.push(e.data); }; }' +
      ' process(inputs, outputs) { var o = outputs[0]; this.q.pull(o[0], o[1] || o[0]);' +
      '  if (++this.n % 375 === 0) this.port.postMessage({ buffered: this.q.buffered(), underruns: this.q.underruns, dropped: this.q.dropped });' +
      '  return true; } }' +
      'registerProcessor("pw-audio", PwAudio);';
    var url = URL.createObjectURL(new Blob([src], { type: 'application/javascript' }));
    audio.mode = 'loading';
    ctx.audioWorklet.addModule(url).then(function () {
      var node = new AudioWorkletNode(ctx, 'pw-audio', {
        numberOfInputs: 0, numberOfOutputs: 1, outputChannelCount: [2],
        processorOptions: { srcRate: srcRate, target: AUDIO_TARGET_SEC }
      });
      var last = { buffered: 0, underruns: 0, dropped: 0 };
      node.port.onmessage = function (e) { last = e.data; };
      node.connect(ctx.destination);
      audio.node = node;
      audio.send = function (s) { node.port.postMessage(s, [s.buffer]); };
      audio.info = function () { return last; };
      audio.mode = 'worklet';
    }).catch(function (e) {
      console.warn('AudioWorklet unavailable, using ScriptProcessorNode', e);
      try { useScriptProcessor(); } catch (e2) { audio.failed = true; audio.mode = 'none'; }
    });
  }

  function startAudio() {
    if (audio.failed) return;
    try {
      if (!audio.ctx) {
        var AC = window.AudioContext || window.webkitAudioContext;
        if (!AC) { audio.failed = true; return; }
        // iPhone: play like a music app, so the ring/silent switch doesn't mute the game (Safari 17+)
        try { if (navigator.audioSession) navigator.audioSession.type = 'playback'; } catch (e) {}
        try { audio.ctx = new AC({ latencyHint: 'interactive' }); } catch (e) { audio.ctx = new AC(); }
        setUpAudioOutput(audio.ctx);
        // older iOS: playing something from the touch unlocks sound
        var b = audio.ctx.createBufferSource();
        b.buffer = audio.ctx.createBuffer(1, 1, 22050);
        b.connect(audio.ctx.destination);
        b.start(0);
      }
      if (audio.ctx.state !== 'running' && audio.ctx.resume) audio.ctx.resume().catch(function () {});
    } catch (e) {
      console.warn('No sound', e);
      audio.failed = true;
    }
  }
  ['touchstart', 'touchend', 'mousedown', 'keydown', 'click'].forEach(function (t) {
    window.addEventListener(t, startAudio, { capture: true, passive: true });
  });
  document.addEventListener('visibilitychange', function () {
    if (!document.hidden && audio.ctx && audio.ctx.state !== 'running') audio.ctx.resume().catch(function () {});
    // the game stops while the page is hidden, so recorded music has to stop too
    if (document.hidden && audio.ctx && audio.ctx.state === 'running' && audio.ctx.suspend) audio.ctx.suspend().catch(function () {});
  });

  // Called by the game every V-blank (src/platform/web.c).
  Module.pwQueueAudio = function (ptr, count, rate) {
    var s = HEAPF32.subarray(ptr >> 2, (ptr >> 2) + count * 2);
    if (Module.pwAudioLog || Module.pwAudioCapture) {
      // testing aid (tools/web/drive.js): loudness once a second, and capture of the samples
      var sumSq = 0, peak = 0, nz = 0;
      for (var i = 0; i < s.length; i++) { var v = s[i]; sumSq += v * v; if (v !== 0) nz++; if (v > peak) peak = v; else if (-v > peak) peak = -v; }
      audioStats.frames++; audioStats.sumSq += sumSq; audioStats.nonZero += nz; if (peak > audioStats.peak) audioStats.peak = peak;
      var d = Module._Web_GetAudio() >> 2; // what was playing (src/platform/web.c)
      if (HEAPU32[d + 5] > 0) { audioStats.cryFrames++; audioStats.cryRms = Math.max(audioStats.cryRms, HEAPU32[d + 5] / 1e6); }
      audioStats.ds = Math.max(audioStats.ds, HEAPU32[d + 6]); audioStats.cgb = Math.max(audioStats.cgb, HEAPU32[d + 7]);
      if (Module.pwAudioCapture && Module.pwAudioCapture.length < 3600) Module.pwAudioCapture.push(new Float32Array(s));
      if (Module.pwAudioLog && audioStats.frames >= 60) {
        var rms = Math.sqrt(audioStats.sumSq / (audioStats.frames * count * 2));
        console.log('[audio] frame ' + Module.pwFrameCount + ' rms ' + rms.toFixed(5) + ' peak ' + audioStats.peak.toFixed(4) +
                    ' nonzero ' + audioStats.nonZero + ' chans ' + audioStats.ds + '+' + audioStats.cgb + 'gb' +
                    ' cry ' + audioStats.cryFrames + 'f/' + audioStats.cryRms.toFixed(5) +
                    ' out ' + audio.mode + '/' + (audio.ctx ? audio.ctx.state : 'none'));
        audioStats = { frames: 0, sumSq: 0, peak: 0, nonZero: 0, cryFrames: 0, cryRms: 0, ds: 0, cgb: 0 };
      }
    }
    if (Module.pwTurbo || !audio.send || !audio.ctx || audio.ctx.state !== 'running') return;
    audio.send(new Float32Array(s));
  };
  // Recorded music (tools/pokemon_world/streamed_music.py). The game's MUS_STREAM_* songs are silent songs;
  // every V-blank it says which one the BGM player is on (1-based, 0: none) and its volume (0-64,
  // following fades and the ducking for cries), and the recording plays here with its loop point.
  // music/streamed.json lists them: {name, dir, rate, samples, loopStart, chunk, overlap, chunks} (in the
  // recording's samples). Each track is in pieces of `chunk` samples (music/<dir>/<n>.m4a), each running
  // on `overlap` samples into what plays next (the last one into the loop start). The pieces are played
  // one after the other on the audio clock, crossfading over that overlap, loading a few seconds ahead;
  // every track's first piece is fetched up front, so the music starts with the battle.
  var MUSIC_VOLUME = 0.5;   // the recordings next to the GBA sound
  var MUSIC_AHEAD = 6;      // seconds scheduled ahead (and the pieces for them loaded)
  var music = {
    list: null, listLoading: false,
    first: {},                          // track -> its first piece (compressed)
    dec: {}, decOrder: [], pending: {}, // 'track:piece' -> decoded
    want: 0, vol: 0, playing: 0, paused: false, resumePos: 0,
    pos: 0, at: 0, fresh: true,         // the next piece: from sample `pos`, at audio time `at`
    pieces: [], gain: null, late: 0
  };
  function musicList() {
    if (music.list || music.listLoading) return music.list;
    music.listLoading = true;
    fetch('music/streamed.json').then(function (r) { return r.json(); }).then(function (l) {
      music.list = l;
      l.forEach(function (t, i) {
        fetch('music/' + t.dir + '/0.m4a').then(function (r) { return r.arrayBuffer(); })
          .then(function (d) { music.first[i + 1] = d; }, function () {});
      });
    }, function (e) { console.warn('No recorded music list', e); });
    return null;
  }
  function needPiece(track, k) {
    var t = music.list[track - 1], key = track + ':' + k;
    if (music.dec[key] || music.pending[key] || k >= t.chunks) return;
    music.pending[key] = true;
    var data = (k === 0 && music.first[track]) ? Promise.resolve(music.first[track].slice(0))
      : fetch('music/' + t.dir + '/' + k + '.m4a').then(function (r) {
          if (!r.ok) throw new Error(r.status); return r.arrayBuffer();
        });
    data.then(function (d) {
      return new Promise(function (ok, bad) { audio.ctx.decodeAudioData(d, ok, bad); });
    }).then(function (buf) {
      music.dec[key] = buf;
      music.decOrder.push(key);
      while (music.decOrder.length > 10) delete music.dec[music.decOrder.shift()]; // ~3 MB each
    }, function (e) { console.warn('Could not load ' + t.dir + '/' + k, e); })
      .then(function () { music.pending[key] = false; });
  }
  function musicGain() {
    if (!music.gain) { music.gain = audio.ctx.createGain(); music.gain.connect(audio.ctx.destination); }
    return music.gain;
  }
  function stopMusic() {
    music.pieces.forEach(function (p) { try { p.src.stop(); } catch (e) {} p.g.disconnect(); });
    music.pieces = [];
    music.playing = 0;
  }
  function pieceAt(t, pos) { return Math.floor(pos / t.chunk); }
  // the sample being heard now (for going on from there after a fanfare)
  function heardPos() {
    var now = audio.ctx.currentTime;
    for (var i = 0; i < music.pieces.length; i++) {
      var p = music.pieces[i];
      if (now >= p.at && now < p.at + (p.to - p.from) / p.rate) return Math.floor(p.from + (now - p.at) * p.rate);
    }
    return music.pieces.length ? music.pieces[0].from : music.pos;
  }
  function scheduleMusic(track) {
    var t = music.list[track - 1], ctx = audio.ctx, R = t.rate, fade = t.overlap / R;
    while (music.fresh || music.at < ctx.currentTime + MUSIC_AHEAD) {
      var k = pieceAt(t, music.pos), buf = music.dec[track + ':' + k];
      if (!buf) { needPiece(track, k); break; }
      var start = k * t.chunk, end = Math.min(start + t.chunk, t.samples);
      // The decoder works at the page's sample rate. AAC starts with 1024 samples of encoder delay, which
      // most decoders take off; if this one didn't, the piece is that much longer.
      var len = (end === t.samples ? end + t.overlap : Math.min(end + t.overlap, t.samples)) - start;
      var ratio = buf.sampleRate / R;
      var skip = buf.length - Math.round(len * ratio) >= Math.round(512 * ratio) ? 1024 / R : 0;
      var now = ctx.currentTime;
      if (music.fresh || music.at < now + 0.005) {
        if (!music.fresh) music.late++;     // a piece wasn't ready in time: carry on from here
        music.at = now + 0.005;
        music.fresh = 'in';
      }
      var dur = (end - music.pos) / R, at = music.at;
      var g = ctx.createGain(), src = ctx.createBufferSource();
      src.buffer = buf;
      src.connect(g);
      g.connect(musicGain());
      if (music.fresh === 'in') {
        g.gain.setValueAtTime(0, at);
        g.gain.linearRampToValueAtTime(1, at + 0.01);
      } else {                              // crossfade with the end of the last piece (the same sound)
        g.gain.setValueAtTime(0, at);
        g.gain.linearRampToValueAtTime(1, at + fade);
      }
      g.gain.setValueAtTime(1, at + dur);
      g.gain.linearRampToValueAtTime(0, at + dur + fade);
      src.start(at, skip + (music.pos - start) / R, dur + fade);
      music.pieces.push({ src: src, g: g, end: at + dur + fade, at: at, from: music.pos, to: end, rate: R });
      music.at = at + dur;
      music.pos = end >= t.samples ? t.loopStart : end;
      music.fresh = false;
    }
    // load what comes next
    var p = music.pos;
    needPiece(track, pieceAt(t, p));
    var after = (pieceAt(t, p) + 1) * t.chunk;
    needPiece(track, after >= t.samples ? pieceAt(t, t.loopStart) : pieceAt(t, after));
    var now2 = ctx.currentTime;
    music.pieces = music.pieces.filter(function (x) {
      if (x.end < now2 - 0.1) { x.g.disconnect(); return false; }
      return true;
    });
  }
  // Called by the game every V-blank (src/platform/web.c)
  Module.pwMusicStream = function (track, volume) {
    var ctx = audio.ctx;
    music.want = track;
    if (volume < 0) {                       // paused under a fanfare: stop here, go on from here after it
      if (track === music.playing && ctx && !music.paused) { music.resumePos = heardPos(); stopMusic(); music.paused = track; }
      return;
    }
    music.vol = volume / 64;
    if (track !== music.playing && track !== music.paused) stopMusic();
    if (track !== music.paused) music.paused = false;
    if (!track || Module.pwTurbo || !ctx || ctx.state !== 'running' || !musicList()) return;
    if (!music.list[track - 1]) return;
    if (!music.playing) {
      music.playing = track;
      music.pos = music.paused ? music.resumePos : 0;
      music.paused = false;
      music.fresh = true;
    }
    scheduleMusic(track);
    musicGain().gain.value = music.vol * MUSIC_VOLUME;
  };
  // Unova's music, played as the DS does (platform/web/nds_music.js)
  Module.pwNdsMusic = function (song, restart, volume, layers, pitches, tempo) {
    return window.pwNdsMusic ? window.pwNdsMusic(Module.pwTurbo ? null : audio.ctx, song, restart, volume, layers, pitches, tempo) : 0;
  };
  Module.pwMusicInfo = function () {   // testing aid
    return { want: music.want, playing: music.playing, pieces: music.pieces.length, late: music.late,
             pos: music.pos, ahead: audio.ctx ? music.at - audio.ctx.currentTime : 0,
             decoded: Object.keys(music.dec), firsts: Object.keys(music.first).length };
  };
  musicList();
  // the two most common (wild and trainer battles) ready to go once sound is on
  setInterval(function () {
    if (audio.ctx && audio.ctx.state === 'running' && music.list) { needPiece(1, 0); needPiece(2, 0); }
  }, 2000);

  Module.pwAudioInfo = function () {
    return { mode: audio.mode, state: audio.ctx ? audio.ctx.state : 'none', sampleRate: audio.ctx ? audio.ctx.sampleRate : 0,
             queue: audio.info ? audio.info() : null };
  };

  Module.print = function (t) { console.log(t); };
  Module.printErr = function (t) { console.warn(t); };
})();
