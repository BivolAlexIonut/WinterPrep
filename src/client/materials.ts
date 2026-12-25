/** Surface shading. Every model shares one tile set (brightness, white mask, normal) picked per
 *  face, so a whole scene is a few programs. Snow cover, aurora light, wind and the see-through
 *  cone toward the player are layered on top. */
import * as THREE from 'three'; import { PAINTS } from '../shared/data.ts'; import { DYES } from '../shared/heroes.ts';
export const U = {
  uTime: { value: 0 }, uSnow: { value: .7 }, uWind: { value: .2 }, uAurora: { value: 0 }, uFocus: { value: new THREE.Vector3() }, uGlow: { value: 1 }, uCut: { value: 1 }, uNight: { value: 0 }, uWindDir: { value: new THREE.Vector2(1, 0) },
  uTracks: { value: null as THREE.Texture | null }, uTrackC: { value: new THREE.Vector2() }, uIce: { value: null as THREE.Texture | null }, uCover: { value: null as any }, uGrow: { value: 0 }, uSun: { value: new THREE.Vector3(0, 1, 0) }, uSunC: { value: new THREE.Color() }, uSparkle: { value: 1 },
  uTex: { value: null as THREE.DataArrayTexture | null }, uFol: { value: null as THREE.Texture | null }, uSky: { value: new THREE.Color() }, uGnd: { value: new THREE.Color() }, uRim: { value: 0 },
  uPaint: { value: PAINTS.map(p => new THREE.Color('#' + (p[1] || 'ffffff'))) },
};
export const LAYER = { plain: 0, bark: 1, birch: 2, wood: 3, end: 4, paint: 5, stone: 6, cliff: 7, metal: 8, leather: 9, fur: 10, knit: 11, weave: 12, moss: 13, snow: 14, straw: 15, skin: 16, leaf: 17, selbu: 18 };
export const NOISE = /* glsl */`
float h21(vec2 p){ vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
float vn(vec2 p){ vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f); return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y); }`;
/** cheap smooth noise read from the plain tile: x value, zw slope */
export const TILE = /* glsl */`
uniform highp sampler2DArray uTex;
float tn(vec2 p){ return clamp((texture(uTex,vec3(p,0.)).r-.5)*3.4+.5,0.,1.); }
vec3 aurora(vec2 p,float t){ float a=tn(p*vec2(.0052,.0021)+vec2(t*.0011,t*.0005)); float b=tn(p*vec2(.013,.0035)+vec2(-t*.0018,.3)); float c=smoothstep(.40,.78,a*.62+b*.45); return mix(vec3(.05,.95,.48),vec3(.34,.30,.95),smoothstep(.52,.9,tn(p*.003+t*.0006)))*c; }`;
/** unpack the tile sheet into a mip-mapped array: r brightness, g white mask, ba normal */
export async function loadTiles(url: string, folUrl: string) {
  const img = async (u: string) => { const i = new Image(); i.src = u; await i.decode(); return i; }; const im = await img(url), N = 256, L = im.width / N, c = document.createElement('canvas'); c.width = im.width; c.height = im.height; const x = c.getContext('2d', { willReadFrequently: true })!; x.drawImage(im, 0, 0); const d = x.getImageData(0, 0, c.width, c.height).data, W = c.width, o = new Uint8Array(N * N * 4 * L);
  const STR = [1, 2.6, 1.3, 1.5, 1.6, 1.2, 1.6, 2.6, 1.0, 1.6, 2.4, 2.6, 2.0, 2.4, 2.4, 2.2, .5, 2.4, 2.6];
  for (let l = 0; l < L; l++) for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) { const at = (a: number, b: number, r: number) => d[((r * N + (N - 1 - ((b + N) % N))) * W + l * N + ((a + N) % N)) * 4], q = (l * N * N + j * N + i) * 4, gx = (at(i - 1, j, 1) - at(i + 1, j, 1)) / 255 * STR[l], gy = (at(i, j - 1, 1) - at(i, j + 1, 1)) / 255 * STR[l]; o[q] = at(i, j, 0); o[q + 1] = at(i, j, 2); o[q + 2] = Math.max(0, Math.min(255, 127.5 + gx * 127.5)); o[q + 3] = Math.max(0, Math.min(255, 127.5 + gy * 127.5)); }
  const t = new THREE.DataArrayTexture(o, N, N, L); t.format = THREE.RGBAFormat; t.wrapS = t.wrapT = THREE.RepeatWrapping; t.minFilter = THREE.LinearMipmapLinearFilter; t.magFilter = THREE.LinearFilter; t.generateMipmaps = true; t.anisotropy = 4; t.needsUpdate = true; U.uTex.value = t;
  const f = new THREE.Texture(await img(folUrl)); f.flipY = false; f.colorSpace = THREE.SRGBColorSpace; f.minFilter = THREE.LinearMipmapLinearFilter; f.anisotropy = 4; f.needsUpdate = true; U.uFol.value = f;
}
let RICH = true; export let MAT: THREE.Material, FOL: THREE.Material, FURMAT: THREE.Material | null = null; const tints = new Map<string, THREE.Material>();
export function initMaterials(rich: boolean) { RICH = rich; MAT = lit(); FOL = foliage(); FURMAT = rich ? fur('ffffff') : null; tints.clear(); dyed.clear(); }
export const tinted = (h: string) => { let m: any = tints.get(h); if (!m) { m = lit(); m.color = new THREE.Color('#' + h); tints.set(h, m); } return m as THREE.Material; };
export const furTint = (h: string) => { let m: any = tints.get('f' + h); if (!m) { m = fur(h); tints.set('f' + h, m); } return m as THREE.Material; };
/** a garment in its wearer's colours: main, trim, pattern (indexes into DYES and PATTERNS) */
const dyed = new Map<string, THREE.Material>(); type DU = { uDy1: { value: THREE.Vector4 }; uDy2: { value: THREE.Vector4 }; uPat: { value: number } };
const dv = (h: string) => { if (!h) return new THREE.Vector4(1, 1, 1, 0); const c = new THREE.Color('#' + h); return new THREE.Vector4(c.r, c.g, c.b, 1); }, plainDye = (): DU => ({ uDy1: { value: dv('') }, uDy2: { value: dv('') }, uPat: { value: 0 } });
export function dye(main: string, trim: string, pat: number, furry = false) { const k = `${main}|${trim}|${pat}|${furry}`; let m = dyed.get(k); if (!m) dyed.set(k, m = furry ? fur('ffffff', { uDy1: { value: dv(main) }, uDy2: { value: dv(trim) }, uPat: { value: 0 } }) : lit({ uDy1: { value: dv(main) }, uDy2: { value: dv(trim) }, uPat: { value: pat } })); return m; }
export const dyeHex = (i: number) => DYES[i]?.[1] || '';
const DYE = /* glsl */`uniform vec4 uDy1,uDy2; uniform float uPat;
float pat_(vec2 u,float k){ vec2 p=u*7.; vec2 f=fract(p)-.5; if(k<1.5) return step(.5,fract(p.y*.9)); if(k<2.5){ float a=step(.55,fract(p.x*.8)),b=step(.55,fract(p.y*.8)); return max(a*b,(a+b)*.42)+step(.94,fract(p.x*.8+.3))*.5+step(.94,fract(p.y*.8+.3))*.5; } if(k<3.5) return step(abs(fract(p.y*.8+abs(fract(p.x)-.5)*.8)-.5),.2); if(k<4.5) return step(abs(f.x)+abs(f.y),.36)*step(.13,abs(f.x)+abs(f.y)); if(k<5.5){ vec2 q=p*1.7; q.x+=step(1.,mod(q.y,2.))*.5; vec2 g=fract(q)-.5; return step(max(abs(g.x)*1.5,abs(g.y)),.2); } if(k<6.5){ vec2 a=abs(f); float d=max(a.x,a.y),e=min(a.x,a.y); return step(d,.43)*step(e*1.9,d)*step(.06,abs(d-e*1.4)); } float r=mod(floor(p.y*1.5),3.); vec2 g=vec2(fract(p.x*1.5)-.5,fract(p.y*1.5)-.5); return r<.5?step(abs(g.y+abs(g.x)*1.2-.3),.17):r<1.5?step(max(abs(g.x),abs(g.y)),.2):step(abs(g.x)+abs(g.y),.4); }`;
const VPARS = 'uniform float uTime,uWind; uniform vec2 uWindDir; varying vec3 vW; varying vec4 vI; varying vec2 vT; varying float vL;\n#ifdef USE_INSTANCING\nattribute vec4 iA;\n#endif\nattribute vec2 uv1;';
const WORLD = '#include <project_vertex>\nvec4 wp_=vec4(transformed,1.);\n#ifdef USE_INSTANCING\nwp_=instanceMatrix*wp_;\n#endif\nvW=(modelMatrix*wp_).xyz;';
const CUT = `#include <clipping_planes_fragment>
      if(vI.w>.5&&uCut>.01){ vec3 a=uFocus+vec3(0.,.9,0.),d=cameraPosition-a; float t=dot(vW-a,d)/dot(d,d); if(t>.018){ float r=length(vW-a-d*t); float k=1.-smoothstep(1.4,3.2,r); vec2 q=mod(gl_FragCoord.xy,4.); float b=mod(q.x*2.+q.y*3.+floor(q.y*.5),8.)/8.+.06; if(k*uCut*.92>b) discard; } }`;
