import * as THREE from 'three';
import { HALF, GRID, World } from '../shared/world.ts';
import { WorldState, ck, cellOf } from '../shared/state.ts';
import { clamp } from '../shared/util.ts';
import { NOISE, U } from './materials.ts';

const TR = 512, TW = 64, TX = TR / TW; // track texture: 512 px over 64 m, wrapped around the player
export class Tracks {
  data = new Uint8Array(TR * TR); tex: THREE.DataTexture; pack = new Uint8Array(GRID * GRID); cx = 1e9; cz = 1e9; dirty = true; private acc = 0; private up = 0;
  constructor() { const t = this.tex = new THREE.DataTexture(this.data, TR, TR, THREE.RedFormat); t.wrapS = t.wrapT = THREE.RepeatWrapping; t.minFilter = t.magFilter = THREE.LinearFilter; t.unpackAlignment = 1; t.needsUpdate = true; U.uTracks.value = t; }
  private fill(px: number, pz: number) { const x = Math.floor(px / TX + HALF), z = Math.floor(pz / TX + HALF); return x < 0 || z < 0 || x >= GRID || z >= GRID ? 0 : this.pack[z * GRID + x] * .55; }
  center(x: number, z: number) { const nx = Math.floor(x * TX), nz = Math.floor(z * TX), h = TR / 2; U.uTrackC.value.set(x, z); if (nx === this.cx && nz === this.cz) return; const full = Math.abs(nx - this.cx) >= TR || Math.abs(nz - this.cz) >= TR; const w = (a: number) => ((a % TR) + TR) % TR;
    if (full) { for (let j = nz - h; j < nz + h; j++) for (let i = nx - h; i < nx + h; i++) this.data[w(j) * TR + w(i)] = this.fill(i, j); }
    else { const sx = Math.sign(nx - this.cx), sz = Math.sign(nz - this.cz); for (let i = this.cx; i !== nx; i += sx) { const c = sx > 0 ? i + h : i - h - 1; for (let j = nz - h; j < nz + h; j++) this.data[w(j) * TR + w(c)] = this.fill(c, j); } for (let j = this.cz; j !== nz; j += sz) { const c = sz > 0 ? j + h : j - h - 1; for (let i = nx - h; i < nx + h; i++) this.data[w(c) * TR + w(i)] = this.fill(i, c); } } this.cx = nx; this.cz = nz; this.dirty = true; }
  stamp(x: number, z: number, rx: number, rz: number, a: number, v = 255) { if (Math.abs(x * TX - this.cx) > TR / 2 - 12 || Math.abs(z * TX - this.cz) > TR / 2 - 12) return; const c = Math.cos(a), s = Math.sin(a), R = Math.max(rx, rz) * 1.3, x0 = Math.floor((x - R) * TX), x1 = Math.ceil((x + R) * TX), z0 = Math.floor((z - R) * TX), z1 = Math.ceil((z + R) * TX); for (let j = z0; j <= z1; j++) for (let i = x0; i <= x1; i++) { const dx = i / TX - x, dz = j / TX - z, u = (dx * c - dz * s) / rx, w = (dx * s + dz * c) / rz, d = u * u + w * w; if (d > 1.5) continue; const k = v * clamp(1.5 - d), q = (((j % TR) + TR) % TR) * TR + (((i % TR) + TR) % TR); if (this.data[q] < k) this.data[q] = k; } this.dirty = true; }
  tread(x: number, z: number, n = 26) { const i = Math.round(z + HALF) * GRID + Math.round(x + HALF); if (this.pack[i] !== undefined) this.pack[i] = Math.min(255, this.pack[i] + n); }
  packed(x: number, z: number) { return (this.pack[Math.round(z + HALF) * GRID + Math.round(x + HALF)] || 0) / 255; }
  update(dt: number, snow: number) { this.acc += dt * (.15 + snow * 2.6); if (this.acc >= 1) { const k = Math.floor(this.acc); this.acc -= k; const d = this.data; for (let i = 0; i < d.length; i++) if (d[i]) d[i] = d[i] > k ? d[i] - k : 0; if (Math.random() < .25) { const p = this.pack; for (let i = 0; i < p.length; i++) if (p[i]) p[i]--; } this.dirty = true; } this.up += dt; if (this.dirty && this.up > .06) { this.up = 0; this.dirty = false; this.tex.needsUpdate = true; } }
}
const CH = 32;
export class Terrain {
  group = new THREE.Group(); private chunks = new Map<number, THREE.Mesh>(); mat: THREE.MeshLambertMaterial; water: THREE.Mesh; private queue: number[] = [];
  constructor(private w: World, private st: WorldState, private range = 2) {
    const N = 256, d = new Uint8Array(N * N * 4); for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) { const x = (i + .5) / N * HALF * 2 - HALF, z = (j + .5) / N * HALF * 2 - HALF, a = w.ice(x, z, 0), b = w.ice(x, z, 10); const q = (j * N + i) * 4; d[q] = clamp((a + 1) / 3) * 255; d[q + 1] = clamp((b - a) / 2) * 255; d[q + 3] = 255; }
    const t = new THREE.DataTexture(d, N, N, THREE.RGBAFormat); t.magFilter = t.minFilter = THREE.LinearFilter; t.needsUpdate = true; U.uIce.value = t;
    this.mat = new THREE.MeshLambertMaterial({ color: 0xffffff });
    this.mat.onBeforeCompile = s => { Object.assign(s.uniforms, U); s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vW;').replace('#include <project_vertex>', '#include <project_vertex>\nvW=(modelMatrix*vec4(transformed,1.)).xyz;');
      s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>\nuniform float uTime,uAurora,uSnow,uNight,uSparkle; uniform sampler2D uTracks; uniform vec2 uTrackC; uniform vec3 uSun; varying vec3 vW; ${NOISE}
        float trk(vec2 p){ vec2 d=abs(p-uTrackC); float m=1.-smoothstep(29.,31.5,max(d.x,d.y)); return texture2D(uTracks,p/64.).r*m; }`)
        .replace('#include <normal_fragment_maps>', `#include <normal_fragment_maps>
        vec3 wn_=inverseTransformDirection(normal,viewMatrix); vec2 p=vW.xz; float slope=1.-wn_.y;
        float rock=smoothstep(.2,.34,slope+vn(p*.6)*.09); float t0=trk(p),e=.125; vec2 g=vec2(trk(p+vec2(e,0.))-trk(p-vec2(e,0.)),trk(p+vec2(0.,e))-trk(p-vec2(0.,e)));
        vec2 bump=vec2(vn(p*1.7+7.)-vn(p*1.7+vec2(7.3,7.)),vn(p*1.7+3.)-vn(p*1.7+vec2(3.,3.3)))*.55+vec2(vn(p*.42)-vn(p*.42+vec2(.12,0.)),vn(p*.42+9.)-vn(p*.42+vec2(9.,9.12)))*1.4;
        vec3 n2=normalize(wn_+vec3(g.x,0.,g.y)*1.15*(1.-rock)+vec3(bump.x,0.,bump.y)*.42); normal=normalize((viewMatrix*vec4(n2,0.)).xyz);
        vec3 snow=mix(vec3(.80,.865,.95),vec3(.90,.935,.985),vn(p*.23)*.7+vn(p*2.1)*.3); snow=mix(snow,vec3(.58,.68,.84),t0*.62);
        float shore=smoothstep(.75,.05,vW.y+vn(p*.8)*.35); snow=mix(snow,vec3(.62,.70,.78),shore*.55);
        vec3 rk=mix(vec3(.20,.225,.265),vec3(.33,.355,.40),vn(p*1.3+vW.y*2.)); rk=mix(rk,snow,smoothstep(.62,.8,vn(p*.9+vW.y)+ (1.-slope)*.25));
        diffuseColor.rgb=mix(snow,rk,rock);
        vec3 v_=normalize(cameraPosition-vW); vec3 h_=normalize(uSun+v_); vec2 cq=mod(floor(p*30.),vec2(613.,719.))+.5; float sp=h21(cq); float gl=step(.9945,sp)*pow(max(0.,dot(normalize(n2+(vec3(h21(cq+3.),h21(cq+5.),h21(cq+9.))-.5)*.9),h_)),26.)*(1.-rock);`)
        .replace('#include <emissivemap_fragment>', `#include <emissivemap_fragment>\ntotalEmissiveRadiance+=vec3(1.)*gl*uSparkle*1.1; totalEmissiveRadiance+=diffuseColor.rgb*aurora(p,uTime)*uAurora*.85;`); };
    const wm = new THREE.MeshLambertMaterial({ color: 0xffffff });
    wm.onBeforeCompile = s => { Object.assign(s.uniforms, U); s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vW;').replace('#include <project_vertex>', '#include <project_vertex>\nvW=(modelMatrix*vec4(transformed,1.)).xyz;');
      s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>\nuniform float uTime,uAurora,uGrow,uNight,uSparkle; uniform sampler2D uTracks,uIce; uniform vec2 uTrackC; uniform vec3 uSun; varying vec3 vW; ${NOISE}
        float trk(vec2 p){ vec2 d=abs(p-uTrackC); float m=1.-smoothstep(29.,31.5,max(d.x,d.y)); return texture2D(uTracks,p/64.).r*m; }
        float crk(vec2 p){ vec2 i=floor(p),f=fract(p); float a=9.,b=9.; for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){ vec2 g=vec2(x,y),o=vec2(h21(i+g),h21(i+g+17.)); float d=length(g+o-f); if(d<a){b=a;a=d;}else if(d<b)b=d; } return b-a; }`)
        .replace('#include <normal_fragment_maps>', `#include <normal_fragment_maps>
        vec2 p=vW.xz; vec4 q=texture2D(uIce,(p+${HALF}.)/${HALF * 2}.); float ice=q.r*3.-1.+q.g*2.*uGrow+(vn(p*.7)-.5)*.12;
        vec3 deep=mix(vec3(.025,.07,.12),vec3(.045,.12,.18),vn(p*.3+uTime*.12)); vec3 thin=vec3(.10,.23,.33),mid=vec3(.33,.52,.64),thick=vec3(.66,.79,.88);
        vec3 c=mix(thin,mid,smoothstep(.2,.8,ice)); c=mix(c,thick,smoothstep(.8,1.35,ice)); float dust=smoothstep(.45,.75,vn(p*.16)+vn(p*.9)*.25)*smoothstep(.7,1.1,ice); c=mix(c,vec3(.84,.90,.96),dust*.85);
        float k1=crk(p*.16),k2=crk(p*.55+4.); c=mix(c,vec3(.90,.96,1.),(1.-smoothstep(.0,.035,k1))*.7*(1.-dust)); c=mix(c,vec3(.8,.9,.97),(1.-smoothstep(.0,.03,k2))*.3*(1.-dust)); c=mix(c,c*.72,trk(p)*dust);
        float open=1.-smoothstep(.10,.16,ice+(vn(p*1.6)-.5)*.1); float rim=smoothstep(.02,.14,ice)*open; c=mix(c,mix(deep,vec3(.7,.84,.92),rim*.8),open);
        vec2 rp=vec2(vn(p*.9+uTime*.5)-.5,vn(p*.9-uTime*.45+5.)-.5)*.35*open+vec2(vn(p*.7)-.5,vn(p*.7+4.)-.5)*.05; vec3 n2=normalize(vec3(rp.x,1.,rp.y)); normal=normalize((viewMatrix*vec4(n2,0.)).xyz);
        diffuseColor.rgb=c; vec3 v_=normalize(cameraPosition-vW); float spc=pow(max(0.,dot(reflect(-uSun,n2),v_)),mix(60.,220.,open))*(1.-dust); vec2 fl=mod(floor(p*18.),vec2(613.,719.))+.5; float gl=step(.985,h21(fl))*dust*pow(max(0.,dot(normalize(vec3(h21(fl+1.)-.5,1.,h21(fl+2.)-.5)),normalize(uSun+v_))),24.);`)
        .replace('#include <emissivemap_fragment>', '#include <emissivemap_fragment>\ntotalEmissiveRadiance+=vec3(1.,.93,.82)*(spc*.5+gl)*uSparkle; totalEmissiveRadiance+=(c*.6+.22)*aurora(p+n2.xz*30.,uTime)*uAurora;'); };
    this.water = new THREE.Mesh(new THREE.PlaneGeometry(260, 260, 1, 1).rotateX(-Math.PI / 2), wm); this.water.receiveShadow = true; this.water.position.y = 0; this.group.add(this.water);
  }
  private build(k: number) {
    const cx = (k >> 8) - 64, cz = (k & 255) - 64, x0 = cx * CH, z0 = cz * CH, n = CH + 1, pos = new Float32Array(n * n * 3), nor = new Float32Array(n * n * 3), w = this.w, st = this.st, idx: number[] = []; let any = false;
    for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) { const x = x0 + i, z = z0 + j, q = (j * n + i) * 3; let y = w.height(x, z); for (const [a, b] of [[-.5, -.5], [.5, -.5], [-.5, .5], [.5, .5]]) { const f = st.floors.get(ck(cellOf(x + a), cellOf(z + b))); if (f && y > f.y - .06) y = f.y - .06; } if (y > -.4) any = true; pos[q] = x; pos[q + 1] = y; pos[q + 2] = z; const nx = w.height(x - 1, z) - w.height(x + 1, z), nz = w.height(x, z - 1) - w.height(x, z + 1), l = Math.hypot(nx, 2, nz); nor[q] = nx / l; nor[q + 1] = 2 / l; nor[q + 2] = nz / l; }
    if (!any) return null; for (let j = 0; j < CH; j++) for (let i = 0; i < CH; i++) { const a = j * n + i; if ((i + j) & 1) idx.push(a, a + n, a + 1, a + 1, a + n, a + n + 1); else idx.push(a, a + n, a + n + 1, a, a + n + 1, a + 1); }
    const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(pos, 3)); g.setAttribute('normal', new THREE.BufferAttribute(nor, 3)); g.setIndex(idx); g.computeBoundingSphere(); const m = new THREE.Mesh(g, this.mat); m.receiveShadow = true; m.castShadow = false; return m;
  }
  update(x: number, z: number, all = false) {
    this.water.position.x = x; this.water.position.z = z; const cx = Math.floor(x / CH), cz = Math.floor(z / CH), R = this.range, want = new Set<number>(); for (let a = -R; a <= R; a++) for (let b = -R; b <= R; b++) { if (Math.abs((cx + a) * CH) > HALF + CH || Math.abs((cz + b) * CH) > HALF + CH) continue; want.add(((cx + a + 64) << 8) | (cz + b + 64)); }
    for (const [k, m] of this.chunks) if (!want.has(k)) { if (m) { this.group.remove(m); m.geometry.dispose(); } this.chunks.delete(k); } this.queue = [...want].filter(k => !this.chunks.has(k)); const dk = (k: number) => Math.hypot((k >> 8) - 64 - cx, (k & 255) - 64 - cz); this.queue.sort((a, b) => dk(a) - dk(b)); for (const k of all ? this.queue : this.queue.slice(0, 1)) { const m = this.build(k); this.chunks.set(k, m as any); if (m) this.group.add(m); }
  }
  /** a floor changed: rebuild the chunks it touches */
  touch(x: number, z: number) { for (const [a, b] of [[-1, -1], [1, -1], [-1, 1], [1, 1]]) { const k = ((Math.floor((x + a) / CH) + 64) << 8) | (Math.floor((z + b) / CH) + 64), m = this.chunks.get(k); if (m) { this.group.remove(m); m.geometry.dispose(); const n = this.build(k); this.chunks.set(k, n as any); if (n) this.group.add(n); } } }
}
