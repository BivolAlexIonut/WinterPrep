/** One look for everything: vertex colours, glow from colour alpha, live snow cover,
 *  aurora light on upward faces, wind sway and a see-through cone toward the player. */
import * as THREE from 'three';
export const U = {
  uTime: { value: 0 }, uSnow: { value: .7 }, uWind: { value: .2 }, uAurora: { value: 0 }, uFocus: { value: new THREE.Vector3() }, uGlow: { value: 1 }, uCut: { value: 1 }, uNight: { value: 0 }, uWindDir: { value: new THREE.Vector2(1, 0) },
  uTracks: { value: null as THREE.Texture | null }, uTrackC: { value: new THREE.Vector2() }, uIce: { value: null as THREE.Texture | null }, uGrow: { value: 0 }, uSun: { value: new THREE.Vector3(0, 1, 0) }, uSparkle: { value: 1 },
};
export const NOISE = /* glsl */`
float h21(vec2 p){ vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
float vn(vec2 p){ vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f); return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y); }
vec3 aurora(vec2 p,float t){ float a=vn(p*vec2(.035,.012)+vec2(t*.05,t*.02)); float b=vn(p*vec2(.09,.02)+vec2(-t*.09,3.)); float c=smoothstep(.42,.86,a*.7+b*.45); return mix(vec3(.06,.95,.5),vec3(.30,.30,.95),smoothstep(.5,.95,vn(p*.02+t*.03)))*c; }`;
type Opt = { tree?: boolean; double?: boolean; tint?: boolean };
export function lit(opt: Opt = {}) {
  const m = new THREE.MeshLambertMaterial({ vertexColors: true, flatShading: true, side: opt.double ? THREE.DoubleSide : THREE.FrontSide });
  m.onBeforeCompile = s => {
    Object.assign(s.uniforms, U);
    s.vertexShader = s.vertexShader.replace('#include <common>', `#include <common>
      uniform float uTime,uWind; uniform vec2 uWindDir; varying vec3 vW; varying vec4 vI;
      #ifdef USE_INSTANCING
      attribute vec4 iA;
      #endif`).replace('#include <begin_vertex>', `#include <begin_vertex>
      vI=vec4(0.);
      #ifdef USE_INSTANCING
      vI=iA; if(iA.y>0.){ vec3 ip=instanceMatrix[3].xyz; float k=max(0.,transformed.y); float g=sin(uTime*(1.1+uWind)+ip.x*.35+ip.z*.27)*.5+sin(uTime*2.7+ip.x)*.18+uWind*.9; transformed.xz+=uWindDir*g*k*k*.0042*iA.y*(.25+uWind*1.6); }
      #endif`).replace('#include <project_vertex>', `#include <project_vertex>
      vec4 wp_=vec4(transformed,1.);
      #ifdef USE_INSTANCING
      wp_=instanceMatrix*wp_;
      #endif
      vW=(modelMatrix*wp_).xyz;`);
    s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>
      uniform float uTime,uSnow,uAurora,uGlow,uCut,uNight; uniform vec3 uFocus; varying vec3 vW; varying vec4 vI; ${NOISE}`)
      .replace('#include <clipping_planes_fragment>', `#include <clipping_planes_fragment>
      if(vI.w>.5&&uCut>.01){ vec3 a=uFocus+vec3(0.,.9,0.),d=cameraPosition-a; float t=dot(vW-a,d)/dot(d,d); if(t>.018){ float r=length(vW-a-d*t); float k=1.-smoothstep(1.5,3.1,r); vec2 q=mod(gl_FragCoord.xy,4.); float b=mod(q.x*2.+q.y*3.+floor(q.y*.5)*1.,8.)/8.+.06; if(k*uCut*.92>b) discard; } }`)
      .replace('#include <normal_fragment_maps>', `#include <normal_fragment_maps>
      vec3 wn_=inverseTransformDirection(normal,viewMatrix);
      float up_=wn_.y; if(vI.x>0.){ float n=vn(vW.xz*2.3+vW.y)*.34; float sn=smoothstep(.98-uSnow*.62,1.12-uSnow*.62,up_+n)*vI.x; diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.80,.87,.96),sn*step(.02,uSnow)); }
      #if defined(USE_COLOR_ALPHA)
      diffuseColor.rgb*=vColor.a;
      #endif
      diffuseColor.rgb=mix(diffuseColor.rgb,vec3(1.),clamp(vI.z,0.,1.)*.65);`)
      .replace('#include <emissivemap_fragment>', `#include <emissivemap_fragment>
      #if defined(USE_COLOR_ALPHA)
      totalEmissiveRadiance+=vColor.rgb*(1.-vColor.a)*uGlow;
      #endif
      totalEmissiveRadiance+=diffuseColor.rgb*aurora(vW.xz,uTime)*uAurora*max(0.,up_)*.75;`);
  };
  m.customProgramCacheKey = () => 'lit';
  return m;
}
/** clone per character so tint can differ while the program is shared */
export function tinted(hex: string) { const m = lit(); m.color = new THREE.Color('#' + hex); return m; }