export function lit(du: DU = plainDye()) {
  const o = { vertexColors: true }; const m: any = RICH ? new THREE.MeshStandardMaterial({ ...o, roughness: 1, metalness: 0 }) : new THREE.MeshLambertMaterial(o);
  m.onBeforeCompile = (s: any) => {
    Object.assign(s.uniforms, U, du); s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\n' + VPARS + '\nvarying vec2 vP; varying float vM;\n#ifdef USE_INSTANCING\nattribute vec2 iP;\n#endif').replace('#include <begin_vertex>', `#include <begin_vertex>
      vI=vec4(0.); vP=vec2(0.); vM=1.-uv1.y; vT=uv; vL=floor(uv1.x*32.);
      #ifdef USE_INSTANCING
      vP=iP; vI=iA; if(iA.y>0.){ vec3 ip=instanceMatrix[3].xyz; float k=max(0.,transformed.y); float g=sin(uTime*(1.1+uWind)+ip.x*.35+ip.z*.27)*.5+sin(uTime*2.7+ip.x)*.18+uWind*.9; transformed.xz+=uWindDir*g*k*k*.0042*iA.y*(.25+uWind*1.6); }
      #endif`).replace('#include <project_vertex>', WORLD);
    s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>
      uniform float uTime,uSnow,uAurora,uGlow,uCut,uRim; uniform vec3 uFocus,uSky,uGnd; varying vec3 vW; varying vec4 vI; varying vec2 vT; varying float vL; varying vec2 vP; varying float vM; uniform vec3 uPaint[${PAINTS.length}]; ${TILE} ${DYE}
      const float RO[20]=float[20](.8,.95,.85,.72,.8,.55,.86,.8,.34,.5,.95,.98,.92,1.,.8,.95,.55,.9,.98,.8); const float SP[20]=float[20](.0,.0,.03,.05,.0,.10,.03,.10,.75,.16,.0,.0,.0,.0,.0,.0,.10,.0,.0,.0); float sno_=0.; vec3 aur_(vec2 p){ return uAurora<.003?vec3(0.):aurora(p,uTime)*uAurora; }`)
      .replace('#include <clipping_planes_fragment>', CUT)
      .replace('#include <color_fragment>', `#include <color_fragment>
      vec4 tx_=texture(uTex,vec3(vT,vL)); float glo_=1.;
      { bool a_=vM>.53; float pi_=a_?vP.x:vM<.47?vP.y:0.; if(pi_>.5){ float l0=a_?(vM-.55)/.45:(vM-.05)/.4; diffuseColor.rgb=uPaint[int(pi_+.5)]*clamp(dot(vColor.rgb,vec3(.3,.59,.11))/max(l0,.004),.12,1.2); }
        else if(uDy1.a+uDy2.a+uPat>.5&&(a_||vM<.47)){ float l0=a_?(vM-.55)/.45:(vM-.05)/.4,sh=clamp(dot(vColor.rgb,vec3(.3,.59,.11))/max(l0,.004),.12,1.2); vec4 dy=a_?uDy1:uDy2; if(dy.a>.5) diffuseColor.rgb=dy.rgb*sh; if(a_&&uPat>.5&&int(vL+.5)!=10) diffuseColor.rgb=mix(diffuseColor.rgb,(uDy2.a>.5?uDy2.rgb:vec3(.80,.74,.62))*sh,clamp(pat_(vT,uPat),0.,1.)*.92); } }
      #if defined(USE_COLOR_ALPHA)
      glo_=vColor.a;
      #endif
      diffuseColor.rgb*=mix(1.,tx_.r*2.,glo_); diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.80,.76,.68),tx_.g*.9);`)
      .replace('#include <normal_fragment_maps>', `#include <normal_fragment_maps>
      vec3 wn_=inverseTransformDirection(normal,viewMatrix); float up_=wn_.y;
      if(vI.x>0.){ float n=tn(vW.xz*.31+vW.y*.13)*.36+(tx_.r-.5)*.5; sno_=smoothstep(.98-uSnow*.62,1.10-uSnow*.62,up_+n)*vI.x*step(.02,uSnow); diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.89,.93,.985)*(.86+tx_.r*.28),sno_); }
      ${RICH ? `{ vec3 p1=dFdx(-vViewPosition),p2=dFdy(-vViewPosition); vec2 a1=dFdx(vT),a2=dFdy(vT); vec3 c2=cross(p2,normal),c1=cross(normal,p1); vec3 T=c2*a1.x+c1*a2.x,B=c2*a1.y+c1*a2.y; float iv=dot(T,T),jv=dot(B,B),mx=max(iv,jv); if(mx>1e-14){ float k=inversesqrt(mx); vec2 nn=(tx_.ba*2.-1.)*(1.-sno_*.8)*glo_; normal=normalize(normal*sqrt(max(.05,1.-dot(nn,nn)))+T*k*nn.x+B*k*nn.y); } }` : ''}
      #if defined(USE_COLOR_ALPHA)
      diffuseColor.rgb*=vColor.a;
      #endif
      diffuseColor.rgb=mix(diffuseColor.rgb,vec3(1.),clamp(vI.z,0.,1.)*.65);`)
      .replace('#include <roughnessmap_fragment>', 'float roughnessFactor=mix(RO[int(vL+.5)],.85,0.);')
      .replace('#include <emissivemap_fragment>', `#include <emissivemap_fragment>
      #if defined(USE_COLOR_ALPHA)
      totalEmissiveRadiance+=vColor.rgb*(1.-vColor.a)*uGlow;
      #endif
      totalEmissiveRadiance+=diffuseColor.rgb*aur_(vW.xz)*max(0.,up_)*.75;
      ${RICH ? `{ vec3 v_=normalize(vViewPosition); float nv=clamp(dot(normal,v_),0.,1.); vec3 rw=inverseTransformDirection(reflect(-v_,normal),viewMatrix); float sp=SP[int(vL+.5)]*(1.-sno_); totalEmissiveRadiance+=mix(uGnd,uSky,smoothstep(-.3,.55,rw.y))*mix(vec3(1.),diffuseColor.rgb*2.4,step(.5,sp))*sp*(.35+.65*pow(1.-nv,3.))*glo_;
      #ifndef USE_INSTANCING
      totalEmissiveRadiance+=(uSky+.05)*pow(1.-nv,3.5)*uRim*diffuseColor.rgb*2.2; totalEmissiveRadiance+=diffuseColor.rgb*uSky*.16;
      #endif
      }` : ''}`);
  }; m.customProgramCacheKey = () => 'lit' + RICH; return m as THREE.Material;
}
/** needles, twigs, leaves and grass: alpha cards with soft outward normals */
function foliage() {
  const m = new THREE.MeshLambertMaterial({ vertexColors: true, map: U.uFol.value, alphaTest: .36, side: THREE.DoubleSide, alphaToCoverage: RICH });
  m.onBeforeCompile = s => { Object.assign(s.uniforms, U); s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\n' + VPARS).replace('#include <begin_vertex>', `#include <begin_vertex>
      vI=vec4(0.); vT=uv; vL=0.;
      #ifdef USE_INSTANCING
      vI=iA; { vec3 ip=instanceMatrix[3].xyz; float k=max(0.,transformed.y),w=max(iA.y,.12); float g=sin(uTime*(1.1+uWind)+ip.x*.35+ip.z*.27)*.5+sin(uTime*2.7+ip.x)*.18+uWind*.9; transformed.xz+=uWindDir*g*k*k*.0042*w*(.25+uWind*1.6); float r=length(position.xz); transformed+=vec3(.4,1.,.3)*sin(uTime*(2.2+uWind*3.)+position.x*3.1+position.z*2.3+ip.x)*r*(.006+uWind*.022)*min(w,1.); }
      #endif`).replace('#include <project_vertex>', WORLD);
    s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>\nuniform float uTime,uSnow,uAurora,uCut; uniform vec3 uFocus,uSun,uSunC; varying vec3 vW; varying vec4 vI; varying vec2 vT; varying float vL; ${TILE} vec3 aur_(vec2 p){ return uAurora<.003?vec3(0.):aurora(p,uTime)*uAurora; }`).replace('#include <clipping_planes_fragment>', CUT)
      .replace('#include <map_fragment>', `vec4 mp_=texture2D(map,vMapUv); vec2 dx_=dFdx(vMapUv)*vec2(2048.,1024.),dy_=dFdy(vMapUv)*vec2(2048.,1024.); float lod_=.5*log2(max(dot(dx_,dx_),dot(dy_,dy_))+1e-6); mp_.a*=1.+max(0.,lod_)*.30; diffuseColor*=mp_;`)
      .replace('#include <normal_fragment_maps>', `#include <normal_fragment_maps>
      normal=normalize(vNormal); vec3 wn_=inverseTransformDirection(normal,viewMatrix); float n=tn(vW.xz*.42+vW.y*.21); float lum=dot(mp_.rgb,vec3(.33)); float sno_=smoothstep(1.04-uSnow*.46,1.20-uSnow*.46,wn_.y*.70+n*.66-lum*.5+(vColor.r-.7)*.35)*vI.x*step(.02,uSnow); diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.80,.87,.96)*(.72+.28*vColor.r),sno_*.94); diffuseColor.rgb=mix(diffuseColor.rgb,vec3(1.),clamp(vI.z,0.,1.)*.5);`)
      .replace('#include <emissivemap_fragment>', `#include <emissivemap_fragment>\ntotalEmissiveRadiance+=diffuseColor.rgb*(aur_(vW.xz)*max(0.,wn_.y)*.75+uSunC*pow(max(0.,dot(normalize(vW-cameraPosition),uSun)),3.)*.35);`); };
  m.customProgramCacheKey = () => 'fol' + RICH; return m;
}
/** shell fur: the same skin drawn in thin layers, each keeping fewer, thinner strands */
function fur(hex: string, du: DU = plainDye()) {
  const m = new THREE.MeshLambertMaterial({ vertexColors: true, color: new THREE.Color('#' + hex) });
  m.onBeforeCompile = s => { Object.assign(s.uniforms, U, du); s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nattribute float sh; attribute vec2 uv1; varying float vM; varying float vS; varying vec2 vT; varying vec3 vW; uniform vec2 uWindDir; uniform float uWind,uTime;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvM=1.-uv1.y; vS=fract(sh); float ln_=floor(sh)*.001; vT=uv; transformed+=(objectNormal+vec3(0.,-.45,-.25)*vS)*ln_*vS;').replace('#include <project_vertex>', '#include <project_vertex>\nvW=(modelMatrix*vec4(transformed,1.)).xyz;');
    s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>\nuniform float uAurora,uTime,uRim; uniform vec3 uSky; varying float vM; uniform vec4 uDy1,uDy2; varying float vS; varying vec2 vT; varying vec3 vW; ${NOISE} ${TILE} vec3 aur_(vec2 p){ return uAurora<.003?vec3(0.):aurora(p,uTime)*uAurora; }`).replace('#include <color_fragment>', `#include <color_fragment>\n{ vec2 q=vT*vec2(52.,40.); vec2 c=floor(q); float r=h21(c),d=length(fract(q)-.5); float len=.35+.65*r; if(vS>len||d>.62*(1.-vS/len)+.10) discard; if(vM>.53&&uDy1.a>.5||vM<.47&&uDy2.a>.5){ bool a_=vM>.53; float l0=a_?(vM-.55)/.45:(vM-.05)/.4; diffuseColor.rgb=(a_?uDy1.rgb:uDy2.rgb)*clamp(dot(vColor.rgb,vec3(.3,.59,.11))/max(l0,.004),.12,1.2); } diffuseColor.rgb*=.58+vS*.85+(r-.5)*.24; }`).replace('#include <emissivemap_fragment>', '#include <emissivemap_fragment>\n{ float nv=clamp(dot(normal,normalize(vViewPosition)),0.,1.); totalEmissiveRadiance+=(uSky+.05)*pow(1.-nv,3.)*uRim*diffuseColor.rgb*2.4+diffuseColor.rgb*aur_(vW.xz)*.4; }'); };
  m.customProgramCacheKey = () => 'fur'; return m;
}
