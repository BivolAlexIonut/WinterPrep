/** Runs a Sim for any number of peers. Used by the browser (solo and hosting) and the Node server. */
import { Sim, type Cmd, type Msg } from './sim.ts';
export interface Peer { id: string; deliver(ms: Msg[], snap: any | null): void }
export class Host {
  peers = new Map<string, Peer>(); private n = 0; paused = false;
  constructor(public sim: Sim) {}
  join(p: Peer, name: string, color: number, hair: number, ch?: string) { const old = this.peers.get(p.id); if (old) this.peers.delete(p.id); this.flush(null); this.peers.set(p.id, p); this.sim.join(p.id, clean(name), (color | 0) % 6, (hair | 0) % 10, typeof ch === 'string' ? ch : undefined); this.flush(null); }
  leave(id: string) { if (!this.peers.delete(id)) return; this.sim.leave(id); this.flush(null); }
  cmd(id: string, c: Cmd) { try { this.sim.cmd(id, c); } catch (e) { console.error('command failed', c?.c, e); } }
  state(id: string, s: any) { this.sim.state(id, s); }
  tick(dt: number) { if (!this.paused && this.peers.size) this.sim.step(dt); this.n++; this.flush(this.sim.snapshot()); }
  private flush(snap: any) { const ms = this.sim.drain(); if (!ms.length && !snap) return; for (const p of this.peers.values()) p.deliver(ms.filter(m => !m.to || m.to === p.id), snap); }
}
export const clean = (s: string) => String(s || 'Survivor').replace(/[^\p{L}\p{N} _.\-']/gu, '').trim().slice(0, 16) || 'Survivor';
