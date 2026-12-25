import * as THREE from 'three';
import { HALF, GRID, World } from '../shared/world.ts';
import { WorldState, ck, cellOf } from '../shared/state.ts';
import { clamp, noise } from '../shared/util.ts';
import { TILE, U } from './materials.ts';

const TR = 1024, TW = 64, TX = TR / TW; // track texture: 1024 px over 64 m, wrapped around the player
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
  group = new THREE.Group(); private chunks = new Map<number, THREE.Mesh>(); mat: THREE.Material; water: THREE.Mesh; private queue: number[] = [];
  private res: number;
  constructor(private w: World, private st: WorldState, rich: boolean, private range = 2, fine = rich) {
    this.res = fine ? .5 : 1;
    const N = 256, d = new Uint8Array(N * N * 4); for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) { const x = (i + .5) / N * HALF * 2 - HALF, z = (j + .5) / N * HALF * 2 - HALF, a = w.ice(x, z, 0), b = w.ice(x, z, 10); const q = (j * N + i) * 4; d[q] = clamp((a + 1) / 3) * 255; d[q + 1] = clamp((b - a) / 2) * 255; d[q + 3] = 255; }
    const t = new THREE.DataTexture(d, N, N, THREE.RGBAFormat); t.magFilter = t.minFilter = THREE.LinearFilter; t.needsUpdate = true; U.uIce.value = t;
    { const c = w.cover, t2 = new THREE.DataTexture(c || new Uint8Array(4), c ? 384 : 1, c ? 384 : 1, THREE.RGBAFormat); t2.magFilter = t2.minFilter = THREE.LinearFilter; t2.needsUpdate = true; (U.uCover.value as THREE.Texture | null)?.dispose(); U.uCover.value = t2; }
    const M: any = rich ? THREE.MeshStandardMaterial : THREE.MeshLambertMaterial, vp = (q: any) => { Object.assign(q.uniforms, U); q.vertexShader = q.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vW;').replace('#include <project_vertex>', '#include <project_vertex>\nvW=(modelMatrix*vec4(transformed,1.)).xyz;'); };
    const TRK = `float trk(vec2 p){ vec2 d=abs(p-uTrackC); float m=1.-smoothstep(29.,31.5,max(d.x,d.y)); return m<=0.?0.:textureLod(uTracks,p/64.,0.).r*m; }`;
    this.mat = new M({ color: 0xffffff }); if (rich) (this.mat as any).roughness = .82;
    this.mat.onBeforeCompile = q => { vp(q);
      q.fragmentShader = q.fragmentShader.replace('#include <common>', `#include <common>\nuniform float uTime,uAurora,uSnow,uNight,uSparkle; uniform sampler2D uTracks,uCover; uniform vec2 uTrackC; uniform vec3 uSun,uSunC,uSky; varying vec3 vW; ${TILE} ${TRK} vec3 aur_(vec2 p){ return uAurora<.003?vec3(0.):aurora(p,uTime)*uAurora; }
        float hh(vec2 p){ vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }`)
        .replace('#include <normal_fragment_maps>', `#include <normal_fragment_maps>
        vec3 wn_=inverseTransformDirection(normal,viewMatrix); vec2 p=vW.xz; float slope=1.-wn_.y; vec4 s1=texture(uTex,vec3(p*.21,14.)),s2=texture(uTex,vec3(p*.73+.37,14.)),big=texture(uTex,vec3(p*.043,0.)); float nz=clamp((big.r-.5)*3.+.5,0.,1.);
        float rock=smoothstep(.19,.31,slope+(nz-.5)*.12); float t0=0.,edge=0.; vec2 g=vec2(0.); vec2 td_=abs(p-uTrackC); if(max(td_.x,td_.y)<31.5){ t0=trk(p); float a=trk(p+vec2(.1,0.)),b=trk(p-vec2(.1,0.)),c=trk(p+vec2(0.,.1)),d=trk(p-vec2(0.,.1)); g=vec2(a-b,c-d); edge=clamp((a+b+c+d)*.25-t0,0.,1.); }
        vec2 drift=(texture(uTex,vec3(vec2(p.x*.05+p.y*.02,p.y*.16-p.x*.05),14.)).ba*2.-1.)*1.5; vec2 bump=((s1.ba*2.-1.)*.55+(s2.ba*2.-1.)*.4+drift*.55)*(1.-t0*.8);
        vec3 n2=normalize(wn_+vec3(g.x,0.,g.y)*1.5*(1.-rock)+vec3(bump.x,0.,bump.y)*.85*(1.-rock));
        vec3 snow=mix(vec3(.79,.855,.945),vec3(.915,.945,.99),clamp(nz*.6+(s1.r-.42)*2.2,0.,1.)); snow=mix(snow,vec3(.52,.63,.82),t0*.62); snow+=edge*.10; 
        // what shows through where the wind, the trees or feet have thinned the snow
        vec4 cov=texture2D(uCover,(p+${HALF}.)/${HALF * 2}.); float bare=0.; if(cov.r+cov.g+cov.b+cov.a>.02){
          float n3=clamp((texture(uTex,vec3(p*.17+.2,0.)).r-.5)*3.2+.5,0.,1.),n4=clamp((texture(uTex,vec3(p.yx*.61+.4,0.)).r-.5)*3.2+.5,0.,1.),fin=clamp((s2.r-.42)*2.6+.5,0.,1.),th=nz*.26+n3*.38+n4*.24+fin*.12; vec3 gc=vec3(0.); vec2 gn=vec2(0.);
          float fo=smoothstep(.0,.075,cov.r*.50+th-.90),he=smoothstep(.0,.065,cov.g*.56+th-.96),sc=smoothstep(.0,.065,cov.b*.66+th-.93);
          if(fo>.01){ vec4 m=texture(uTex,vec3(p*.62,13.)); gc=mix(vec3(.050,.040,.026),vec3(.135,.125,.060),m.r*m.r*1.6)*(.7+n4*.6); gn=(m.ba*2.-1.)*1.3; bare=fo; }
          if(he>.01){ vec4 m=texture(uTex,vec3(p*.5+.3,13.)); gc=mix(gc,mix(vec3(.105,.045,.038),vec3(.27,.155,.075),n4*.7+m.r*.3)*(.35+m.r*1.2),he); gn=mix(gn,(m.ba*2.-1.)*1.3,he); bare=max(bare,he); }
          if(sc>.01){ vec4 m=texture(uTex,vec3(p*.34,6.)),m2=texture(uTex,vec3(p*1.25,6.)); gc=mix(gc,mix(vec3(.10,.11,.135),vec3(.30,.31,.34),m.r*.6+m2.r*.4)*(.45+m2.r*1.1),sc); gn=mix(gn,(m.ba*2.-1.)*1.2+(m2.ba*2.-1.)*.9,sc); bare=max(bare,sc); }
          bare*=1.-smoothstep(.62,.9,s1.r*.55+fin*.55)*.55;
          bare*=1.-uSnow*.18; snow=mix(snow,gc,bare); n2=normalize(mix(n2,normalize(wn_+vec3(gn.x,0.,gn.y)*.7),bare));
          float tr=cov.a<.49?smoothstep(.16,.40,cov.a+(th-.5)*.10):0.,glc_=smoothstep(.55,.80,cov.a+(th-.5)*.08); if(tr>.01){ vec3 pk=mix(vec3(.60,.68,.80),vec3(.21,.165,.125),smoothstep(.50,.62,n4*.42+n3*.34+fin*.24)); snow=mix(snow,pk,tr*.80); n2=normalize(mix(n2,wn_,tr*.4)); }
          if(glc_>.01){ float ck_=1.-smoothstep(.30,.42,texture(uTex,vec3(p*.055,7.)).r); vec3 gi=mix(vec3(.45,.68,.84),vec3(.78,.89,.97),n3); gi=mix(gi,vec3(.16,.38,.58),ck_*.8); snow=mix(snow,gi,glc_*.9); bare*=1.-glc_; }
        }
        float shore=smoothstep(.75,.05,vW.y+(nz-.3)*.4); snow=mix(snow,vec3(.60,.69,.78),shore*.5);
        if(rock>.01){ vec2 ru=abs(wn_.x)>abs(wn_.z)?vec2(p.y,vW.y):vec2(p.x,vW.y); vec4 r1=texture(uTex,vec3(ru*vec2(.085,.13)+big.rg*.05,7.)),r2=texture(uTex,vec3(ru*.42,6.)); float lay=tn(vec2(vW.y*.30+nz*.35,(p.x+p.y)*.012)),lay2=tn(vec2(vW.y*1.15+nz*.5,(p.x-p.y)*.03+.5)); vec3 rk=mix(vec3(.115,.125,.155),vec3(.35,.36,.39),clamp(lay*.55+lay2*.30+(r1.r-.42)*.9,0.,1.)); rk=mix(rk,rk*vec3(1.16,1.0,.82),smoothstep(.45,.8,nz)*.6)*(.55+r2.r*.9)*mix(1.,.55,smoothstep(.36,.22,r1.r)); vec2 rn=(r1.ba*2.-1.)*.8+(r2.ba*2.-1.)*.75+vec2(0.,(lay2-.5)*.9); vec3 tn_=abs(wn_.x)>abs(wn_.z)?vec3(0.,rn.y,rn.x):vec3(rn.x,rn.y,0.); vec3 n3=normalize(wn_+tn_*.8); float led=smoothstep(.50,.72,n3.y+(r1.r-.4)*.8); rk=mix(rk,snow,led); snow=mix(snow,rk,rock); n2=normalize(mix(n2,n3,rock)); }
        diffuseColor.rgb=snow; normal=normalize((viewMatrix*vec4(n2,0.)).xyz);
        vec3 v_=normalize(cameraPosition-vW),h_=normalize(uSun+v_); float gl=0.; if(uSparkle>.01){ vec2 cq=mod(floor(p*34.),vec2(613.,719.))+.5; if(hh(cq)>.9935) gl=pow(max(0.,dot(normalize(n2+(vec3(hh(cq+3.),hh(cq+5.),hh(cq+9.))-.5)*.9),h_)),26.)*(1.-rock)*(1.-bare); } float sss=pow(1.-max(0.,dot(n2,uSun)),2.)*.10*(1.-bare);`)
        .replace('#include <emissivemap_fragment>', `#include <emissivemap_fragment>\ntotalEmissiveRadiance+=vec3(1.)*gl*uSparkle*1.2+vec3(.35,.55,.95)*sss*dot(uSunC,vec3(.33))*(1.-rock); totalEmissiveRadiance+=diffuseColor.rgb*aur_(p)*.85;`); };
    const wm = new M({ color: 0xffffff }); if (rich) { wm.roughness = .5; (wm as any).envMapIntensity = .5; }
    wm.onBeforeCompile = (q: any) => { vp(q);
      q.fragmentShader = q.fragmentShader.replace('#include <common>', `#include <common>\nuniform float uTime,uAurora,uGrow,uNight,uSparkle; uniform sampler2D uTracks,uIce; uniform vec2 uTrackC; uniform vec3 uSun,uSunC,uSky; varying vec3 vW; ${TILE} ${TRK} vec3 aur_(vec2 p){ return uAurora<.003?vec3(0.):aurora(p,uTime)*uAurora; }
        float cl(vec2 p,float s){ return 1.-smoothstep(.0,.42,texture(uTex,vec3(p*s,7.)).r-.02); } float rgh_=.3;`)
        .replace('#include <roughnessmap_fragment>', 'float roughnessFactor=roughness;')
        .replace('#include <normal_fragment_maps>', `#include <normal_fragment_maps>
        vec2 p=vW.xz; vec3 v_=normalize(cameraPosition-vW); vec2 px=v_.xz/max(.3,v_.y); float n1=tn(p*.021),n2_=tn(p*.09); vec4 q=texture2D(uIce,(p+${HALF}.)/${HALF * 2}.); float ice=q.r*3.-1.+q.g*2.*uGrow+(n2_-.5)*.12;
        vec3 deep=mix(vec3(.018,.055,.10),vec3(.04,.115,.17),tn(p*.05+uTime*.006)); vec3 thin=vec3(.075,.19,.28),mid=vec3(.24,.44,.56),thick=vec3(.52,.69,.80);
        vec3 c=mix(thin,mid,smoothstep(.2,.8,ice)); c=mix(c,thick,smoothstep(.8,1.35,ice)); c*=.82+.36*tn(p*.034+px*.02);
        float a1=texture(uTex,vec3(p*.052,7.)).r,a2=texture(uTex,vec3((p-px*.35)*.047+.3,7.)).r,a3=texture(uTex,vec3(p*.19+.6,7.)).r; float k1=1.-smoothstep(.31,.40,a1),k2=1.-smoothstep(.32,.43,a2),k3=1.-smoothstep(.30,.38,a3);
        float bub=smoothstep(.74,.86,texture(uTex,vec3((p-px*.2)*.5,13.)).r+.18*tn(p*.06)); float dust=smoothstep(.56,.80,n1*.80+n2_*.35)*smoothstep(.7,1.1,ice);
        c=mix(c,vec3(.55,.75,.86),k2*.35*(1.-dust)); c=mix(c,vec3(.90,.96,1.),k1*.75*(1.-dust*.9)); c=mix(c,vec3(.82,.91,.97),k3*.32*(1.-dust)); c+=bub*.12*(1.-dust); vec3 sn=mix(vec3(.80,.865,.95),vec3(.92,.95,.99),n2_); c=mix(c,sn,dust*.92); c=mix(c,c*.72,trk(p)*dust);
        float open=1.-smoothstep(.10,.16,ice+(tn(p*.23)-.5)*.12); float rim=smoothstep(.02,.14,ice)*open; c=mix(c,mix(deep,vec3(.7,.84,.92),rim*.8),open);
        vec2 w1=texture(uTex,vec3(p*.11+uTime*vec2(.012,.007),14.)).ba+texture(uTex,vec3(p*.17-uTime*vec2(.009,.013),14.)).ba-1.; vec2 rp=w1*(.75*open+.05)+(texture(uTex,vec3(p*.6,14.)).ba*2.-1.)*.35*dust; vec3 n2=normalize(vec3(rp.x,1.,rp.y)); normal=normalize((viewMatrix*vec4(n2,0.)).xyz);
        diffuseColor.rgb=c; float fr=pow(1.-max(0.,dot(n2,v_)),4.); vec3 refl=mix(uSky*.55,uSky*1.25,smoothstep(.2,.9,reflect(-v_,n2).y)); float spc=pow(max(0.,dot(reflect(-uSun,n2),v_)),mix(90.,260.,open))*(1.-dust); vec2 fl=mod(floor(p*18.),vec2(613.,719.))+.5; float gl=step(.985,fract(sin(dot(fl,vec2(12.98,78.23)))*43758.5))*dust*.25;`)
        .replace('#include <emissivemap_fragment>', '#include <emissivemap_fragment>\ntotalEmissiveRadiance+=refl*(.10+.75*fr)*(1.-dust)+min(uSunC*spc*.5,vec3(.55))+vec3(1.)*gl*uSparkle*.25; totalEmissiveRadiance+=(c*.6+.30*(1.-dust))*aur_(p+n2.xz*30.);'); };
    this.water = new THREE.Mesh(new THREE.PlaneGeometry(260, 260, 1, 1).rotateX(-Math.PI / 2), wm); this.water.receiveShadow = true; this.water.position.y = 0; this.group.add(this.water);
  }
  private build(k: number) {
    const cx = (k >> 8) - 64, cz = (k & 255) - 64, x0 = cx * CH, z0 = cz * CH, R = this.res, m0 = CH / R, n = m0 + 1, pos = new Float32Array(n * n * 3), nor = new Float32Array(n * n * 3), w = this.w, st = this.st, idx: number[] = []; let any = false, floors = false;
    for (const f of st.floors.values()) if (f.x > x0 - 2 && f.x < x0 + CH + 2 && f.z > z0 - 2 && f.z < z0 + CH + 2) { floors = true; break; }
    // gentle wind-blown drifts, visual only and small enough that feet stay on the snow
    const H = (x: number, z: number) => { const h = w.height(x, z); return h > .5 ? h + (noise(x * .55, z * .55, 5) + .5 * noise(x * 1.3, z * 1.3, 6) - 1.35) * .045 : h; };
    for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) { const x = x0 + i * R, z = z0 + j * R, q = (j * n + i) * 3; let y = H(x, z); if (floors) for (const [a, b] of [[-.3, -.3], [.3, -.3], [-.3, .3], [.3, .3]]) { const f = st.floors.get(ck(cellOf(x + a), cellOf(z + b))); if (f && y > f.y - .06) y = f.y - .06; } if (y > -.4) any = true; pos[q] = x; pos[q + 1] = y; pos[q + 2] = z; const e = .7, nx = H(x - e, z) - H(x + e, z), nz = H(x, z - e) - H(x, z + e), l = Math.hypot(nx, 2 * e, nz); nor[q] = nx / l; nor[q + 1] = 2 * e / l; nor[q + 2] = nz / l; }
    if (!any) return null; for (let j = 0; j < m0; j++) for (let i = 0; i < m0; i++) { const a = j * n + i; if ((i + j) & 1) idx.push(a, a + n, a + 1, a + 1, a + n, a + n + 1); else idx.push(a, a + n, a + n + 1, a, a + n + 1, a + 1); }
    const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(pos, 3)); g.setAttribute('normal', new THREE.BufferAttribute(nor, 3)); g.setIndex(idx); g.computeBoundingSphere(); const m = new THREE.Mesh(g, this.mat); m.receiveShadow = true; m.castShadow = false; return m;
  }
  update(x: number, z: number, all = false) {
    this.water.position.x = x; this.water.position.z = z; const cx = Math.floor(x / CH), cz = Math.floor(z / CH), R = this.range, want = new Set<number>(); for (let a = -R; a <= R; a++) for (let b = -R; b <= R; b++) { if (Math.abs((cx + a) * CH) > HALF + CH || Math.abs((cz + b) * CH) > HALF + CH) continue; want.add(((cx + a + 64) << 8) | (cz + b + 64)); }
    for (const [k, m] of this.chunks) if (!want.has(k)) { if (m) { this.group.remove(m); m.geometry.dispose(); } this.chunks.delete(k); } this.queue = [...want].filter(k => !this.chunks.has(k)); const dk = (k: number) => Math.hypot((k >> 8) - 64 - cx, (k & 255) - 64 - cz); this.queue.sort((a, b) => dk(a) - dk(b)); for (const k of all ? this.queue : this.queue.slice(0, 1)) { const m = this.build(k); this.chunks.set(k, m as any); if (m) this.group.add(m); }
  }
  /** a floor changed: rebuild the chunks it touches */
  touch(x: number, z: number) { for (const [a, b] of [[-1, -1], [1, -1], [-1, 1], [1, 1]]) { const k = ((Math.floor((x + a) / CH) + 64) << 8) | (Math.floor((z + b) / CH) + 64), m = this.chunks.get(k); if (m) { this.group.remove(m); m.geometry.dispose(); const n = this.build(k); this.chunks.set(k, n as any); if (n) this.group.add(n); } } }
}
