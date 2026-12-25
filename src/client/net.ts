import { Host, type Peer } from '../shared/host.ts';
import { Sim, type Cmd, type Msg } from '../shared/sim.ts';
import type { Game, Link } from './game.ts';
export interface Who { uid: string; name: string; color: number; hair: number; ch?: string }
const now = () => performance.now() / 1000;
/** a timer that keeps running when the tab is hidden, so a host never freezes their guests */
function ticker(ms: number, f: () => void) { try { const w = new Worker(URL.createObjectURL(new Blob([`setInterval(()=>postMessage(0),${ms})`], { type: 'text/javascript' }))); w.onmessage = f; return () => w.terminate(); } catch { const i = setInterval(f, ms); return () => clearInterval(i); } }

// ------------------------------------------------------------------ solo, and hosting for a room
export class LocalHost implements Link {
  kind: 'solo' | 'host' = 'solo'; host: Host; private stop: () => void; private last = now(); room?: RoomHost; onSave?: () => void; private saveT = 0;
  constructor(public sim: Sim, private g: Game, public who: Who) {
    this.host = new Host(sim); this.host.join({ id: who.uid, deliver: (ms, sn) => { for (const m of ms) g.apply(clone(m)); if (sn && g.ready) g.snap(clone(sn), now()); } }, who.name, who.color, who.hair, who.ch);
    this.stop = ticker(50, () => { const t = now(); let d = t - this.last; if (d < .098) return; if (d > .6) d = .1; this.last = t; if (this.kind === 'solo' && document.hidden) return; for (; d > .001; d -= .1) this.host.tick(Math.min(.1, d)); this.saveT += .1; if (this.saveT > 25) { this.saveT = 0; this.onSave?.(); } });
  }
  set paused(v: boolean) { this.host.paused = v && this.kind === 'solo'; } get paused() { return this.host.paused; }
  send(c: Cmd) { this.host.cmd(this.who.uid, c); } state(s: any) { this.host.state(this.who.uid, s); } close() { this.stop(); this.room?.close(); this.onSave?.(); }
}
const clone = <T>(o: T): T => JSON.parse(JSON.stringify(o));

// ------------------------------------------------------------------ dedicated server over WebSocket
export class WsLink implements Link {
  kind = 'join' as const; private ws: WebSocket; onclose: (why: string) => void = () => {}; private open = false; private q: string[] = [];
  constructor(url: string, private g: Game, who: Who) { const ws = this.ws = new WebSocket(url); ws.onopen = () => { this.open = true; ws.send(JSON.stringify({ i: who })); for (const m of this.q) ws.send(m); }; ws.onmessage = e => { const m = JSON.parse(e.data); if (m.ms) for (const x of m.ms) g.apply(x); if (m.sn && g.ready) g.snap(m.sn, now()); }; ws.onclose = () => this.onclose(this.open ? 'The connection to the camp was lost.' : 'Could not reach that camp.'); }
  private tx(o: any) { const s = JSON.stringify(o); if (this.ws.readyState === 1) this.ws.send(s); else if (this.ws.readyState === 0) this.q.push(s); } send(c: Cmd) { this.tx({ c }); } state(s: any) { if (this.ws.readyState === 1) this.tx({ s }); } close() { this.onclose = () => {}; this.ws.close(); }
}

// ------------------------------------------------------------------ co-op inside a shared claude.ai page
/* A room only offers "presence": one small object per viewer, latest value wins, 4 KiB each.
 * Reliable delivery is built on top: each side publishes a sliding window of numbered chunks and
 * acknowledges the other side's last number, so nothing is lost when updates are coalesced. */
