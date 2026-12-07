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
  var SPRITE_FOOT = 8;        // a map sprite's feet are this far above its bottom edge (GBA pixels)
  function draw3D() {
    if (!Module._Web_Get3DScene || !window.PW3D) return;
    var p = Module._Web_Get3DScene() >> 2, u = HEAPU32, s = HEAP32;
    var zone = u[p];
    if (!stack3D) stack3D = document.getElementById('screen-stack');
    // a battle in Unova: Black's battle background and platforms (words 31-35: background + 1,
    // platform, flags (1 seasonal, 2 outdoor), frame, zone), behind the battle's picture (src/platform/web3d.c)
    if (!zone && u[p + 31]) {
      if (ok3D === null) ok3D = PW3D.init(document.getElementById('screen3d'));
      if (!ok3D) return;
      if (!on3D) { stack3D.classList.add('three-d'); on3D = true; }
      stack3D.classList.remove('demo');
      PW3D.drawBattle(u[p + 31] - 1, u[p + 32], u[p + 33], u[p + 34], u[p + 35], u[p + 3], u[p + 4]);
      return;
    }
    if (!zone) {
      if (on3D) { stack3D.classList.remove('three-d'); on3D = false; }
      return;
    }
    if (ok3D === null) ok3D = PW3D.init(document.getElementById('screen3d'));
    if (!ok3D) return;
    if (!on3D) { stack3D.classList.add('three-d'); on3D = true; }
    var season = new Date().getMonth() % 4;   // like Black/White: January is spring
    PW3D.setScene(zone, u[p + 8], season);
    // screen pixel -> world units in BW's map matrix (the map's tile (0, 0) is map tile (7, 7),
    // and its top-left chunk is at (chunkX, chunkY) in the matrix)
    var camX = s[p + 1] - 7 * 16 + u[p + 9] * 512, camY = s[p + 2] - 7 * 16 + u[p + 10] * 512;
    var count = u[p + 5], sp = u[p + 6], px = u[p + 7];
    var sprites = [];
    for (var i = 0; i < count; i++) {
      var o = sp + 20 * i;      // struct Web3DSprite (src/platform/web3d.c)
      var x = HEAP16[o >> 1], y = HEAP16[(o >> 1) + 1], w = HEAPU16[(o >> 1) + 2], h = HEAPU16[(o >> 1) + 3];
      var off = u[(o >> 2) + 2], order = HEAPU16[(o >> 1) + 6], flags = HEAPU16[(o >> 1) + 7];
      var wx = camX + x + w / 2, wz = camY + y + h - SPRITE_FOOT;
      // the player's GBA sprite is drawn a bit bigger in Unova, to stand as tall as BW's people
      var scale = (flags & 1) ? PLAYER_SCALE : 1;
      // on one of Black's rails (flag 2) a sprite stands at the rail's own height (src/bw_rail.c)
      // flag 4: a Black boulder (or someone on a filled hole) stands at the ground of the tile the boulder
      // started on, word 4 = its offset in pixels (x << 16 | y); flag 8: 26 units lower, a boulder Black
      // has dropped into a hole (the hole's walls hide the rest)
      var g = s[(o >> 2) + 4];
      var wy = (flags & 2) ? g / 4096 : (flags & 4) ? PW3D.groundHeight(wx + (g >> 16), wz + ((g << 16) >> 16))
                                                    : PW3D.groundHeight(wx, wz);
      if (flags & 8) wy -= 26;
      sprites.push({ x: wx, z: wz, y: wy, w: w, h: h, scale: scale, order: order,
                     image: HEAPU8.subarray(px + 4 * off, px + 4 * (off + w * h)) });
    }
    var tx = camX + 120, tz = camY + 80 + 16;      // the player: centre of the screen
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
    }
    PW3D.draw([tx, PW3D.groundHeight(tx, tz), tz], sprites, u[p + 3], u[p + 4], cam3);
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
        if (!nextFrameAt || now - nextFrameAt > 250) nextFrameAt = now; // after a pause, don't rush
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
      // 0x22000: this game's save; 0x20000 (or a shorter GBA .sav): the old layout, converted on load
      if (bytes.length < 0x20000) {
        var full = new Uint8Array(0x20000); full.fill(0xFF); full.set(bytes); bytes = full;
      }
      localStorage.setItem(SAVE_KEY, toBase64(bytes.subarray(0, Math.min(bytes.length, 0x22000))));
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
  // music/streamed.json lists them: {name, file, intro, rate, samples, loopStart} (in the recording's samples).
  // A whole track takes a few seconds to load and decode (and ~35 MB decoded), so each track's first
  // 10 seconds are a small file of their own: all of those are fetched up front, so the music starts
  // with the battle, and the page switches over to the whole track (at the same point) once it's ready.
  var MUSIC_VOLUME = 0.5;   // the recordings next to the GBA sound
  var music = {
    list: null, listLoading: false,
    introData: {},          // track -> the intro file (compressed)
    introBuf: {}, introOrder: [], introDecoding: {},
    full: {}, fullLoading: {},
    want: 0, vol: 0,
    playing: 0, src: null, onIntro: false, t0: 0, gain: null
  };
  function musicList() {
    if (music.list || music.listLoading) return music.list;
    music.listLoading = true;
    fetch('music/streamed.json').then(function (r) { return r.json(); }).then(function (l) {
      music.list = l;
      l.forEach(function (t, i) {
        fetch('music/' + t.intro).then(function (r) { return r.arrayBuffer(); })
          .then(function (d) { music.introData[i + 1] = d; }, function () {});
      });
    }, function (e) { console.warn('No recorded music list', e); });
    return null;
  }
  function decode(data) {
    // (decodeAudioData takes the buffer over, so it gets a copy)
    return new Promise(function (ok, bad) { audio.ctx.decodeAudioData(data.slice(0), ok, bad); });
  }
  function decodeIntro(track) {
    if (music.introBuf[track] || music.introDecoding[track] || !music.introData[track]) return;
    music.introDecoding[track] = true;
    decode(music.introData[track]).then(function (buf) {
      music.introBuf[track] = buf;
      music.introOrder.push(track);
      while (music.introOrder.length > 4) delete music.introBuf[music.introOrder.shift()]; // ~4 MB each
    }, function (e) { console.warn('Could not decode an intro', e); })
      .then(function () { music.introDecoding[track] = false; });
  }
  function loadFull(track) {
    var t = music.list[track - 1];
    if (music.full[track] || music.fullLoading[track]) return;
    music.fullLoading[track] = true;
    fetch('music/' + t.file).then(function (r) { return r.arrayBuffer(); }).then(decode)
      .then(function (buf) {
        // decoded, a track is ~35 MB: keep just the latest (the browser keeps the file cached)
        music.full = {};
        music.full[track] = buf;
      }, function (e) { console.warn('Could not load ' + t.file, e); })
      .then(function () { music.fullLoading[track] = false; });
  }
  function stopMusic(when) {
    if (music.src) {
      var src = music.src;
      try { src.stop(when || 0); } catch (e) {}
      if (!when) src.disconnect();
    }
    music.src = null;
  }
  function musicGain() {
    if (!music.gain) { music.gain = audio.ctx.createGain(); music.gain.connect(audio.ctx.destination); }
    return music.gain;
  }
  function startIntro(track) {
    var src = audio.ctx.createBufferSource();
    src.buffer = music.introBuf[track];
    src.connect(musicGain());
    src.onended = function () { if (music.src === src) music.src = null; };
    music.t0 = audio.ctx.currentTime;
    src.start(0);
    music.src = src;
    music.onIntro = true;
    music.playing = track;
  }
  // the whole track, from where the music has got to (pos seconds in; at time `when`)
  function startFull(track, when, pos) {
    var t = music.list[track - 1], buf = music.full[track], ctx = audio.ctx;
    // The decoder works at the page's sample rate. AAC starts with 1024 samples of encoder delay, which
    // most decoders take off; if this one didn't, the buffer is that much longer than the track.
    var ratio = buf.sampleRate / t.rate;
    var extra = buf.length - Math.round(t.samples * ratio);
    var skip = extra >= Math.round(512 * ratio) ? 1024 / t.rate : 0;
    var loopStart = t.loopStart / t.rate, loopEnd = t.samples / t.rate;
    if (pos >= loopEnd) pos = loopStart + (pos - loopStart) % (loopEnd - loopStart);
    var src = ctx.createBufferSource();
    src.buffer = buf;
    src.loop = true;
    src.loopStart = skip + loopStart;
    src.loopEnd = skip + loopEnd;
    src.connect(musicGain());
    src.start(when, skip + pos);
    music.src = src;
    music.onIntro = false;
    music.playing = track;
  }
  // Called by the game every V-blank (src/platform/web.c)
  Module.pwMusicStream = function (track, volume) {
    var ctx = audio.ctx;
    music.want = track;
    music.vol = volume / 64;
    if (track !== music.playing) { stopMusic(); music.playing = 0; }
    if (!track || Module.pwTurbo || !ctx || ctx.state !== 'running' || !musicList()) return;
    if (!music.list[track - 1]) return;
    loadFull(track);
    if (!music.playing) {
      if (music.full[track]) startFull(track, 0, 0);
      else if (music.introBuf[track]) startIntro(track);
      else { decodeIntro(track); return; }
    } else if (music.onIntro && music.full[track]) {
      // switch to the whole track, sample-exact on the audio clock
      var when = ctx.currentTime + 0.05;
      stopMusic(when);
      startFull(track, when, when - music.t0);
    }
    musicGain().gain.value = music.vol * MUSIC_VOLUME;
  };
  Module.pwMusicInfo = function () {   // testing aid
    return { want: music.want, playing: music.playing, onIntro: music.onIntro, hasSrc: !!music.src,
             full: Object.keys(music.full), intros: Object.keys(music.introData).length,
             t: audio.ctx ? audio.ctx.currentTime - music.t0 : 0 };
  };
  musicList();
  // the two most common (wild and trainer battles) ready to go once sound is on
  setInterval(function () {
    if (audio.ctx && audio.ctx.state === 'running' && music.list) { decodeIntro(1); decodeIntro(2); }
  }, 2000);

  Module.pwAudioInfo = function () {
    return { mode: audio.mode, state: audio.ctx ? audio.ctx.state : 'none', sampleRate: audio.ctx ? audio.ctx.sampleRate : 0,
             queue: audio.info ? audio.info() : null };
  };

  Module.print = function (t) { console.log(t); };
  Module.printErr = function (t) { console.warn(t); };
})();
