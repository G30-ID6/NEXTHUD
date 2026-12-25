// NEXTHUD simulator core (v3.67): runs the car's NEXTHUD loop (sim.wasm, Asyncify) at a clock the page controls
class NexthudSim {
  constructor(bytes, hooks) {
    this.hooks = hooks || {};
    this.now = 1000;          // the head unit's CLOCK_MONOTONIC, ms
    this.sleepUntil = 0;
    this.state = 'idle';
    const self = this;
    const env = {
      sim_now: () => self.now,
      sim_wall: () => (self.hooks.wall || 0) + self.now,  // hooks.wall: the date at the start, ms since 1970
      sim_log: (p, n) => { const s = self.dec.decode(self.u8().subarray(p, p + n)); self.hooks.log && self.hooks.log(s); },
      sim_present: (p) => { self.hooks.frame && self.hooks.frame(self.u8().subarray(p, p + 277 * 160 * 4), self.now); return 1; },
      sim_route_start: () => { self.hooks.routeStart && self.hooks.routeStart(self.now); },
      sim_sleep: (ms) => {
        if (self.rewinding) { self.ex.asyncify_stop_rewind(); self.rewinding = false; return; }
        self.sleepUntil = self.now + ms;
        self.ex.asyncify_start_unwind(self.async);
      },
    };
    this.inst = new WebAssembly.Instance(new WebAssembly.Module(bytes), { env });
    this.ex = this.inst.exports;
    this.dec = new TextDecoder();
    this.enc = new TextEncoder();
    this.async = this.ex.sim_async();
    this.io = this.ex.sim_io();
    this.started = false;
  }
  u8() { return new Uint8Array(this.ex.memory.buffer); }
  setFile(path, text) {
    const p = this.enc.encode(path), d = this.enc.encode(text), m = this.u8();
    m.set(p, this.io); m[this.io + p.length] = 0; m.set(d.subarray(0, 60000), this.io + p.length + 1);
    this.ex.sim_file_set(p.length, Math.min(d.length, 60000));
  }
  delFile(path) { const p = this.enc.encode(path), m = this.u8(); m.set(p, this.io); m[this.io + p.length] = 0; this.ex.sim_file_del(); }
  // run until the loop sleeps; returns the time it wants to wake
  resume() {
    if (!this.started) { this.started = true; this.ex.sim_main(); }
    else { this.rewinding = true; this.ex.asyncify_start_rewind(this.async); this.ex.sim_main(); }
    if (this.ex.asyncify_get_state() === 1) this.ex.asyncify_stop_unwind();
    else this.state = 'ended';
    return this.sleepUntil;
  }
  // advance the clock to t, waking the loop each time it asked
  advanceTo(t, before) {
    let guard = 0;
    while (this.state !== 'ended' && guard++ < 100000) {
      if (!this.started) { this.resume(); continue; }
      if (this.sleepUntil > t) break;
      this.now = Math.max(this.now, this.sleepUntil);
      before && before(this.now);
      this.resume();
    }
    this.now = Math.max(this.now, t);
  }
}
if (typeof module !== 'undefined') module.exports = NexthudSim;
