// Pokémon World web build, testing aid: drive the game in headless Chromium.
// Waits on what the game is doing (task and callback names) instead of fixed times.
//
// usage: node tools/web/drive.js URL table.json outdir 'JSON steps'
//   table.json: python3 tools/web/wasm_where.py index.wasm --table --json > table.json
// steps:
//   ["until", "NameFragment", maxFrames]   wait until a running task or callback2 matches
//   ["press", "KeyZ", times, gapFrames]    press a key (Z=A, X=B, Enter=Start, arrows)
//   ["hold", "ArrowUp", frames]            hold a key down for a while
//   ["pressUntil", "KeyZ", "NameFragment", maxFrames]  keep pressing until it matches
//   ["wait", frames]
//   ["shot", "name"]                       screenshot of the game screen
//   ["call", "Web_SetTrace", 1]            call an exported debugging function (one number argument)
//   ["call2", "Web_DebugSetVar", v, x]     the same with two
//   ["eval", "Module.pwMusicInfo().want"]    print a page expression (JSON)
//   ["trace"]                              log callbacks and tasks every frame
//   ["state"]                              print the running tasks and callbacks
//   ["audio", "name", frames, "KeyZ"]      record the game's sound for a while: name.wav, plus its loudness
//                                          (optionally pressing a key every 20 frames meanwhile)
//   ["play", "tag", maxFrames, winAfter, stopIn]  press A through scenes, with screenshots, until the player can move again;
//                                          a battle is won (Web_DebugWinBattle) after winAfter frames
//   ["audioinfo"]                          print the Web Audio state (output mode, context state, queue)
// env AUDIOLOG=1: the page logs the sound's loudness once a second ("[audio] frame N rms ...").
const { chromium } = require('playwright');
const fs = require('fs');
const path = require('path');

const [url, tablePath, out, stepsJson] = process.argv.slice(2);
const table = JSON.parse(fs.readFileSync(tablePath));
const steps = JSON.parse(stepsJson);
fs.mkdirSync(out, { recursive: true });