export interface RoomApi { join(n: string): Promise<any>; presence(p: any): Promise<void>; onPeers(f: (c: any) => void, e?: (e: any) => void): () => void; peers(): readonly any[]; connected(): boolean }
const WIN = 1750, CHUNK = 850, bytes = (s: string) => new TextEncoder().encode(s).length;
export class Tx { seq = 0; acked = 0; buf: [number, string][] = []; private pend = ''; push(m: any) { this.pend += JSON.stringify(m) + '\n'; } seal() { let p = this.pend; this.pend = ''; while (p.length) { let n = Math.min(CHUNK, p.length); if (n < p.length && /[\uD800-\uDBFF]/.test(p[n - 1])) n--; this.buf.push([++this.seq, p.slice(0, n)]); p = p.slice(n); } } ack(n: number) { while (this.buf.length && this.buf[0][0] <= n) this.buf.shift(); this.acked = Math.max(this.acked, n); } window(max = WIN) { const o: [number, string][] = []; let b = 0; for (const c of this.buf) { b += bytes(JSON.stringify(c)); if (o.length && b > max) break; o.push(c); } return o; } }
export class Rx { seq: number; private part = ''; constructor(s = 0) { this.seq = s; } take(q: any): any[] { const out: any[] = []; if (!Array.isArray(q)) return out; for (const c of q) if (c[0] === this.seq + 1) { this.seq++; this.part += c[1]; let i; while ((i = this.part.indexOf('\n')) >= 0) { try { out.push(JSON.parse(this.part.slice(0, i))); } catch { /* damaged chunk from an untrusted peer */ } this.part = this.part.slice(i + 1); } } return out; } }
export class RoomHost {
  private rm: any; private tx = new Tx(); private ps = new Map<string, { uid: string; rx: Rx; base: number; ack: number; t: number }>(); private snap: any = null; private off: (() => void)[] = []; private dead = false;
  constructor(private lh: LocalHost, private api: RoomApi, public code: string) {}
  async start() {
    this.rm = await this.api.join('camp-' + this.code.toLowerCase()); this.lh.kind = 'host'; this.lh.paused = false; this.lobby(); const me = this.lh.host.peers.get(this.lh.who.uid)!, d0 = me.deliver; void d0;
    this.off.push(this.rm.onPeers((c: any) => { for (const p of c.peers) if (!p.sameTab && p.kind === 'viewer') this.hear(p); for (const p of c.left) this.drop(p.peer); })); this.off.push(ticker(100, () => this.pump()));
  }
  private hear(p: any) {
    const d = p.presence; if (d?.r !== 'c' || !d.uid) return; let s = this.ps.get(p.peer); if (!s) { if (this.ps.size >= 7) return; const uid = 'r-' + String(d.uid).slice(0, 40); for (const [k, o] of this.ps) if (o.uid === uid) this.drop(k); this.tx.seal(); s = { uid, rx: new Rx(), base: this.tx.seq, ack: this.tx.seq, t: now() }; this.ps.set(p.peer, s); this.lh.host.join({ id: uid, deliver: (ms, sn) => { for (const m of ms) if (m.to) this.tx.push(m); if (sn) this.snap = sn; } }, d.n, d.c, d.h, d.ch); this.lobby(); }
    if (typeof d.a === 'number' && d.b === s.base && d.a > s.ack) { s.ack = Math.min(d.a, this.tx.seq); s.t = now(); } if (s.ack === this.tx.seq) s.t = now(); for (const m of s.rx.take(d.q)) this.lh.host.cmd(s.uid, m); if (Array.isArray(d.s)) { const [x, z, r, a, h, f] = d.s; this.lh.host.state(s.uid, { x, z, r, a, h, f }); }
  }
  private drop(peer: string) { const s = this.ps.get(peer); if (!s) return; this.ps.delete(peer); this.lh.host.leave(s.uid); this.lobby(); }
  /** broadcast messages reach every guest once, through the host player's own delivery */
  broadcast(m: Msg) { if (this.ps.size) this.tx.push(m); }
  private pump() {
    if (this.dead) return; for (const [k, s] of this.ps) if (now() - s.t > 14) this.drop(k); this.tx.seal(); let lo = this.tx.seq; for (const s of this.ps.values()) lo = Math.min(lo, s.ack); this.tx.ack(lo); const base: any = {}, acks: any = {}; for (const [k, s] of this.ps) { base[k] = s.base; acks[k] = s.rx.seq; }
    const o: any = { r: 'h', q: this.tx.window(), b: base, k: acks, s: this.snap }; while (this.snap && bytes(JSON.stringify(o)) > 3900 && o.s.e.length) o.s = { ...o.s, e: o.s.e.slice(0, -3) }; this.rm.presence(o).catch(() => {});
  }
  private lobby() { this.api.presence({ camp: { code: this.code, name: this.lh.who.name, n: this.ps.size + 1, day: Math.floor(this.lh.sim.t) + 1 } }).catch(() => {}); }
  close() { this.dead = true; for (const f of this.off) f(); this.api.presence({ camp: null }).catch(() => {}); this.rm?.leave?.(); }
}
export class RoomLink implements Link {
  kind = 'join' as const; private rm: any; private tx = new Tx(); private rx: Rx | null = null; private base = -1; private st: any = null; private off: (() => void)[] = []; onclose: (w: string) => void = () => {}; private seen = 0; private hostPeer = '';
  constructor(private g: Game, private api: RoomApi, private code: string, private who: Who) {}
  async start() { this.rm = await this.api.join('camp-' + this.code.toLowerCase()); this.seen = now(); this.off.push(this.rm.onPeers((c: any) => { for (const p of c.peers) if (!p.sameTab && p.presence?.r === 'h' && (!this.hostPeer || p.peer === this.hostPeer)) this.hear(p, this.rm.peers().find((q: any) => q.sameTab)?.peer); if (c.left.some((p: any) => p.peer === this.hostPeer)) this.onclose('The host put out the fire and left.'); })); this.off.push(ticker(100, () => { this.pump(); if (now() - this.seen > 20) { this.seen = 1e12; this.onclose(this.hostPeer ? 'Lost contact with the host.' : 'No camp answers to that name.'); } })); }
  private hear(p: any, me?: string) { const d = p.presence; if (!me) return; this.hostPeer = p.peer; const b = d.b?.[me]; if (typeof b !== 'number') return; this.seen = now(); if (this.base !== b) { this.base = b; this.rx = new Rx(b); this.tx.ack(0); } for (const m of this.rx!.take(d.q)) { if (m.to && m.to !== 'r-' + this.who.uid) continue; this.g.apply(m); } if (typeof d.k?.[me] === 'number') this.tx.ack(d.k[me]); if (d.s && this.g.ready) this.g.snap(clone(d.s), now()); }
  private pump() { this.tx.seal(); const w = this.who; this.rm.presence({ r: 'c', uid: w.uid, n: w.name, c: w.color, h: w.hair, ch: w.ch, q: this.tx.window(), a: this.rx?.seq ?? 0, b: this.base, s: this.st }).catch(() => {}); }
  send(c: Cmd) { this.tx.push(c); } state(s: any) { this.st = [s.x, s.z, s.r, s.a, s.h, s.f]; } close() { this.onclose = () => {}; for (const f of this.off) f(); this.rm?.leave?.(); }
}
/** hook so a room host forwards broadcast messages exactly once */
export function openRoom(lh: LocalHost, api: RoomApi, code: string) { const r = new RoomHost(lh, api, code); const p = lh.host.peers.get(lh.who.uid) as Peer, d = p.deliver.bind(p); p.deliver = (ms, sn) => { for (const m of ms) if (!m.to) r.broadcast(m); d(ms, sn); }; lh.room = r; return r.start().then(() => r); }
