// Pokémon World: Unova's music, played the way the DS plays it.
//
// The songs are Pokémon Black's and Black 2's own sequences, instruments and samples
// (music/nds/*.bin, made by tools/pokemon_world/bw/nds_music.py). This is the DS's sound driver: sequences at
// 192 updates a second, 16 channels with its envelopes, vibrato and volume curves, its square waves and noise.
// The game (src/platform/nds_music.c) says which song is on, its volume, and the volume of each of its 16
// tracks: Black turns tracks up and down as the player walks, or by where they stand.
//
// NdsMusicCore is self-contained: its source also runs inside the page's audio thread (an AudioWorklet).
function NdsMusicCore(outRate) {
  var UPDATE = 64 * 2728 / 33513982;      // seconds per driver update
  var ATTACK = [0x00, 0x01, 0x05, 0x0E, 0x1A, 0x26, 0x33, 0x3F, 0x49, 0x54, 0x5C, 0x64, 0x6D, 0x74, 0x7B, 0x7F, 0x84, 0x89, 0x8F];
  var DB = [-32768, -722, -721, -651, -601, -562, -530, -503, -480, -460, -442, -425, -410, -396, -383, -371,
    -360, -349, -339, -330, -321, -313, -305, -297, -289, -282, -276, -269, -263, -257, -251, -245,
    -239, -234, -229, -224, -219, -214, -210, -205, -201, -196, -192, -188, -184, -180, -176, -173,
    -169, -165, -162, -158, -155, -152, -149, -145, -142, -139, -136, -133, -130, -127, -125, -122,
    -119, -116, -114, -111, -109, -106, -103, -101, -99, -96, -94, -91, -89, -87, -85, -82,
    -80, -78, -76, -74, -72, -70, -68, -66, -64, -62, -60, -58, -56, -54, -52, -50,
    -49, -47, -45, -43, -42, -40, -38, -36, -35, -33, -31, -30, -28, -27, -25, -23,
    -22, -20, -19, -17, -16, -14, -13, -11, -10, -8, -7, -6, -4, -3, -1, 0];      // volume 0-127 in 0.1 dB
  var SILENT = -723 * 128;
  var STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80,
    88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544,
    598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749,
    3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487,
    12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767];
  var INDEX = [-1, -1, -1, -1, 2, 4, 6, 8];
  // the order the driver tries the channels in, by kind of instrument
  var PCM = [4, 5, 6, 7, 2, 0, 3, 1, 8, 9, 10, 11, 14, 12, 15, 13], PSG = [13, 12, 11, 10, 9, 8], NOISE = [15, 14];

  var song = null, tracks = [], chans = [], tempoCount = 0, tempo = 120, until = 0, master = 127;
  var layerVol = null, ratio = 1, pitch = null, gain = 0, gainTo = 0, vars = [];
  for (var i = 0; i < 16; i++) chans.push({ n: i, on: false });

  function attackOf(a) { return a >= 0x6D ? ATTACK[0x7F - a] : 0xFF - a; }
  function fallOf(f) { return f === 0x7F ? 0xFFFF : f === 0x7E ? 0x3C00 : f < 0x32 ? (f * 2 + 1) & 0xFFFF : (0x1E00 / (0x7E - f)) & 0xFFFF; }

  // a SWAV's samples as floats, decoded the first time it's played
  function wave(w) {
    if (w.pcm) return w.pcm;
    var d = song.data, o = w.off, n, out, k;
    if (w.fmt === 0) { out = new Float32Array(w.len); for (k = 0; k < w.len; k++) out[k] = (d[o + k] << 24 >> 24) / 128; }
    else if (w.fmt === 1) { n = w.len >> 1; out = new Float32Array(n); for (k = 0; k < n; k++) out[k] = ((d[o + 2 * k] | d[o + 2 * k + 1] << 8) << 16 >> 16) / 32768; }
    else {
      n = (w.len - 4) * 2; out = new Float32Array(n);
      var v = (d[o] | d[o + 1] << 8) << 16 >> 16, ix = Math.min(88, d[o + 2] & 127);
      for (k = 0; k < n; k++) {
        var c = d[o + 4 + (k >> 1)] >> (k & 1 ? 4 : 0) & 15, s = STEP[ix], e = s >> 3;
        if (c & 1) e += s >> 2;
        if (c & 2) e += s >> 1;
        if (c & 4) e += s;
        v = c & 8 ? Math.max(-32767, v - e) : Math.min(32767, v + e);
        ix = Math.max(0, Math.min(88, ix + INDEX[c & 7]));
        out[k] = v / 32768;
      }
    }
    return (w.pcm = out);
  }

  function newTrack(n, pc) {
    return { n: n, pc: pc, wait: 0, on: true, inst: 0, vol: 127, expr: 127, pan: 0, bend: 0, range: 2, prio: 64, tr: 0,
             mono: true, porta: false, pkey: 60, ptime: 0, sweep: 0, a: -1, d: -1, s: -1, r: -1,
             mdepth: 0, mspeed: 16, mtype: 0, mrange: 1, mdelay: 0, stack: [], tie: false, cond: true };
  }

  function find(track, key) {
    var b = song.inst[track.inst], i;
    while (b) {
      if (b.k === 16) { b = b.notes[key - b.lo]; continue; }        // a drum kit
      if (b.k === 17) { for (i = 0; i < b.to.length && key > b.to[i]; i++); b = b.notes[i]; continue; }   // split by key
      return b;
    }
    return null;
  }

  function pick(order, prio) {
    var best = null;
    for (var i = 0; i < order.length; i++) {
      var c = chans[order[i]];
      if (!(song.mask >> order[i] & 1)) continue;
      if (!c.on) return c;
      if (!best || c.prio < best.prio || (c.prio === best.prio && c.lvl < best.lvl)) best = c;
    }
    return !best || best.prio > prio ? null : best;
  }

  function noteOn(t, key, vel, len) {
    var b = find(t, key);
    if (!b || !b.k) return;
    var prio = Math.min(127, song.prio + t.prio);
    var c = pick(b.k === 1 ? PCM : b.k === 2 ? PSG : NOISE, prio);
    if (!c) return;
    c.on = true; c.t = t; c.kind = b.k; c.key = key; c.prio = prio;
    c.vel = DB[vel & 127]; c.left = len; c.ipan = b.pan - 64;
    c.atk = attackOf(t.a < 0 ? b.a : t.a); c.dec = fallOf(t.d < 0 ? b.d : t.d);
    c.sus = DB[t.s < 0 ? b.s : t.s] * 128; c.rel = fallOf(t.r < 0 ? b.r : t.r);
    c.amp = SILENT; c.state = 0; c.lvl = 0; c.pos = 0; c.lfo = 0; c.lfoWait = 0; c.gl = c.gr = 0; c.inc = 0;
    c.lfsr = 0x7FFF; c.nv = 1;
    if (b.k === 1) { var w = song.waves[b.w]; c.pcm = wave(w); c.base = b.key; c.rate = w.rate; c.loop = w.loop; c.ls = w.ls; }
    else { c.base = 69; c.rate = 440 * 8; c.duty = b.w; }
    c.sweep = t.sweep; c.auto = true; c.swAt = 0;
    if (t.porta) c.sweep += (t.pkey - key) * 64;
    if (!t.ptime) { c.swLen = len; c.auto = false; }
    else c.swLen = (t.ptime * t.ptime * Math.abs(c.sweep)) >> 11;
    t.pkey = key;
  }

  function vlq(t) { var v = 0, b; do { b = song.seq[t.pc++]; v = v << 7 | b & 127; } while (b & 128); return v; }
  function s16(t) { var v = (song.seq[t.pc] | song.seq[t.pc + 1] << 8) << 16 >> 16; t.pc += 2; return v; }
  function arg(t, std, kind) {
    if (kind === 1) { var lo = s16(t), hi = s16(t); return lo + Math.floor(Math.random() * (hi - lo + 1)); }
    if (kind === 2) return vars[song.seq[t.pc++]] || 0;
    return std === 0 ? song.seq[t.pc++] : std === 1 ? s16(t) : vlq(t);
  }

  // one tick of a track (48 to a beat): its commands until it waits
  function tick(t) {
    if (t.wait > 0 && --t.wait > 0) return;
    var q = song.seq, guard = 0, v;
    while (t.on && t.wait <= 0 && guard++ < 2000) {
      var op = q[t.pc++], run = true, kind = 0;
      if (op === 0xA2) { run = t.cond; op = q[t.pc++]; }
      if (op === 0xA0) { kind = 1; op = q[t.pc++]; } else if (op === 0xA1) { kind = 2; op = q[t.pc++]; }
      if (op < 0x80) {
        var vel = q[t.pc++], len = arg(t, 2, kind), key = Math.max(0, Math.min(127, op + t.tr));
        if (run) {
          noteOn(t, key, vel, t.tie || len <= 0 ? -1 : len);
          if (t.mono) t.wait = Math.max(1, len);
        }
        continue;
      }
      switch (op) {
        case 0x80: v = arg(t, 2, kind); if (run) t.wait = v; break;
        case 0x81: v = arg(t, 2, kind); if (run) t.inst = v; break;
        case 0x93: v = q[t.pc]; var at = q[t.pc + 1] | q[t.pc + 2] << 8 | q[t.pc + 3] << 16; t.pc += 4;
          if (run && v < 16) tracks[v] = newTrack(v, at); break;
        case 0x94: case 0x95: v = q[t.pc] | q[t.pc + 1] << 8 | q[t.pc + 2] << 16; t.pc += 3;
          if (run) { if (op === 0x95) t.stack.push(t.pc); t.pc = v; } break;
        case 0xFD: if (run && t.stack.length) t.pc = t.stack.pop(); break;
        case 0xD4: v = arg(t, 0, kind); if (run) t.stack.push({ at: t.pc, n: v }); break;
        case 0xFC: v = t.stack[t.stack.length - 1];
          if (run && v && v.at !== undefined) { if (v.n === 0 || --v.n > 0) t.pc = v.at; else t.stack.pop(); } break;
        case 0xFF: if (run) t.on = false; break;
        case 0xFE: t.pc += 2; break;
        case 0xC0: v = arg(t, 0, kind); if (run) t.pan = v - 64; break;
        case 0xC1: v = arg(t, 0, kind); if (run) t.vol = v; break;
        case 0xC2: v = arg(t, 0, kind); if (run) master = v; break;
        case 0xC3: v = arg(t, 0, kind); if (run) t.tr = v << 24 >> 24; break;
        case 0xC4: v = arg(t, 0, kind); if (run) t.bend = v << 24 >> 24; break;
        case 0xC5: v = arg(t, 0, kind); if (run) t.range = v; break;
        case 0xC6: v = arg(t, 0, kind); if (run) t.prio = v; break;
        case 0xC7: v = arg(t, 0, kind); if (run) t.mono = !!v; break;
        case 0xC8: v = arg(t, 0, kind); if (run) t.tie = !!v; break;
        case 0xC9: v = arg(t, 0, kind); if (run) { t.pkey = v + t.tr; t.porta = true; } break;
        case 0xCA: v = arg(t, 0, kind); if (run) t.mdepth = v; break;
        case 0xCB: v = arg(t, 0, kind); if (run) t.mspeed = v; break;
        case 0xCC: v = arg(t, 0, kind); if (run) t.mtype = v; break;
        case 0xCD: v = arg(t, 0, kind); if (run) t.mrange = v; break;
        case 0xCE: v = arg(t, 0, kind); if (run) t.porta = !!v; break;
        case 0xCF: v = arg(t, 0, kind); if (run) t.ptime = v; break;
        case 0xD0: v = arg(t, 0, kind); if (run) t.a = v; break;
        case 0xD1: v = arg(t, 0, kind); if (run) t.d = v; break;
        case 0xD2: v = arg(t, 0, kind); if (run) t.s = v; break;
        case 0xD3: v = arg(t, 0, kind); if (run) t.r = v; break;
        case 0xD5: v = arg(t, 0, kind); if (run) t.expr = v; break;
        case 0xE0: v = arg(t, 1, kind); if (run) t.mdelay = v; break;
        case 0xE1: v = arg(t, 1, kind); if (run) tempo = v; break;
        case 0xE3: v = arg(t, 1, kind); if (run) t.sweep = v; break;
        default:
          if (op >= 0xB0 && op <= 0xBF) { var n = q[t.pc++]; v = arg(t, 1, kind); if (run) setVar(t, op, n, v); }
          else if (op >= 0xE0 && op < 0xF0) arg(t, 1, kind);
          else if (op >= 0xC0 && op < 0xE0) arg(t, 0, kind);
          else t.on = false;
      }
    }
  }
  function setVar(t, op, n, v) {
    var x = vars[n] || 0;
    switch (op) {
      case 0xB0: x = v; break; case 0xB1: x += v; break; case 0xB2: x -= v; break; case 0xB3: x *= v; break;
      case 0xB4: if (v) x = x / v | 0; break; case 0xB5: x = v >= 0 ? x << v : x >> -v; break;
      case 0xB6: x = Math.floor(Math.random() * (Math.abs(v) + 1)) * (v < 0 ? -1 : 1); break;
      case 0xB8: t.cond = x === v; return; case 0xB9: t.cond = x >= v; return; case 0xBA: t.cond = x > v; return;
      case 0xBB: t.cond = x <= v; return; case 0xBC: t.cond = x < v; return; case 0xBD: t.cond = x !== v; return;
    }
    vars[n] = x << 16 >> 16;
  }

  function channel(c) {
    var t = c.t;
    if (c.left === 0 && c.state < 3) { c.state = 3; c.prio = 1; }
    if (c.state === 0) { c.amp = Math.trunc(c.amp * c.atk / 255); if (c.amp === 0) c.state = 1; }
    else if (c.state === 1) { c.amp -= c.dec; if (c.amp <= c.sus) { c.amp = c.sus; c.state = 2; } }
    else if (c.state === 3) { c.amp -= c.rel; if (c.amp <= SILENT) { c.on = false; return; } }
    var l = 0;
    if (t.mdepth) {
      if (c.lfoWait < t.mdelay) c.lfoWait++;
      else { l = Math.round(Math.sin(c.lfo / 0x8000 * 2 * Math.PI) * 127) * t.mdepth * t.mrange; c.lfo = (c.lfo + (t.mspeed << 6)) & 0x7FFF; }
    }
    var db = (c.amp >> 7) + c.vel + DB[t.vol] + DB[t.expr] + DB[master] + DB[song.vol];
    if (layerVol) db += DB[layerVol[t.n]];
    if (l && t.mtype === 1) db += l * 60 >> 14;
    var tune = (c.key - c.base) * 64 + (t.bend * t.range * 64 >> 7);
    if (pitch) tune += pitch[t.n];
    if (l && t.mtype === 0) tune += l * 64 >> 14;
    if (c.sweep && c.swAt < c.swLen) { tune += Math.trunc(c.sweep * (c.swLen - c.swAt) / c.swLen); if (c.auto) c.swAt++; }
    var pan = c.ipan + t.pan;
    if (l && t.mtype === 2) pan += l * 64 >> 14;
    pan = Math.max(0, Math.min(127, pan + 64));
    var g = db <= -723 ? 0 : Math.pow(10, Math.min(0, db) / 200);
    c.lvl = g; c.gl = g * (128 - pan) / 128; c.gr = g * pan / 128;
    c.inc = c.rate * Math.pow(2, tune / 768) / outRate;
  }

  function update() {
    tempoCount += Math.round(tempo * ratio);
    while (tempoCount >= 240) {
      tempoCount -= 240;
      for (var i = 0; i < 16; i++) {
        var c = chans[i];
        if (!c.on) continue;
        if (c.left > 0) c.left--;
        if (!c.auto && c.swAt < c.swLen) c.swAt++;
      }
      for (i = 0; i < 16; i++) if (tracks[i] && tracks[i].on) tick(tracks[i]);
    }
    for (var k = 0; k < 16; k++) if (chans[k].on) channel(chans[k]);
  }

  function mix(L, R, from, n) {
    for (var i = 0; i < 16; i++) {
      var c = chans[i];
      if (!c.on || (c.gl === 0 && c.gr === 0 && c.kind !== 1)) continue;
      var pos = c.pos, inc = c.inc, gl = c.gl, gr = c.gr, k, s, j;
      if (c.kind === 1) {
        var d = c.pcm, len = d.length, ls = c.ls, loop = c.loop;
        for (k = 0; k < n; k++) {
          j = pos | 0;
          if (j >= len) { if (!loop || ls >= len) { c.on = false; break; } pos = ls + (pos - len) % (len - ls); j = pos | 0; }
          var nx = j + 1 < len ? d[j + 1] : loop ? d[ls] : 0;
          s = d[j] + (nx - d[j]) * (pos - j);
          L[from + k] += s * gl; R[from + k] += s * gr;
          pos += inc;
        }
      } else if (c.kind === 2) {
        // (8 steps a cycle: the step is averaged over the output sample, or high notes whistle)
        var hi = 7 - c.duty;
        for (k = 0; k < n; k++) {
          var sum = 0; for (j = 0; j < 4; j++) sum += ((pos + inc * j / 4) & 7) >= hi ? 1 : -1;
          s = sum / 4; L[from + k] += s * gl; R[from + k] += s * gr;
          pos += inc; if (pos >= 8) pos %= 8;
        }
      } else {
        for (k = 0; k < n; k++) {
          L[from + k] += c.nv * gl; R[from + k] += c.nv * gr;
          pos += inc;
          while (pos >= 1) { pos -= 1; if (c.lfsr & 1) { c.lfsr = c.lfsr >> 1 ^ 0x6000; c.nv = -1; } else { c.lfsr >>= 1; c.nv = 1; } }
        }
      }
      c.pos = pos;
    }
  }

  return {
    // buf: a .bin of nds_music.py: u32 header length, JSON header, then the sequence and the samples
    play: function (buf) {
      var d = new Uint8Array(buf), n = d[0] | d[1] << 8 | d[2] << 16 | d[3] << 24, s = '', i;
      for (i = 0; i < n; i++) s += String.fromCharCode(d[4 + i]);
      song = JSON.parse(s);
      song.data = d.subarray(4 + n);
      song.seq = song.data.subarray(0, song.seqLen);
      tracks = []; tracks[0] = newTrack(0, 0);
      tempo = 120; tempoCount = 240; until = 0; master = 127; vars = [];
      for (i = 0; i < 16; i++) chans[i].on = false;
    },
    stop: function () { song = null; for (var i = 0; i < 16; i++) chans[i].on = false; },
    // volume 0-1; each track's volume (0-127); the cave's slower, lower sound: tempo ratio, pitch per track (1/64 semitones)
    set: function (volume, layers, tempoRatio, pitches) { gainTo = volume; layerVol = layers; ratio = tempoRatio || 1; pitch = pitches; },
    active: function () { var n = 0; for (var i = 0; i < 16; i++) n += chans[i].on ? 1 : 0; return n; },
    ended: function () { if (!song) return true; for (var i = 0; i < 16; i++) if ((tracks[i] && tracks[i].on) || chans[i].on) return false; return true; },
    pull: function (L, R) {
      L.fill(0); if (R !== L) R.fill(0);
      if (!song || (gainTo === 0 && gain < 0.0005)) { gain = 0; return; }      // paused: it stays where it is
      var at = 0, n = L.length;
      while (at < n) {
        if (until <= 0) { update(); until += UPDATE * outRate; }
        var m = Math.min(n - at, Math.ceil(until));
        mix(L, R, at, m);
        until -= m; at += m;
      }
      for (var i = 0; i < n; i++) { gain += (gainTo - gain) * 0.004; L[i] *= gain; if (R !== L) R[i] *= gain; }
    }
  };
}