(async () => {
  // WebGL in headless Chromium (Unova's 3D maps): SwiftShader
  const args = ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'];
  if (process.env.JSFLAGS) args.push('--js-flags=' + process.env.JSFLAGS);
  args.push('--autoplay-policy=no-user-gesture-required');   // the tests ask for sound without a key press
  const browser = await chromium.launch({ dumpio: !!process.env.DUMPIO, args });
  const page = await browser.newPage({ viewport: { width: 800, height: 700 } });
  page.on('crash', () => console.log('[drive] the page crashed (renderer process died)'));
  page.on('pageerror', (e) => {
    console.log(`[pageerror] ${e.message}\n${e.stack}`);
    if (process.env.EXITONERROR) process.exit(1);   // the game has stopped: nothing more to see
  });
  page.on('console', (m) => {
    let t = m.text();
    if (t.startsWith('[AgbMain]')) return;
    if (t.startsWith('[t] ')) t = t.replace(/ (\d+)$/, (_, n) => ' ' + (table[n] || n)); // WEB_TRACE lines
    console.log(`[console] ${t}`);
  });
  // Keep a flood of messages (e.g. a failing assert in a loop) from taking the page down:
  // pass on the first 300, then count the rest (and say once that lines are being dropped).
  // The harness's own debug lines ([ref] script trace, [player] and other Web_Debug* output) have a
  // separate, much larger limit (MAXREF), so a long reference run isn't cut off after 300 lines.
  await page.addInitScript(([MAXLOG, MAXREF]) => {
    const log = console.log.bind(console), err = console.error.bind(console);
    let n = 0, r = 0;
    const isDebug = (a) => typeof a[0] === 'string' && /^\[(ref|player)\] /.test(a[0]);
    const wrap = (f) => (...a) => {
      if (isDebug(a)) { if (++r <= MAXREF) f(...a); else if (r === MAXREF + 1) f(`[drive] over ${MAXREF} debug lines: dropping the rest`); return; }
      if (++n <= MAXLOG) f(...a);
      else if (n === MAXLOG + 1) f(`[drive] over ${MAXLOG} messages: dropping the rest`);
      else if (n % 100000 === 0) f(`[drive] ${n} messages`);
    };
    console.log = wrap(log); console.error = wrap(err); console.warn = wrap(err);
  }, [+(process.env.MAXLOG || 300), +(process.env.MAXREF || 1000000)]);
  // If the game stops handing frames back (a loop waiting on something that only the
  // V-blank interrupt would change), pause it in the debugger and print where it is.
  const cdp = await page.context().newCDPSession(page);
  await cdp.send('Debugger.enable');
  cdp.on('Debugger.paused', async (ev) => {
    console.log('[drive] paused in:\n' + ev.callFrames.slice(0, 25).map((f) => '  ' + f.functionName).join('\n'));
    await cdp.send('Debugger.resume').catch(() => {});
  });
  const pauseIfHung = () => cdp.send('Debugger.pause').catch((e) => console.log('[drive] pause failed: ' + e.message));
  // TURBO=1: the game runs as fast as it can (keys are then held for exact frame counts).
  const turbo = !!process.env.TURBO;
  if (turbo) await page.addInitScript(() => { window.Module = window.Module || {}; Module.pwTurbo = true; });
  const hold = async (key, frames) => {
    if (turbo) { await page.evaluate(([k, f]) => Module.pwHoldKeys(Module.pwKeyBits[k], f), [key, frames]); await waitFrames(frames); }
    else { await page.keyboard.down(key); await waitFrames(frames); await page.keyboard.up(key); }
  };
  // env LOADSAVE=file.sav: start with that save stored (as the page's Import save would)
  if (process.env.LOADSAVE) {
    const b64 = fs.readFileSync(process.env.LOADSAVE).toString('base64');
    await page.addInitScript((x) => { try { localStorage.setItem('pokemon-world-save-v1', x); } catch (e) {} }, b64);
  }
  await page.goto(url);

  const timeout = (ms, v) => new Promise((r) => setTimeout(() => r(v), ms));
  const state = () => Promise.race([page.evaluate(() => {
    if (!window.Module || !Module.calledRun || !Module._Web_DebugAddresses) return null;
    const a = Module._Web_DebugAddresses() >> 2;
    const main = HEAPU32[a + 4] >> 2, tasks = HEAPU32[a + 5];
    const t = [];
    for (let i = 0; i < 16; i++) {
      const base = tasks + i * 40;
      if (HEAPU8[base + 4]) t.push(HEAPU32[base >> 2]);
    }
    return { mem: HEAPU8.length >> 20, frame: Module.pwFrameCount || 0, cb1: HEAPU32[main], cb2: HEAPU32[main + 1], tasks: t };
  }), timeout(3000, 'hung')]);
  const describe = (s) => s && s !== 'hung'
    ? `frame ${s.frame} mem ${s.mem}MB cb2=${table[s.cb2] || s.cb2} cb1=${table[s.cb1] || s.cb1} tasks=[${s.tasks.map((f) => table[f] || f).join(', ')}]`
    : String(s);
  const waitFrames = async (n) => {
    const s0 = await state();
    if (!s0 || s0 === 'hung') throw new Error('page not running: ' + describe(s0));
    for (;;) {
      const s = await state();
      if (s === 'hung') { await pauseIfHung(); await timeout(2000); throw new Error('page hung'); }
      if (s.frame >= s0.frame + n) return s;
      await timeout(turbo ? 5 : 30);
    }
  };

  try {
    for (;;) { const s = await state(); if (s && s !== 'hung' && s.frame > 0) break; await timeout(200); }
    // (set here: shell.html replaces a Module object made before the page's scripts run)
    if (process.env.AUDIOLOG) await page.evaluate(() => { Module.pwAudioLog = true; });
    for (const st of steps) {
      const [op, a, b, c, d] = st;
      if (op === 'wait') await waitFrames(a);
      else if (op === 'call') await page.evaluate(([f, x]) => Module['_' + f](x), [a, b]); // e.g. Web_DebugWindows (prints)
      else if (op === 'savefile') { // write the game's stored save (localStorage) to outdir/<a>
        const b64 = await page.evaluate(() => localStorage.getItem('pokemon-world-save-v1'));
        if (!b64) console.log('savefile: no save stored');
        else { fs.writeFileSync(path.join(out, a), Buffer.from(b64, 'base64')); console.log('savefile: ' + a); }
      }
      else if (op === 'eval') console.log('eval: ' + JSON.stringify(await page.evaluate(a))); // e.g. "Module.pwMusicInfo().want"
      else if (op === 'call2') await page.evaluate(([f, x, y]) => Module['_' + f](x, y), [a, b, c]); // e.g. Web_DebugSetVar, var, value
      else if (op === 'trace') await page.evaluate((tbl) => { // log callbacks and tasks every frame from now on
        const w = Module.pwWaitForNextFrame;
        Module.pwWaitForNextFrame = function () {
          const a = Module._Web_DebugAddresses() >> 2, main = HEAPU32[a + 4] >> 2, tasks = HEAPU32[a + 5], t = [];
          for (let i = 0; i < 16; i++) if (HEAPU8[tasks + i * 40 + 4]) t.push(tbl[HEAPU32[(tasks + i * 40) >> 2]]);
          console.log(`[trace] ${Module.pwFrameCount} cb2=${tbl[HEAPU32[main + 1]]} cb1=${tbl[HEAPU32[main]]} vb=${tbl[HEAPU32[main + 2]]} state=${HEAPU8[(main << 2) + 0x438] ?? ''} ${t.join(',')}`);
          return w();
        };
      }, table);
      else if (op === 'state') console.log(describe(await state()));
      else if (op === 'audioinfo') console.log('audioinfo: ' + JSON.stringify(await page.evaluate(() => Module.pwAudioInfo())));
      else if (op === 'audio') {
        await page.evaluate(() => { Module.pwAudioCapture = []; });
        if (c) { // keep pressing a key every 20 frames meanwhile
          for (let f = 0; f < (b || 180); f += 20) { await hold(c, 3); await waitFrames(17); }
        } else {
          await waitFrames(b || 180);
        }
        const r = await page.evaluate(() => {
          const chunks = Module.pwAudioCapture; Module.pwAudioCapture = null;
          let n = 0; for (const c of chunks) n += c.length;
          const pcm = new Int16Array(n); let i = 0, sumSq = 0, peak = 0, zc = 0, prev = 0, dc = 0;
          for (const c of chunks) for (let j = 0; j < c.length; j++) {
            const v = c[j]; pcm[i++] = Math.max(-32768, Math.min(32767, Math.round(v * 32767)));
            sumSq += v * v; dc += v; peak = Math.max(peak, Math.abs(v));
            if ((j & 1) === 0) { if ((v >= 0) !== (prev >= 0)) zc++; prev = v; } // left channel zero crossings
          }
          const u8 = new Uint8Array(pcm.buffer); let s = '';
          for (let k = 0; k < u8.length; k += 0x8000) s += String.fromCharCode.apply(null, u8.subarray(k, k + 0x8000));
          return { b64: btoa(s), frames: chunks.length, samples: n / 2, rms: Math.sqrt(sumSq / Math.max(1, n)), peak, dc: dc / Math.max(1, n), zc };
        });
        const data = Buffer.from(r.b64, 'base64'), rate = 42048, hdr = Buffer.alloc(44);
        hdr.write('RIFF', 0); hdr.writeUInt32LE(36 + data.length, 4); hdr.write('WAVEfmt ', 8); hdr.writeUInt32LE(16, 16);
        hdr.writeUInt16LE(1, 20); hdr.writeUInt16LE(2, 22); hdr.writeUInt32LE(rate, 24); hdr.writeUInt32LE(rate * 4, 28);
        hdr.writeUInt16LE(4, 32); hdr.writeUInt16LE(16, 34); hdr.write('data', 36); hdr.writeUInt32LE(data.length, 40);
        fs.writeFileSync(path.join(out, `${a}.wav`), Buffer.concat([hdr, data]));
        const secs = r.samples / rate;
        console.log(`audio ${a}: ${r.frames} frames, ${secs.toFixed(2)} s, rms ${r.rms.toFixed(5)} peak ${r.peak.toFixed(4)} ` +
                    `dc ${r.dc.toFixed(5)} zero crossings/s ${(r.zc / Math.max(secs, 1e-9)).toFixed(0)}; ${describe(await state())}`);
      }
      else if (op === 'shot') {
        await page.locator('#screen-stack').screenshot({ path: path.join(out, `${a}.png`), timeout: 5000 }); // the picture and, in Unova, the 3D map under it
        console.log(`shot ${a}: ${describe(await state())}`);
      } else if (op === 'vram') {
        // raw dump: IO regs (0x400), palette (0x400), VRAM (0x18000), OAM (0x400)
        const b64 = await page.evaluate(() => { const a = Module._Web_DebugAddresses() >> 2;
          const parts = [[HEAPU32[a], 0x400], [HEAPU32[a + 1], 0x400], [HEAPU32[a + 2], 0x18000], [HEAPU32[a + 3], 0x400]];
          let s = ''; for (const [ad, n] of parts) { const u = HEAPU8.subarray(ad, ad + n); for (let i = 0; i < u.length; i += 0x8000) s += String.fromCharCode.apply(null, u.subarray(i, i + 0x8000)); }
          return btoa(s); });
        fs.writeFileSync(path.join(out, `${a}.bin`), Buffer.from(b64, 'base64'));
        console.log(`vram ${a}: ${describe(await state())}`);
      } else if (op === 'press') {
        for (let i = 0; i < (b || 1); i++) {
          await hold(a, 3); await waitFrames(c || 8);
        }
      } else if (op === 'hold') {
        await hold(a, b || 16); await waitFrames(4);
      } else if (op === 'chord') {
        // several keys at once, e.g. ["chord", ["KeyS", "Enter"], 6] = R + START (the debug menu)
        const n = b || 6;
        if (turbo) {
          await page.evaluate(([ks, f]) => Module.pwHoldKeys(ks.reduce((m, k) => m | Module.pwKeyBits[k], 0), f), [a, n]);
        } else {
          for (const k of a) await page.keyboard.down(k);
        }
        await waitFrames(n);
        if (!turbo) for (const k of a) await page.keyboard.up(k);
        await waitFrames(4);
      } else if (op === 'pressUntil') {
        // press `a` every 20 frames until a task/callback matching `b` runs (at most c frames)
        const max = c || 3000;
        const s0 = await state();
        for (;;) {
          const s = await state();
          const names = [table[s.cb2] || '', ...s.tasks.map((f) => table[f] || '')];
          if (names.some((n) => n.includes(b))) break;
          if (s.frame > s0.frame + max) { console.log(`pressUntil ${b}: gave up at ${describe(s)}`); break; }
          await hold(a, 3); await waitFrames(17);
        }
      } else if (op === 'play') {
        const s0 = await state(), max = b || 9000, winAfter = c || 900, stopIn = d || 0;
        let i = 1, idle = 0, fight = 0, wins = 0, last = s0.frame, picked = 0;
        for (;;) {
          const s = await state();
          if (s === 'hung') { await pauseIfHung(); await timeout(2000); throw new Error('page hung'); }
          const cb = table[s.cb2] || '';
          if (s.frame > s0.frame + max) { console.log(`play ${a}: gave up at ${describe(s)}`); break; }
          if (cb.includes('BattleMainCB')) {
            idle = 0;
            fight += s.frame - last;
            if (stopIn && wins === stopIn - 1 && fight > 900) { console.log(`play ${a}: stopped in battle ${stopIn}`); break; }
            if (fight > winAfter) { await page.evaluate((o) => Module._Web_DebugWinBattle(o), wins + 1 === +process.env.LOSEAT ? 2 : 1); fight = -600; wins++; }
          } else {
            fight = 0;
            idle = cb.includes('CB2_Overworld') && !(await page.evaluate(() => Module._Web_PlayerBusy())) ? idle + 1 : 0;
            if (idle >= 6) { console.log(`play ${a}: done after ${s.frame - s0.frame} frames, ${wins} battles won`); break; }
          }
          last = s.frame;
          if (i++ % (+process.env.SHOTEVERY || 1) === 0) await page.locator('#screen-stack').screenshot({ path: path.join(out, `${a}${String(i - 1).padStart(3, '0')}.png`), timeout: 5000 });
          // the party menu before a multi battle: the first three Pokémon, then Confirm (the cursor goes there itself)
          const choosing = s.tasks.some((f) => (table[f] || '').includes('Task_HandleChooseMonInput'));
          if (!cb.includes('BattleMainCB') && choosing && picked > 0 && picked < (+process.env.PICK || 3)) { await hold('ArrowDown', 6); await waitFrames(24); }
          // the Battle Factory's screens: the next Poké Ball, the menu's second row (Rent, Swap), Yes
          const factory = s.tasks.map((f) => table[f] || '').filter((n) => /^(Select|Swap)_Task_/.test(n));
          if (factory.length) {
            if (factory.some((n) => n.endsWith('HandleMenu'))) await waitFrames(60);   // the menu slides in
            const keys = factory.some((n) => n.endsWith('HandleMenu')) ? ['ArrowDown', 'KeyZ']
              : factory.some((n) => n.endsWith('HandleYesNo')) ? ['KeyZ']
                : factory.some((n) => n.endsWith('HandleChooseMons')) ? ['ArrowRight', 'KeyZ'] : [];
            for (const k of keys) { await hold(k, 4); await waitFrames(30); }
            await waitFrames(20);
            continue;
          }
          if (!idle) await hold('KeyZ', choosing ? 6 : 3);
          if (choosing && !cb.includes('BattleMainCB')) picked = picked >= (+process.env.PICK || 3) ? 0 : picked + 1;
          await waitFrames(choosing ? 45 : 30);
        }
      } else if (op === 'until') {
        const max = b || 3000;
        const s0 = await state();
        let s;
        for (;;) {
          s = await state();
          if (s === 'hung') throw new Error('page hung');
          const names = [table[s.cb2] || '', ...s.tasks.map((f) => table[f] || '')];
          if (names.some((n) => n.includes(a))) break;
          if (s.frame > s0.frame + max) { console.log(`until ${a}: gave up at ${describe(s)}`); break; }
          await timeout(30);
        }
      }
    }
  } catch (e) {
    console.log('[drive] ' + e.message);
    await page.locator('#screen').screenshot({ path: path.join(out, 'error.png'), timeout: 5000 }).catch(() => {});
  }
  process.exit(0);
})();