if (typeof module !== 'undefined' && module.exports) module.exports = NdsMusicCore;
else (function () {
  var LEVEL = 1.1;        // next to the GBA's sound
  var list = null, files = {}, loading = {}, node = null, making = false, thread = false, want = 0, sent = 0, key = '';

  fetch('music/nds/songs.json').then(function (r) { return r.json(); }).then(function (l) { list = l; }, function () { list = []; });
  function load(i) {
    if (files[i] !== undefined || loading[i] || !list[i]) return;
    loading[i] = true;
    fetch('music/nds/' + list[i] + '.bin').then(function (r) { if (!r.ok) throw new Error(r.status); return r.arrayBuffer(); })
      .then(function (b) {
        files[i] = b;
        var k = Object.keys(files).filter(function (x) { return +x !== want - 1 && +x !== sent - 1; });
        if (k.length > 24) delete files[k[0]];
      }, function (e) { console.warn('Could not load ' + list[i], e); files[i] = null; })
      .then(function () { loading[i] = false; });
  }
  function handle(c, m) { if (m.play) c.play(m.play); else if (m.stop) c.stop(); else c.set(m.volume, m.layers, m.ratio, m.pitch); }
  // the player runs in the audio thread where the browser has one for us
  function output(ctx) {
    if (node || making) return node;
    making = true;
    var plain = function () {
      var p = ctx.createScriptProcessor(2048, 0, 2), core = NdsMusicCore(ctx.sampleRate);
      p.onaudioprocess = function (e) { core.pull(e.outputBuffer.getChannelData(0), e.outputBuffer.getChannelData(1)); };
      p.connect(ctx.destination);
      node = { keep: p, post: function (m) { handle(core, m); } };
    };
    if (!ctx.audioWorklet || typeof AudioWorkletNode === 'undefined') { plain(); return node; }
    var src = NdsMusicCore.toString() + '\n' + handle.toString() + '\n' +
      'class PwNds extends AudioWorkletProcessor { constructor() { super(); var c = this.c = NdsMusicCore(sampleRate);' +
      ' this.port.onmessage = function (e) { handle(c, e.data); }; }' +
      ' process(i, o) { this.c.pull(o[0][0], o[0][1] || o[0][0]); return true; } }' +
      'registerProcessor("pw-nds", PwNds);';
    ctx.audioWorklet.addModule(URL.createObjectURL(new Blob([src], { type: 'application/javascript' }))).then(function () {
      var n = new AudioWorkletNode(ctx, 'pw-nds', { numberOfInputs: 0, numberOfOutputs: 1, outputChannelCount: [2] });
      n.connect(ctx.destination);
      thread = true;
      node = { post: function (m) { n.port.postMessage(m); } };
    }).catch(function (e) { console.warn('No audio thread for the music', e); plain(); });
    return null;
  }

  // Called every V-blank (src/platform/nds_music.c): the song (1-based, 0 none), whether it starts again, its
  // volume 0-64, then per track: volume 0-127 and pitch; the tempo in 1/256. Returns 1 when the page plays it, 2
  // while it is still loading (nothing is heard yet), 0 when the game's own version has to be heard.
  window.pwNdsMusic = function (ctx, song, restart, volume, layers, pitches, tempo) {
    want = song;
    if (!song) { if (sent && node) { node.post({ stop: 1 }); sent = 0; } return 0; }
    if (!ctx || ctx.state !== 'running' || !list || !list[song - 1]) return 0;
    load(song - 1);
    var out = output(ctx), file = files[song - 1];
    if (!out || !file) {
      if (sent && sent !== song && out) { out.post({ stop: 1 }); sent = 0; }
      return file === null ? 0 : 2;
    }
    if (sent !== song || restart) { out.post({ play: file }); sent = song; key = ''; }
    var lv = Array.prototype.slice.call(layers), pt = Array.prototype.slice.call(pitches), k = [volume, tempo, lv, pt].join();
    if (k !== key) { out.post({ volume: volume / 64 * LEVEL, layers: lv, ratio: tempo / 256, pitch: pt }); key = k; }
    return 1;
  };
  window.pwNdsInfo = function () { return { want: want, sent: sent, name: list && sent ? list[sent - 1] : null, thread: thread, state: key, loaded: Object.keys(files).length }; };
})();
