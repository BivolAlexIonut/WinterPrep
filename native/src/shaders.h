/** Every surface in the valley. One tile set (brightness, white mask, normal) is shared by all models and picked per face;
 *  snow cover, aurora light, wind and the see-through cone toward the player are layered on top. Light works in world space. */
#pragma once
#include <string>
inline const char* const G_FRAME = R"(
const int LAMPS=6;
layout(std140) uniform Frame { mat4 uVP; mat4 uShadow; vec4 uEye; vec4 uFwd; vec4 uFocusV; vec4 uSunD; vec4 uSunL; vec4 uHemiS; vec4 uHemiG; vec4 uFogC; vec4 uWindV; vec4 uMisc; vec4 uRight; vec4 uUp; vec4 uLP[LAMPS]; vec4 uLC[LAMPS]; vec4 uPaint[24]; vec4 uMore; vec4 uMist; vec4 uLB[LAMPS]; };
#define uClip uMore.z
#define uTime uEye.w
#define uFocus uFocusV.xyz
#define uCut uFocusV.w
#define uSun uSunD.xyz
#define uSparkle uSunD.w
#define uSunC (uSunL.rgb*.5)
#define uNight uSunL.w
#define uSky (uHemiS.rgb*.42)
#define uSnow uHemiS.w
#define uGnd (uHemiG.rgb*.3)
#define uAurora uHemiG.w
#define uWindDir uWindV.xy
#define uWind uWindV.z
#define uGlow uWindV.w
#define uRim uMisc.x
#define uGrow uMisc.y
#define uTrackC uMisc.zw
)";
inline const char* const G_COMMON = R"(
uniform sampler2DArray uTex,uAlb,uMat; uniform sampler2DShadow uShadowMap; uniform sampler2D uShadowRaw; uniform samplerCube uEnv;
float h21(vec2 p){ vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
/** a lamp in a closed room stays in it: walls and ceiling hold the light */
float lampIn(int i,vec3 P){ vec4 b=uLB[i]; if(b.z<=b.x) return 1.; vec2 q=max(b.xy-P.xz,P.xz-b.zw); return 1.-smoothstep(.17,.30,max(max(q.x,q.y),P.y-uLP[i].y-1.40)); }
float tn(vec2 p){ return clamp((texture(uTex,vec3(p,0.)).r-.5)*3.4+.5,0.,1.); }
vec3 aurora(vec2 p,float t){ float a=tn(p*vec2(.0052,.0021)+vec2(t*.0011,t*.0005)); float b=tn(p*vec2(.013,.0035)+vec2(-t*.0018,.3)); float c=smoothstep(.40,.78,a*.62+b*.45); return mix(vec3(.05,.95,.48),vec3(.34,.30,.95),smoothstep(.52,.9,tn(p*.003+t*.0006)))*c; }
vec3 aur_(vec2 p){ return uAurora<.003?vec3(0.):aurora(p,uTime)*uAurora; }
#if SOFT
const vec2 PD[16]=vec2[16](vec2(-.942,-.399),vec2(.946,-.769),vec2(-.094,-.929),vec2(.345,.294),vec2(-.916,.458),vec2(-.815,-.879),vec2(-.383,.277),vec2(.975,.756),vec2(.443,-.975),vec2(.537,-.474),vec2(-.265,-.418),vec2(.792,.191),vec2(-.242,.997),vec2(-.814,.914),vec2(.200,.786),vec2(.143,-.141));
/** the further off what throws the shadow, the softer its edge */
float shade(vec3 P,vec3 N){ vec4 q=uShadow*vec4(P+N*.06,1.); vec3 c=q.xyz*.5+.5; if(any(greaterThan(abs(c.xy-.5),vec2(.49)))||c.z>1.) return 1.; c.z-=.0006; float an=6.2832*fract(52.9829*fract(dot(gl_FragCoord.xy,vec2(.06711,.00584)))); mat2 R=mat2(cos(an),sin(an),-sin(an),cos(an)); float zb=0.,nb=0.; for(int i=0;i<8;i++){ float z=texture(uShadowRaw,c.xy+R*PD[i*2]*.62*uMore.y).r; if(z<c.z){ zb+=z; nb+=1.; } } if(nb<.5) return 1.; float d=(c.z-zb/nb)*129.,r=clamp(d*.075,.022,.75); c.z-=r*.0022; float s=0.; for(int i=0;i<5;i++) s+=texture(uShadowMap,vec3(c.xy+R*PD[i]*r*uMore.y,c.z)); if(s<.01) return 0.; if(s>4.99) return 1.; for(int i=5;i<16;i++) s+=texture(uShadowMap,vec3(c.xy+R*PD[i]*r*uMore.y,c.z)); return s/16.; }
#else
float shade(vec3 P,vec3 N){ vec4 q=uShadow*vec4(P+N*.05,1.); vec3 c=q.xyz*.5+.5; if(any(greaterThan(abs(c.xy-.5),vec2(.498)))||c.z>1.) return 1.; c.z-=.0006; vec2 t=1./vec2(textureSize(uShadowMap,0)); float s=0.;
#if RICH
 for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++) s+=texture(uShadowMap,vec3(c.xy+vec2(i,j)*t*1.1,c.z)); return s/9.; }
#else
 s=texture(uShadowMap,vec3(c.xy+t*vec2(-.5,-.5),c.z))+texture(uShadowMap,vec3(c.xy+t*vec2(.5,-.5),c.z))+texture(uShadowMap,vec3(c.xy+t*vec2(-.5,.5),c.z))+texture(uShadowMap,vec3(c.xy+t*.5,c.z)); return s*.25; }
#endif
#endif
vec3 ggx(vec3 N,vec3 V,vec3 L,float a,vec3 F0){ vec3 H=normalize(V+L); float nl=max(dot(N,L),0.),nv=max(dot(N,V),0.),nh=max(dot(N,H),0.),vh=max(dot(V,H),0.),a2=a*a; vec3 F=F0+(1.-F0)*exp2((-5.55473*vh-6.98316)*vh); float gv=nl*sqrt(a2+(1.-a2)*nv*nv),gs=nv*sqrt(a2+(1.-a2)*nl*nl),v=.5/max(gv+gs,1e-6),d=nh*nh*(a2-1.)+1.; return F*(v*a2/(3.14159*d*d)); }
/** everything that reaches a surface: sun or moon, sky and surroundings, nearby fires. rough<0 means matt */
vec3 lightM(vec3 alb,vec3 N,vec3 V,vec3 P,float rough,float metal,float ao){ vec3 F0=mix(vec3(.04),alb,metal),kd=alb*(1.-metal),s=vec3(0.);
#if IBL
 vec3 d=textureLod(uEnv,N,5.).rgb*3.14159*ao; if(rough>0.){ float nv=clamp(dot(N,V),0.,1.); vec4 q=rough*vec4(-1.,-.0275,-.572,.022)+vec4(1.,.0425,1.04,-.04); float k=min(q.x*q.x,exp2(-9.28*nv))*q.x+q.y; vec2 ab=vec2(-1.04,1.04)*k+q.zw; s+=textureLod(uEnv,reflect(-V,N),rough*4.).rgb*(F0*ab.x+ab.y)*clamp(pow(nv+ao,exp2(-16.*rough-1.))-1.+ao,0.,1.); }
#else
 vec3 d=mix(uHemiG.rgb,uHemiS.rgb,.5*N.y+.5)*ao;
#endif
 float nl=dot(N,uSun); float a=max(rough*rough,.02); if(nl>0.&&uSunL.r+uSunL.b>.002){ vec3 e=uSunL.rgb*nl*shade(P,N); d+=e; if(rough>0.) s+=e*ggx(N,V,uSun,a,F0); }
 for(int i=0;i<LAMPS;i++){ if(uLP[i].w<=0.) break; vec3 l=uLP[i].xyz-P; float r=length(l); if(r>uLP[i].w) continue; l/=r; float k=dot(N,l); if(k<=0.) continue; float w=r/uLP[i].w; w=clamp(1.-w*w*w*w,0.,1.); w*=w*lampIn(i,P); vec3 e=uLC[i].rgb*k*pow(max(r,.85),-1.7)*w; d+=e; if(rough>0.) s+=e*ggx(N,V,l,a,F0); } return d*kd/3.14159+s; }
vec3 light(vec3 alb,vec3 N,vec3 V,vec3 P,float rough){ return lightM(alb,N,V,P,rough,0.,1.); }
float fogAt(vec3 P){ float z=dot(P-uEye.xyz,uFwd.xyz)*uFogC.w; return 1.-exp(-z*z); }
#if FOG
/** air one can see: thicker in hollows and over water, bright towards the sun, glowing round every lamp */
vec4 finish(vec3 c,vec3 P){ vec3 v=P-uEye.xyz; float L=length(v); v/=L; float f=fogAt(P); float lo=clamp(1.-(P.y-uMist.y)*.22,0.,1.),n=uMist.x>.02?tn(P.xz*.018+uTime*vec2(.004,.0025))*.7+tn(P.xz*.052-uTime*vec2(.006,.003))*.5:.6; float m=uMist.x*lo*lo*smoothstep(.25,1.1,n+.25)*(1.-exp(-L*.09)); float k=1.-(1.-f)*(1.-m); float g=max(dot(v,uSun),0.); vec3 air=uFogC.rgb*(1.+.25*lo)+uSunL.rgb*(.035*pow(g,3.)+.10*pow(g,14.)); c=mix(c,air,k);
 for(int i=0;i<LAMPS;i++){ if(uLP[i].w<=0.) break; vec3 q=uEye.xyz-uLP[i].xyz; float b=dot(v,q),h2=dot(q,q)-b*b,h=sqrt(max(h2,.0)+.16); float t=(atan((L+b)/h)-atan(b/h))/h*lampIn(i,P); c+=uLC[i].rgb*t*uMist.z*(1.+3.*uMist.x); } return vec4(c,1.-k); }
#else
vec4 finish(vec3 c,vec3 P){ float f=fogAt(P); return vec4(mix(c,uFogC.rgb,f),1.-f); }
#endif
)";
/** metres of snow, from a window of 128 m that follows the player; further out only the mean */
inline const char* const G_DEEP = R"(
uniform sampler2D uDeep; float deepAt(vec2 p){ vec2 d=abs(p-uFocusV.xz); float k=smoothstep(58.,62.,max(d.x,d.y)); float a=k<1.?textureLod(uDeep,p/128.,0.).r*3.:0.; return mix(a,uMore.x*.9,k); }
)";
/** stands still, many at once: three rows of a matrix, then snow, sway, flash and see-through, then two paints */
inline const char* const G_STILL_VS = R"(
layout(location=0) in vec3 pos; layout(location=1) in vec3 nor; layout(location=2) in vec4 col; layout(location=3) in vec2 uv; layout(location=4) in vec2 uv1; layout(location=7) in vec4 r0; layout(location=8) in vec4 r1; layout(location=9) in vec4 r2; layout(location=10) in vec4 iA; layout(location=11) in vec4 iP;
out vec3 vW,vN; out vec4 vC,vI; out vec2 vT,vP; out float vL,vM; out float gl_ClipDistance[1];
void main(){ vI=iA; vP=iP.xy; vM=1.-uv1.y; vT=uv; vL=floor(uv1.x*32.); vC=col; vec3 q=pos; vec3 ip=vec3(r0.w,r1.w,r2.w);
#if LEAFY
 { float k=max(0.,q.y),w=max(iA.y,.12); float g=sin(uTime*(1.1+uWind)+ip.x*.35+ip.z*.27)*.5+sin(uTime*2.7+ip.x)*.18+uWind*.9; q.xz+=uWindDir*g*k*k*.0042*w*(.25+uWind*1.6); float r=length(pos.xz); q+=vec3(.4,1.,.3)*sin(uTime*(2.2+uWind*3.)+pos.x*3.1+pos.z*2.3+ip.x)*r*(.006+uWind*.022)*min(w,1.); }
#else
 if(iA.y>0.){ float k=max(0.,q.y); float g=sin(uTime*(1.1+uWind)+ip.x*.35+ip.z*.27)*.5+sin(uTime*2.7+ip.x)*.18+uWind*.9; q.xz+=uWindDir*g*k*k*.0042*iA.y*(.25+uWind*1.6); }
#endif
 vec4 h=vec4(q,1.); vW=vec3(dot(r0,h),dot(r1,h),dot(r2,h)); if(iP.z>.5) vW.y+=max(0.,deepAt(ip.xz)*.97-.01); gl_ClipDistance[0]=uClip>.5?vW.y-.03:1.; mat3 m=mat3(r0.x,r1.x,r2.x,r0.y,r1.y,r2.y,r0.z,r1.z,r2.z); vN=normalize(m*(nor/vec3(dot(m[0],m[0]),dot(m[1],m[1]),dot(m[2],m[2])))); gl_Position=SPACE*vec4(vW,1.); })";
inline const char* const G_SKIN_VS = R"(
layout(location=0) in vec3 pos; layout(location=1) in vec3 nor; layout(location=2) in vec4 col; layout(location=3) in vec2 uv; layout(location=4) in vec2 uv1; layout(location=5) in ivec4 jo; layout(location=6) in vec4 we;
uniform mat4 uM; uniform mat4 uB[32]; uniform float uFurLen,uSee,uSnowy; uniform vec4 uTintC;
out vec3 vW,vN; out vec4 vC,vI; out vec2 vT,vP; out float vL,vM,vS; out float gl_ClipDistance[1];
void main(){ vI=vec4(uSnowy,0.,0.,uSee); vP=vec2(0.); vM=1.-uv1.y; vT=uv; vL=floor(uv1.x*32.); vC=vec4(col.rgb*uTintC.rgb,col.a); vec3 q=pos; vS=0.;
#if FUR
 { const float O[9]=float[9](0.,5.,1.,6.,2.,7.,3.,8.,4.); vS=(O[gl_InstanceID]+.5)/9.*.98; q+=(nor+vec3(0.,-.45,-.25)*vS)*uFurLen*.001*vS; }
#endif
 mat4 b=uB[jo.x]*we.x+uB[jo.y]*we.y+uB[jo.z]*we.z+uB[jo.w]*we.w; mat4 m=uM*b; vW=(m*vec4(q,1.)).xyz; gl_ClipDistance[0]=uClip>.5?vW.y-.03:1.; vN=normalize(mat3(m)*nor); gl_Position=SPACE*vec4(vW,1.); })";
inline const char* const G_CUT = R"(
void cut(){ if(vI.w>1.5){ vec2 q=mod(gl_FragCoord.xy,4.); if(mod(q.x*2.+q.y*3.+floor(q.y*.5),8.)<4.5) discard; return; } if(vI.w>.5&&uCut>.01){ vec3 a=uFocus+vec3(0.,.9,0.),d=uEye.xyz-a; float t=dot(vW-a,d)/dot(d,d); if(t>.018){ vec3 e=vW-a-d*t; float r=length(e),hd=clamp(uCut-1.,0.,1.); float k=vI.w<.9?1.-smoothstep(mix(.55,1.4,hd),mix(1.05,3.2,hd),mix(length(vec2(dot(e,uRight.xyz)*1.4,dot(e,uUp.xyz))),r,hd)):1.-smoothstep(1.4,3.2,r); float b=fract(52.9829*fract(dot(floor(gl_FragCoord.xy),vec2(.06711,.00584))))*.94+.06; if(k*min(uCut,1.)*.92>b) discard; } } }
)";
inline const char* const G_LIT_FS = R"(
in vec3 vN; in vec4 vC; in vec2 vT,vP; in float vL,vM; out vec4 o; uniform vec4 uDy1,uDy2; uniform float uPat;
float pat_(vec2 u,float k){ vec2 p=u*7.; vec2 f=fract(p)-.5; if(k<1.5) return step(.5,fract(p.y*.9)); if(k<2.5){ float a=step(.55,fract(p.x*.8)),b=step(.55,fract(p.y*.8)); return max(a*b,(a+b)*.42)+step(.94,fract(p.x*.8+.3))*.5+step(.94,fract(p.y*.8+.3))*.5; } if(k<3.5) return step(abs(fract(p.y*.8+abs(fract(p.x)-.5)*.8)-.5),.2); if(k<4.5) return step(abs(f.x)+abs(f.y),.36)*step(.13,abs(f.x)+abs(f.y)); if(k<5.5){ vec2 q=p*1.7; q.x+=step(1.,mod(q.y,2.))*.5; vec2 g=fract(q)-.5; return step(max(abs(g.x)*1.5,abs(g.y)),.2); } if(k<6.5){ vec2 a=abs(f); float d=max(a.x,a.y),e=min(a.x,a.y); return step(d,.43)*step(e*1.9,d)*step(.06,abs(d-e*1.4)); } float r=mod(floor(p.y*1.5),3.); vec2 g=vec2(fract(p.x*1.5)-.5,fract(p.y*1.5)-.5); return r<.5?step(abs(g.y+abs(g.x)*1.2-.3),.17):r<1.5?step(max(abs(g.x),abs(g.y)),.2):step(abs(g.x)+abs(g.y),.4); }
const float RO[20]=float[20](.8,.95,.85,.72,.8,.55,.86,.8,.34,.5,.95,.98,.92,1.,.8,.95,.55,.9,.98,.8); const float SP[20]=float[20](.0,.0,.03,.05,.0,.10,.03,.10,.75,.16,.0,.0,.0,.0,.0,.0,.10,.0,.0,.0);
/** how many tiles go on a metre */ const float SC[20]=float[20](1.,.9,1.,.8,1.,1.,.55,.45,1.,1.4,1.,1.,2.2,.8,.6,.8,1.,1.,1.,.55);
/** how much the weather has had its way with it: large soft patches of darker and paler */ const float WE[20]=float[20](.10,.35,.10,.38,.2,.24,.45,.45,.15,.12,.0,.0,.0,.4,.0,.35,.0,.2,.0,.45);
void main(){ cut(); vec3 c=vC.rgb; float glo=vC.a,sno=0.; int ly=clamp(int(vL+.5),0,19); vec3 at_=vec3(vT*SC[ly],float(ly)); vec4 al=texture(uAlb,at_); vec3 dt=al.rgb*al.rgb*4.; float br=dt.g*.5,wn_=tn(vW.xz*.31+vW.y*.13);

 { bool a_=vM>.53; float pi_=a_?vP.x:vM<.47?vP.y:0.; float l0=a_?(vM-.55)/.45:(vM-.05)/.4,sh=clamp(dot(vC.rgb,vec3(.3,.59,.11))/max(l0,.004),.12,1.2); if(pi_>.5) c=uPaint[int(pi_+.5)].rgb*sh;
   else if(uDy1.a+uDy2.a+uPat>.5&&(a_||vM<.47)){ vec4 dy=a_?uDy1:uDy2; if(dy.a>.5) c=dy.rgb*sh; if(a_&&uPat>.5&&ly!=10) c=mix(c,(uDy2.a>.5?uDy2.rgb:vec3(.80,.74,.62))*sh,clamp(pat_(vT,uPat),0.,1.)*.92); } }
 c*=mix(vec3(1.),dt,glo); if(ly==18) c=mix(c,vec3(.80,.76,.68),al.a*.9); c*=mix(1.,.55+wn_*.9,WE[ly]*glo); vec3 N=normalize(vN),V=normalize(uEye.xyz-vW); float up=N.y;
 if(vI.x>0.){ float n=wn_*.36+clamp(br-.5,-.5,.5)*.5; sno=smoothstep(.98-uSnow*.62,1.08-uSnow*.62,up+n)*min(vI.x,1.)*step(.02,uSnow); if(vI.x>1.5) sno=1.; c=mix(c,vec3(.80,.84,.90)*(.90+.18*wn_),sno); }
#if RICH
 { float sl=(ly==14?1.:sno)*smoothstep(.15,.5,up); if(sl>.02){ vec2 q=(texture(uMat,vec3(vW.xz*.33+vW.y*.2,20.)).rg*2.-1.)*.80; N=normalize(N+vec3(q.x,0.,q.y)*sl); } }
 { vec3 p1=dFdx(vW),p2=dFdy(vW); vec2 a1=dFdx(vT),a2=dFdy(vT); vec3 c2=cross(p2,N),c1=cross(N,p1); vec3 T=c2*a1.x+c1*a2.x,B=c2*a1.y+c1*a2.y; float mx=max(dot(T,T),dot(B,B)); if(mx>1e-14){ float k=inversesqrt(mx); vec2 nn=(texture(uMat,at_).rg*2.-1.)*(1.-sno*.8)*glo; N=normalize(N*sqrt(max(.05,1.-dot(nn,nn)))+T*k*nn.x+B*k*nn.y); } }
#endif
 vec3 gx=vec3(0.); if(vI.x<-.5){ float tl=-vI.x-1.,ht=max(0.,-vI.w); if(ly==8||ly==7||vC.a>.9&&ly==0){ if(tl>.5) c*=vec3(1.13,1.,.80); if(tl>1.5) c*=vec3(.74,.96,1.42); if(tl>2.5){ float w=sin(vT.y*120.+vT.x*40.+tn(vT*1.9)*8.+tn(vT*.7+.3)*13.); c*=mix(.55,1.5,smoothstep(-.35,.45,w)); } float st=smoothstep(.70,.93,tn(vT*2.6+vec2(uTime*.013,-uTime*.009))); if(tl>3.5) gx+=mix(vec3(.25,.75,1.35),vec3(1.4,.85,.25),step(4.5,tl))*st*st*(tl>4.5?1.5:.9)*glo; if(vI.y<-.5) c=mix(c,vec3(.93,.95,1.),vI.y<-1.5?.34:.18); }
  if(ht>0.){ c=mix(c,vec3(.10,.02,.01),ht*.8); gx+=mix(vec3(1.3,.10,.01),vec3(2.2,1.0,.25),ht)*ht*ht*2.2; } }
 c*=vC.a; c=mix(c,vec3(1.),clamp(vI.z,0.,1.)*.65); float pane=1.; if(ly==0&&vC.a>.4&&vC.a<.6&&abs(N.y)<.3){ float fr=tn(vT*2.3+vW.xz*.4)*.6+tn(vT*7.1)*.4; pane=.55+.75*smoothstep(.15,.85,fr); c=mix(c,vec3(.72,.78,.86),smoothstep(.62,.9,fr)*.7); }
 vec3 e=gx+vC.rgb*(1.-vC.a)*uGlow*pane+c*aur_(vW.xz)*max(0.,up)*.75;
#if RICH
 { float nv=clamp(dot(N,V),0.,1.); vec3 rw=reflect(-V,N); float sp=SP[ly]*(1.-sno);
#if !IBL
 e+=mix(uGnd,uSky,smoothstep(-.3,.55,rw.y))*mix(vec3(1.),c*2.4,step(.5,sp))*sp*(.35+.65*pow(1.-nv,3.))*glo;
#endif
 e+=(uSky+.05)*pow(1.-nv,3.5)*uRim*c*2.2+c*uSky*.16;
 }
#if ROUGHMAP
 float ro=mix(ly==18?.96:clamp(al.a,.08,1.),.78,sno);
#else
 float ro=mix(RO[ly],.8,sno);
#endif
 #if IBL||PBR
 float me=ly==8?.85*(1.-sno):0.; o=finish(lightM(mix(c,c*1.9+.03,me),N,V,vW,ro,me,mix(clamp(.45+br*1.1,0.,1.),1.,sno*.7))+e,vW);
 #else
 o=finish(light(c,N,V,vW,ro)+e,vW);
 #endif
#else
 o=finish(light(c,N,V,vW,-1.)+e,vW);
#endif
})";
inline const char* const G_LEAF_FS = R"(
in vec3 vN; in vec4 vC; in vec2 vT,vP; in float vL,vM; out vec4 o; uniform sampler2D uFol;
void main(){ cut(); vec4 m=texture(uFol,vT); vec2 dx=dFdx(vT)*vec2(2048.,1024.),dy=dFdy(vT)*vec2(2048.,1024.); float lod=.5*log2(max(dot(dx,dx),dot(dy,dy))+1e-6); m.a*=1.+max(0.,lod)*.30; float a=m.a*vC.a;
#if A2C
 a=smoothstep(.36,.36+fwidth(a),a); if(a<=0.) discard;
#else
 if(a<.36) discard; a=1.;
#endif
 vec3 c=vC.rgb*m.rgb,N=normalize(vN); float nf=clamp((texture(uTex,vec3(vW.xz*.55+vW.y*.31,13.)).r-.26)*2.3,0.,1.),n=nf,lum=dot(m.rgb,vec3(.33)); vec2 cell=fract(vT*vec2(4.,2.)); float mid=1.-abs(cell.x-.5)*2.; float sno=smoothstep(1.02-uSnow*.46,1.13-uSnow*.46,N.y*.78+n*.28+nf*.46+(vT.x<.5?(mid-.6)*.36:vT.x<.75?-.10:.34)-.12-lum*1.5+(vC.r-.7)*.24)*vI.x*step(.02,uSnow); float deepIn=clamp((vC.r-.2)*1.25,0.,1.); c*=(.62+.5*nf)*mix(vec3(1.),vec3(1.75,1.95,1.55),step(vT.y,1.)*smoothstep(.0,.06,m.g-max(m.r,m.b)*1.02+.012)); c=mix(c,vec3(.80,.845,.91)*(.58+.30*deepIn+.18*nf),sno*.95); c=mix(c,vec3(1.),clamp(vI.z,0.,1.)*.5);
 vec3 V=normalize(uEye.xyz-vW); vec3 e=c*(aur_(vW.xz)*max(0.,N.y)*.75+uSunC*pow(max(0.,dot(-V,uSun)),3.)*.35); o=vec4(finish(light(c,N,V,vW,-1.)+e,vW).rgb,a); })";
/** shell fur: the same skin drawn in thin layers, each keeping fewer, thinner strands */
inline const char* const G_FUR_FS = R"(
in vec3 vN; in vec4 vC; in vec2 vT,vP; in float vL,vM,vS; out vec4 o; uniform vec4 uDy1,uDy2; uniform float uFurA;
void main(){ cut(); vec3 c=vC.rgb; { vec2 q=vT*vec2(52.,40.); vec2 k=floor(q); float r=h21(k),d=length(fract(q)-.5); float len=.35+.65*r; if(vS>len||d>.62*(1.-vS/len)+.10) discard; if(vM>.53&&uDy1.a>.5||vM<.47&&uDy2.a>.5){ bool a_=vM>.53; float l0=a_?(vM-.55)/.45:(vM-.05)/.4; c=(a_?uDy1.rgb:uDy2.rgb)*clamp(dot(vC.rgb,vec3(.3,.59,.11))/max(l0,.004),.12,1.2); } c*=.58+vS*.85+(r-.5)*.24; }
 vec3 N=normalize(vN),V=normalize(uEye.xyz-vW); float nv=clamp(dot(N,V),0.,1.); vec3 e=(uSky+.05)*pow(1.-nv,3.)*uRim*c*2.4+c*aur_(vW.xz)*.4; o=vec4(finish(light(c,N,V,vW,-1.)+e,vW).rgb,uFurA); })";
inline const char* const G_DEPTH_FS = R"(
in vec2 vT; in vec4 vC;
#if LEAFY
uniform sampler2D uFol; void main(){ if(texture(uFol,vT).a<.36) discard; }
#else
void main(){}
#endif
)";
/** the ground carries the snow that lies on it; under floors (`k` 0) there is none */
inline const char* const G_LAND_VS = R"(
layout(location=0) in vec3 pos; layout(location=1) in vec3 nor; layout(location=2) in float k; uniform vec4 uAt; out vec3 vW,vN; out float vD; out float gl_ClipDistance[1]; void main(){ vW=pos; vD=deepAt(pos.xz)*k; vW.y+=max(0.,vD-.02); vN=nor; gl_ClipDistance[0]=uClip>.5?vW.y-.03:1.; gl_Position=uVP*vec4(vW,1.); })";
inline const char* const G_GROUND_VS = R"(
layout(location=0) in vec3 pos; layout(location=1) in vec3 nor; uniform vec4 uAt; out vec3 vW,vN; void main(){ vW=pos+uAt.xyz; vN=nor; gl_Position=uVP*vec4(vW,1.); })";
inline const char* const G_TRACK = R"(
in vec3 vW,vN; out vec4 o; uniform sampler2D uTracks,uCover,uCover2,uCover3,uIce;
float trk(vec2 p){ vec2 d=abs(p-uTrackC); float m=1.-smoothstep(29.,31.5,max(d.x,d.y)); return m<=0.?0.:textureLod(uTracks,p/64.,0.).r*m; }
float red_(vec2 p){ vec2 d=abs(p-uTrackC); float m=1.-smoothstep(29.,31.5,max(d.x,d.y)); return m<=0.?0.:textureLod(uTracks,p/64.,0.).g*m; }
)";
inline const char* const G_GROUND_FS = R"(
in float vD;
vec2 gx_,gy_; vec3 gC; vec2 gN; float gB,gK,gT;
/** one kind of ground: `w` how much of it there is, less what the snow asks. What stands highest in it comes out of the snow first */
void lay(int l,vec2 uv,float sc,float w,vec3 tint,float str){ float lim=w+gT; if(lim<=-.46||gK<.004) return; vec3 u=vec3(uv*sc,float(l)); vec4 t=textureGrad(uAlb,u,gx_*sc,gy_*sc); float k=smoothstep(0.,.075,lim+t.a*.46)*gK; if(k<.004) return; vec2 n=textureGrad(uMat,u,gx_*sc,gy_*sc).rg*2.-1.; float rim=1.-.45*k*(1.-k)*4.*(1.-t.a); gC=mix(gC,t.rgb*t.rgb*tint*rim,k); gN=mix(gN,n*str,k); gB=max(gB,k); }
void main(){ vec3 wn=normalize(vN); vec2 p=vW.xz; float slope=1.-wn.y; float cv=0.,pit=0.; { vec2 fd=abs(p-uFocusV.xz); if(max(fd.x,fd.y)<58.&&vD>.004){ float a=deepAt(p+vec2(.3,0.)),b=deepAt(p-vec2(.3,0.)),c=deepAt(p+vec2(0.,.3)),d=deepAt(p-vec2(0.,.3)); wn=normalize(wn+vec3(b-a,0.,d-c)*1.6); 
#if RICH
 float av=(deepAt(p+vec2(.8,.3))+deepAt(p-vec2(.8,.3))+deepAt(p+vec2(-.3,.8))+deepAt(p-vec2(-.3,.8)))*.25; pit=clamp((av-vD-.03)*1.15,0.,.62);
#endif
 } } 
 gx_=dFdx(p); gy_=dFdy(p); vec4 big=texture(uTex,vec3(p*.043,0.)); float nz=clamp((big.r-.5)*3.+.5,0.,1.),n3=tn(p*.17+.2),nf=tn(p.yx*.61+.4); float bare=0.,wet=0.;
 cv=smoothstep(.05,.17,vD+(nz-.5)*.05); float rock=smoothstep(.19,.31,slope+(nz-.5)*.12+(nf-.5)*.05)*(1.-smoothstep(.12,.45,vD)*.8); float t0=0.,edge=0.; vec2 g=vec2(0.); vec2 td=abs(p-uTrackC); if(max(td.x,td.y)<31.5){ t0=trk(p); float a=trk(p+vec2(.1,0.)),b=trk(p-vec2(.1,0.)),c=trk(p+vec2(0.,.1)),d=trk(p-vec2(0.,.1)); g=vec2(a-b,c-d); edge=clamp((a+b+c+d)*.25-t0,0.,1.); }
 vec4 cov=texture(uCover,(p+384.)/768.),gr=texture(uCover2,(p+384.)/768.),gs=texture(uCover3,(p+384.)/768.);
 // snow: soft where the trees shelter it, combed by the wind where it lies open
 float open_=clamp(1.-cov.r*1.4,0.,1.),crust=smoothstep(.40,.66,nz*.62+n3*.42)*open_*(1.-t0); vec2 q1=p*mat2(.848,.530,-.530,.848),bump=(texture(uMat,vec3(p*.037,20.)).rg*2.-1.)*.66; if(crust<.98) bump+=(textureGrad(uMat,vec3(p*.29,20.),gx_*.29,gy_*.29).rg*2.-1.)*(.62*(1.-crust)); if(crust>.02) bump+=((textureGrad(uMat,vec3(q1*.17+.31,21.),gx_*.17,gy_*.17).rg*2.-1.)*mat2(.848,-.530,.530,.848))*(.84*crust); bump*=1.-t0*.8;
 vec3 n2=normalize(wn+vec3(g.x,0.,g.y)*1.5*(1.-rock)+vec3(bump.x,0.,bump.y)*(1.-rock));
 vec3 white=mix(vec3(.848,.873,.905),vec3(.808,.846,.892),crust); vec3 snow=white*(.90+.07*nz+.05*nf); snow=mix(snow,vec3(.50,.60,.76),t0*.60); snow+=edge*.10;
 // what shows through where the wind, the trees or feet have thinned the snow
 gC=snow; gN=vec2(0.); gB=0.; gK=(1.-uSnow*.16)*(1.-cv); gT=nz*.24+n3*.34+nf*.20-.50;
 if(cov.r+cov.g+cov.b+cov.a>.02){
  if(cov.r>.02) lay(22,p,.42,cov.r*.56-.17,vec3(.78,.76,.70),1.2);
  if(cov.g>.02) lay(23,p,.40,cov.g*.60-.24,vec3(1.02,.86,.72),1.1);
  if(cov.b>.02) lay(24,p,.36,cov.b*.70-.22,vec3(.90,.95,1.05),1.3);
  float tr=cov.a<.49?smoothstep(.16,.40,cov.a+(n3-.5)*.10):0.; if(tr>.01){ gC=mix(gC,gC*vec3(.80,.84,.92),tr*.7*(1.-gB)); lay(25,p,.45,tr*.52-.30,vec3(1.5,1.4,1.3),1.1); } }
 // the many kinds of ground: mire, old pasture, river stones, bare rock, ash, birch leaves, heath of the high fell, warm earth
 if(gr.r+gr.g+gr.b+gr.a+gs.r+gs.g+gs.b+gs.a>.03){
  if(gs.g>.02) lay(30,p,.55,gs.g*.62-.16,vec3(1.),1.2);
  if(gr.g>.02) lay(26,p,.33,gr.g*.66-.13,vec3(.92,.90,.74),1.5);
  if(gs.b>.02) lay(23,p.yx,.34,gs.b*.66-.14,vec3(1.35,1.05,.75),1.1);
  if(gr.a>.02) lay(28,p,.21,gr.a*.86-.16,vec3(1.05,1.05,1.10),1.6);
  if(gr.b>.02) lay(27,p,.62,gr.b*.90-.08,vec3(.95),1.5);
  if(gr.r>.02){ lay(23,p,.38,gr.r*.72-.14,mix(vec3(1.25,.62,.45),vec3(.80,.95,.42),smoothstep(.4,.6,n3)),1.2); lay(25,p,.5,gr.r*.52-.36,vec3(.55,.48,.42),1.); }
  if(gs.r>.02) lay(29,p,.40,gs.r*.80-.08,vec3(1.),1.2);
  if(gs.a>.02){ lay(25,p,.5,gs.a*1.0-.2,vec3(.72,.66,.55),1.1); lay(23,p,.42,gs.a*.8-.32,vec3(.62,1.15,.42),1.1); wet=max(wet,smoothstep(.2,.6,gs.a)*.5); } }
 bare=gB; snow=gC; n2=normalize(mix(n2,normalize(wn+vec3(gN.x,0.,gN.y)*.9),bare));
 if(gr.r>.25){ float pu=smoothstep(.575,.60,tn(p*.115+3.7)+(nf-.5)*.05)*smoothstep(.25,.5,gr.r); if(pu>.01){ float ck=1.-smoothstep(.30,.40,texture(uTex,vec3(p*.14,7.)).r); vec3 ic=mix(vec3(.028,.055,.075),vec3(.30,.42,.50),ck*.55+smoothstep(.62,.8,n3)*.3); pu*=1.-cv; snow=mix(snow,ic,pu*(1.-uSnow*.3)); n2=normalize(mix(n2,vec3(0.,1.,0.),pu*.9)); wet=max(wet,pu); bare=max(bare,pu); } }
 { float glc=smoothstep(.55,.80,cov.a+(n3-.5)*.08); if(glc>.01){ float ck=1.-smoothstep(.30,.42,texture(uTex,vec3(p*.055,7.)).r); vec3 gi=mix(vec3(.45,.68,.84),vec3(.78,.89,.97),n3); gi=mix(gi,vec3(.16,.38,.58),ck*.8); snow=mix(snow,gi,glc*.9); bare*=1.-glc; } }
 float shore=smoothstep(.75,.05,vW.y+(nz-.3)*.4)*(1.-gr.b); snow=mix(snow,vec3(.60,.69,.78),shore*.5*(1.-bare));
 if(rock>.01){ vec2 aw=abs(wn.xz); float sx=smoothstep(.40,.60,aw.x/(aw.x+aw.y+1e-4)); vec2 off=vec2(0.,(nz-.5)*1.4),uz=vec2(p.y,vW.y),ux=vec2(p.x,vW.y),zx=dFdx(uz),zy=dFdy(uz),xx=dFdx(ux),xy=dFdy(ux); vec4 r1=vec4(0.),r2=vec4(0.); vec3 t3=vec3(0.);
  if(sx>.01){ vec3 u1=vec3((uz+off)*vec2(.13,.17),31.),u2=vec3((uz+off)*.42+.3,19.); r1+=sx*textureGrad(uAlb,u1,zx*.15,zy*.15); r2+=sx*textureGrad(uAlb,u2,zx*.42,zy*.42); vec2 n=(textureGrad(uMat,u1,zx*.15,zy*.15).rg*2.-1.)*1.3+(textureGrad(uMat,u2,zx*.42,zy*.42).rg*2.-1.)*.7; t3+=sx*vec3(0.,n.y,n.x); }
  if(sx<.99){ float k=1.-sx; vec3 u1=vec3((ux+off)*vec2(.13,.17)+.37,31.),u2=vec3((ux+off)*.42+.6,19.); r1+=k*textureGrad(uAlb,u1,xx*.15,xy*.15); r2+=k*textureGrad(uAlb,u2,xx*.42,xy*.42); vec2 n=(textureGrad(uMat,u1,xx*.15,xy*.15).rg*2.-1.)*1.3+(textureGrad(uMat,u2,xx*.42,xy*.42).rg*2.-1.)*.7; t3+=k*vec3(n.x,n.y,0.); }
  float lay_=tn(vec2(vW.y*.30+nz*.35,(p.x+p.y)*.012)); vec3 rk=r1.rgb*r1.rgb*(r2.rgb*r2.rgb*4.)*mix(vec3(.60,.64,.72),vec3(1.30,1.26,1.20),lay_*.65+nz*.35); vec3 n3_=normalize(wn+t3*.95); float led=smoothstep(.50,.62,wn.y*.62+n3_.y*.28+(nz-.5)*.30+(n3-.5)*.22+(r1.a-.5)*.16+uSnow*.05); rk=mix(rk,rk*vec3(1.05,1.12,.62),smoothstep(.62,.8,n3)*.35); rk=mix(rk,white,led); snow=mix(snow,rk,rock); n2=normalize(mix(n2,normalize(mix(n3_,wn,led*.75)),rock)); }
 { float bl=red_(p); if(bl>.02){ float q=smoothstep(.12,.5,bl*(1.+.3*(nf-.5))); snow=mix(snow,mix(vec3(.42,.016,.014),vec3(.115,.003,.004),smoothstep(.35,.9,bl)),q*.96); wet=max(wet,q*.35); } }
 vec3 v=normalize(uEye.xyz-vW),h=normalize(uSun+v); float gl=0.; if(uSparkle>.01){ vec2 cq=mod(floor(p*34.),vec2(613.,719.))+.5; if(h21(cq)>.9935) gl=pow(max(0.,dot(normalize(n2+(vec3(h21(cq+3.),h21(cq+5.),h21(cq+9.))-.5)*.9),h)),26.)*(1.-rock)*(1.-bare); } float sss=pow(1.-max(0.,dot(n2,uSun)),2.)*.10*(1.-bare);
 vec3 e=vec3(1.)*gl*uSparkle*1.2+vec3(.35,.55,.95)*sss*dot(uSunC,vec3(.33))*(1.-rock)+snow*aur_(p)*.85; e+=mix(uSky*.35,uSky,smoothstep(.2,.9,reflect(-v,n2).y))*wet*(.12+.8*pow(1.-max(0.,dot(n2,v)),4.)); 
#if ROUGHMAP
 float ro=mix(mix(.86,.52,smoothstep(.35,.85,crust)*.6*(1.-bare)),.27,wet);
#else
 float ro=mix(.82,.28,wet);
#endif
 float cr=(1.-clamp(t0*.35,0.,.4))*(1.-pit); snow=mix(snow,snow*vec3(.72,.84,1.05),pit); o=finish(lightM(snow,n2,v,vW,RICH==1?ro:-1.,0.,cr)+e,vW); })";
inline const char* const G_WATER_FS = R"(
uniform sampler2D uMirror; uniform vec4 uMir;
void main(){ vec2 p=vW.xz; vec3 v=normalize(uEye.xyz-vW); vec2 px=v.xz/max(.3,v.y); float n1=tn(p*.021),n2_=tn(p*.09); vec4 q=texture(uIce,(p+384.)/768.); float ice=q.r*3.-1.+q.g*2.*uGrow+(n2_-.5)*.12;
 vec3 deep=mix(vec3(.018,.055,.10),vec3(.04,.115,.17),tn(p*.05+uTime*.006)); float dp=q.b,fast=q.a; { vec2 rf=(texture(uTex,vec3(p*.16+uTime*vec2(.02,.013),14.)).ba-.5)*.5; vec4 bt=texture(uTex,vec3(p*.45+rf,6.)); vec3 bed=mix(vec3(.10,.115,.095),vec3(.27,.26,.20),bt.r)*(.6+.5*tn(p*.3+rf)); float cs=pow(1.-abs(texture(uTex,vec3(p*.13+uTime*vec2(.011,-.008)+rf,14.)).r-.5)*2.,9.); bed+=vec3(.16,.21,.19)*cs*uSunL.r*.25; deep=mix(bed,deep,smoothstep(.02,.55,dp)); } vec3 thin=vec3(.075,.19,.28),mid=vec3(.24,.44,.56),thick=vec3(.52,.69,.80);
 vec3 c=mix(thin,mid,smoothstep(.2,.8,ice)); c=mix(c,thick,smoothstep(.8,1.35,ice)); c*=.82+.36*tn(p*.034+px*.02);
 float a1=texture(uTex,vec3(p*.052,7.)).r,a2=texture(uTex,vec3((p-px*.35)*.047+.3,7.)).r,a3=texture(uTex,vec3(p*.19+.6,7.)).r; float k1=1.-smoothstep(.31,.40,a1),k2=1.-smoothstep(.32,.43,a2),k3=1.-smoothstep(.30,.38,a3);
 float bub=smoothstep(.74,.86,texture(uTex,vec3((p-px*.2)*.5,13.)).r+.18*tn(p*.06)); float dust=smoothstep(.56-min(.5,uMore.x*.75),.80-min(.5,uMore.x*.75),n1*.80+n2_*.35)*smoothstep(.7,1.1,ice);
 c=mix(c,vec3(.55,.75,.86),k2*.35*(1.-dust)); c=mix(c,vec3(.90,.96,1.),k1*.75*(1.-dust*.9)); c=mix(c,vec3(.82,.91,.97),k3*.32*(1.-dust)); c+=bub*.12*(1.-dust); vec3 sn=mix(vec3(.80,.865,.95),vec3(.92,.95,.99),n2_); c=mix(c,sn,dust*.92); c=mix(c,c*.72,trk(p)*dust);
 float open=1.-smoothstep(.10,.16,ice+(tn(p*.23)-.5)*.12); float rim=smoothstep(.02,.14,ice)*open; c=mix(c,mix(deep,vec3(.7,.84,.92),rim*.8),open); { float lap=.5+.5*sin(uTime*1.3+tn(p*.2)*14.),fm=smoothstep(.10+.05*lap,.02+.04*lap,dp)*smoothstep(.45,.62,texture(uTex,vec3(p*.5+uTime*.012,14.)).r+.12*lap); vec2 fl_=p*vec2(.22,.22)+uTime*vec2(.09,.05); float rs=smoothstep(.58,.74,texture(uTex,vec3(fl_,14.)).r*.6+tn(p*.19-uTime*vec2(.11,.07))*.5)*fast; c=mix(c,vec3(.86,.93,.98),clamp(fm*.75+rs*.8,0.,1.)*open); }
 vec2 w1=texture(uTex,vec3(p*.11+uTime*vec2(.012,.007),14.)).ba+texture(uTex,vec3(p*.17-uTime*vec2(.009,.013),14.)).ba-1.; vec2 rp=w1*((.75*(.30+uWind*1.5)+fast*1.1)*open+.05)+(texture(uTex,vec3(p*.6,14.)).ba*2.-1.)*.35*dust; vec3 n2=normalize(vec3(rp.x,1.,rp.y));
 float fr=pow(1.-max(0.,dot(n2,v)),4.); vec3 refl=mix(uSky*.55,uSky*1.25,smoothstep(.2,.9,reflect(-v,n2).y)); 
#if IBL
 refl=textureLod(uEnv,reflect(-v,n2),mix(1.2,.3,open)).rgb;
#endif
 float mk=0.; if(uMir.z>.5){ vec2 su=gl_FragCoord.xy*uMir.xy+n2.xz*vec2(.020,.030)*mix(.6,1.,open); vec4 mr=textureLod(uMirror,su,mix(2.2,.6,open)); mk=smoothstep(0.,.25,mr.a); refl=mix(refl,mr.rgb/max(mr.a,.25)*min(1.,mr.a*1.5),mk*.96); } float spc=pow(max(0.,dot(reflect(-uSun,n2),v)),mix(90.,260.,open))*(1.-dust); vec2 fl=mod(floor(p*18.),vec2(613.,719.))+.5; float gl=step(.985,fract(sin(dot(fl,vec2(12.98,78.23)))*43758.5))*dust*.25;
 vec3 e=refl*(.10+.75*fr+mk*.46+uMir.z*.10)*(1.-dust)+min(uSunC*spc*.5,vec3(.55))+vec3(1.)*gl*uSparkle*.25+(c*.6+.30*(1.-dust))*aur_(p+n2.xz*30.); o=finish(light(c,n2,v,vW,RICH==1?.5:-1.)+e,vW); })";
/** soft camera-facing dots: fire, smoke, chips, breath, sparks */
inline const char* const G_DOT_VS = R"(
layout(location=0) in vec4 at; layout(location=1) in vec4 col; out vec4 vC; out vec2 v; void main(){ v=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vC=col; gl_Position=uVP*vec4(at.xyz+(uRight.xyz*v.x+uUp.xyz*v.y)*at.w*.5,1.); })";
inline const char* const G_DOT_FS = R"(
in vec4 vC; in vec2 v; out vec4 o; uniform float uHard; float hh(vec2 p){ vec3 q=fract(vec3(p.xyx)*.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); } float vn(vec2 p){ vec2 i=floor(p),f=p-i; f=f*f*(3.-2.*f); return mix(mix(hh(i),hh(i+vec2(1.,0.)),f.x),mix(hh(i+vec2(0.,1.)),hh(i+1.),f.x),f.y); }
void main(){ float a=1.-smoothstep(uHard,1.,length(v)); if(a<.01) discard;
 if(uHard<.05){ vec2 q=v*1.3+floor(fract(vC.r*251.)*64.)*vec2(7.,3.)+40.; vec2 w=vec2(vn(q*1.4+3.),vn(q*1.4+17.))-.5; float r=length(v); a=(1.-smoothstep(.05,.95,length(v+w*1.5)))*(1.-r*r*r*r)*(.35+1.1*vn(q*2.6)); if(a<.01) discard; } // a wisp, not a ball
 o=vec4(vC.rgb,vC.a*a); })";
inline const char* const G_SNOW_VS = R"(
layout(location=0) in vec4 at; uniform vec4 uC,uOff; out float vA; out vec2 v; void main(){ v=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; float rnd=at.w; vec3 B=vec3(46.,22.,46.); vec3 p=at.xyz*B+uOff.xyz*(.7+rnd*.6); p.x+=sin(uTime*1.3+rnd*40.)*.4; p.z+=cos(uTime*1.1+rnd*70.)*.4; p=mod(p-uC.xyz,B)-B*vec3(.5,.12,.5)+uC.xyz; vA=step(rnd,uC.w)*(.55+.45*fract(rnd*17.)); if(vA<.01){ gl_Position=vec4(2.,2.,2.,1.); return; } gl_Position=uVP*vec4(p+(uRight.xyz*v.x+uUp.xyz*v.y)*(.045+.06*fract(rnd*31.))*.5,1.); })";
inline const char* const G_SNOW_FS = R"(
in float vA; in vec2 v; out vec4 o; uniform vec4 uTintC; void main(){ float a=1.-smoothstep(.3,1.,length(v)); if(a<.01) discard; o=vec4(uTintC.rgb,a*vA*.9*(1.-uTintC.a)); })";
/** billboard fire: a noise-eaten teardrop that always faces the camera */
inline const char* const G_FLAME_VS = R"(
layout(location=0) in vec4 pa; layout(location=1) in vec2 pb; out vec2 v; out float s; void main(){ vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1); v=c; s=pb.x; vec3 r=normalize(vec3(uRight.x,0.,uRight.z)); vec3 up=normalize(vec3(0.,1.,0.)+.55*uUp.xyz); vec3 p=pa.xyz+r*(c.x-.5)*pa.w*1.15+up*c.y*pa.w*pb.y; p.xz+=uWindDir*uWind*c.y*c.y*pa.w*.45; gl_Position=uVP*vec4(p,1.); })";
inline const char* const G_FLAME_FS = R"(
in vec2 v; in float s; out vec4 o; uniform sampler2DArray uTex; void main(){ float t=uTime*(1.+s*.2); vec2 p=v; float n=texture(uTex,vec3(p.x*.55+s,p.y*.42-t*.55,13.)).r+texture(uTex,vec3(p.x*.9-s,p.y*.7-t*.95,14.)).r-.75; p.x+=(texture(uTex,vec3(s,p.y*.3-t*.42,0.)).r-.5)*1.5*p.y; float x=(p.x-.5)*2.; float w=(1.-pow(p.y,1.25))*smoothstep(-.12,.24,p.y); float f=w-abs(x)*1.12+n*(.35+p.y*.95)-p.y*.16; float a=smoothstep(.02,.30,f); if(a<.01) discard; float h=clamp(f*1.55-p.y*.28,0.,1.); vec3 c=mix(vec3(.75,.10,.01),vec3(1.,.42,.05),smoothstep(.05,.42,h)); c=mix(c,vec3(1.,.80,.32),smoothstep(.38,.85,h)); o=vec4(c*(.9+h*.75)*a,a*.55); })";
/** plain coloured triangles: ropes, fishing lines, cracks, marks */
inline const char* const G_FLAT_VS = R"(
layout(location=0) in vec3 pos; layout(location=1) in vec4 col; out vec4 vC; void main(){ vC=col; gl_Position=uVP*vec4(pos,1.); })";
inline const char* const G_FLAT_FS = "in vec4 vC; out vec4 o; void main(){ o=vC; }";
inline const char* const G_GHOST_FS = R"(
in vec3 vW,vN; in vec4 vC,vI; in vec2 vT,vP; in float vL,vM; out vec4 o; uniform vec4 uTintC; uniform float uOk; uniform sampler2D uFol; void main(){ if(uTintC.a<0.&&texture(uFol,vT).a<.36) discard; vec3 N=normalize(vN),V=normalize(uEye.xyz-vW); o=vec4(light(vC.rgb*uTintC.rgb,N,V,vW,-1.)+(uOk>.5?vec3(.005,.039,.009):vec3(.051,.005,.002)),.62); })";
// ---------------------------------------------------------------- after the picture is drawn
inline const char* const G_FULL_VS =
    "out vec2 v; void main(){ v=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(v*2.-1.,0.,1.); }";
/** soft contact shadows from the depth alone */
inline const char* const G_AO_FS = R"(
in vec2 v; out vec4 o; uniform sampler2D uDepth; uniform vec4 uPr; uniform vec2 uPx;
float zz(vec2 u){ float d=texture(uDepth,u).r*2.-1.; return 2.*uPr.z*uPr.w/(uPr.w+uPr.z-d*(uPr.w-uPr.z)); }
vec3 at(vec2 u){ float z=zz(u); return vec3((u*2.-1.)*uPr.xy*z,-z); }
void main(){ vec2 c=(floor(v/uPx)+.5)*uPx; vec3 p=at(c); if(-p.z>uPr.w*.9){ o=vec4(1.); return; } vec3 l=p-at(c-vec2(uPx.x,0.)),r=at(c+vec2(uPx.x,0.))-p,d=p-at(c-vec2(0.,uPx.y)),u=at(c+vec2(0.,uPx.y))-p; vec3 dx=abs(l.z)<abs(r.z)?l:r,dy=abs(d.z)<abs(u.z)?d:u; vec3 n=normalize(cross(dx,dy)); const float R=.55; vec2 rad=R/(uPr.xy*-p.z)*.5; float an=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))*6.2832,occ=0.;
 for(int i=0;i<12;i++){ float k=(float(i)+.5)/12.,a=an+float(i)*2.39996; vec3 q=at(c+vec2(cos(a),sin(a))*rad*sqrt(k))-p; float dd=dot(q,q),c=dot(q,n)*inversesqrt(dd+1e-6); occ+=max(0.,c-.10)*clamp(1.-dd/(R*R*1.9),0.,1.); }
 o=vec4(pow(clamp(1.-occ/12.*2.1,0.,1.),1.35)); })";
inline const char* const G_AOBLUR_FS = R"(
in vec2 v; out vec4 o; uniform sampler2D uSrc,uDepth; uniform vec4 uPr; uniform vec2 uPx; float zz(vec2 u){ float d=texture(uDepth,u).r*2.-1.; return 2.*uPr.z*uPr.w/(uPr.w+uPr.z-d*(uPr.w-uPr.z)); }
void main(){ float z=zz(v),s=0.,w=0.; for(int i=-1;i<=2;i++) for(int j=-1;j<=2;j++){ vec2 u=v+(vec2(i,j)-.5)*uPx; float k=max(0.,1.-abs(zz(u)-z)*3.)+1e-3; s+=texture(uSrc,u).r*k; w+=k; } o=vec4(s/w); })";
inline const char* const G_BRIGHT_FS = R"(
in vec2 v; out vec4 o; uniform sampler2D uSrc; uniform vec2 uPx; void main(){ vec3 c=vec3(0.); for(int i=0;i<4;i++) c+=min(texture(uSrc,v+(vec2(i&1,i>>1)-.5)*uPx).rgb,vec3(12.)); c*=.25; float l=dot(c,vec3(.299,.587,.114)); o=vec4(c*smoothstep(.92,.93,l),1.); })";
inline const char* const G_BLUR_FS = R"(
in vec2 v; out vec4 o; uniform sampler2D uSrc; uniform vec2 uPx; void main(){ vec3 c=vec3(0.); float w=0.; for(int i=-4;i<=4;i++){ float k=exp(-float(i*i)*.11); c+=texture(uSrc,v+uPx*(float(i)*1.5)).rgb*k; w+=k; } o=vec4(c/w,1.); })";
inline const char* const G_FINAL_FS = R"(
in vec2 v; out vec4 o; uniform sampler2D uSrc,uAo,uB0,uB1,uB2,uB3,uB4; uniform vec4 uV,uTint; uniform float uT,uBloom,uAoK,uAces;
vec3 aces(vec3 c){ c=mat3(.59719,.07600,.02840,.35458,.90834,.13383,.04823,.01566,.83777)*c; vec3 a=c*(c+.0245786)-.000090537,b=c*(.983729*c+.4329510)+.238081; c=a/b; return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*c,0.,1.); }
float h(vec2 p){ return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453); }
vec3 tm(vec3 c){ float x=min(c.r,min(c.g,c.b)); float f=x<.08?x-6.25*x*x:.04; c-=f; float p=max(c.r,max(c.g,c.b)); if(p<.72) return c; float d=1.-.72; float n=1.-d*d/(p+d-.72); c*=n/p; float g=1.-1./(.15*(p-n)+1.); return mix(c,vec3(n),g); }
void main(){ vec4 s=texture(uSrc,v); vec3 c=s.rgb; if(uAoK>0.) c*=mix(1.,texture(uAo,v).r,uAoK*clamp(s.a,0.,1.)); if(uBloom>0.) c+=uBloom*(texture(uB0,v).rgb*.44+texture(uB1,v).rgb*.52+texture(uB2,v).rgb*.60+texture(uB3,v).rgb*.68+texture(uB4,v).rgb*.76);
 c*=uV.x; c=uAces>.5?aces(c*uTint.rgb*1.62):tm(c*uTint.rgb); float l=dot(c,vec3(.3,.59,.11)); c=mix(c,vec3(l)*vec3(.86,.97,1.12),uV.y); vec2 q=v-.5; float vg=1.-dot(q,q)*(.62+uV.z); c*=vg; c=pow(max(c,0.),vec3(1./2.2)); c=mix(c,c*c*(3.-2.*c),uAces>.5?.20:.22); c+=(h(v*900.+uT)-.5)*.016; c=mix(c,vec3(.72,.09,.07),uV.w*smoothstep(.12,.55,dot(q,q))); o=vec4(c,1.); })";

/** a thing by itself, developed on nothing: what is not covered stays clear */
inline const char* const G_STAND_FS = R"(
in vec2 v; out vec4 o; uniform sampler2D uSrc;
vec3 aces(vec3 c){ c=mat3(.59719,.07600,.02840,.35458,.90834,.13383,.04823,.01566,.83777)*c; vec3 a=c*(c+.0245786)-.000090537,b=c*(.983729*c+.4329510)+.238081; c=a/b; return clamp(mat3(1.60475,-.10208,-.00327,-.53108,1.10813,-.07276,-.07367,-.00605,1.07602)*c,0.,1.); }
void main(){ vec4 s=texture(uSrc,v); float a=clamp(s.a,0.,1.); vec3 c=max(s.rgb,0.)/max(a,.004); c=aces(c*1.9); c=pow(c,vec3(1./2.2)); c=mix(c,c*c*(3.-2.*c),.18); o=vec4(c,a); })";

// ---------------------------------------------------------------- the surroundings as a cube: sky, glow, northern lights, snow below
inline const char* const G_ENV_FS = R"(
in vec2 v; out vec4 o; uniform vec4 uFace; // face, roughness, irradiance
vec3 env(vec3 d){ float h=d.y; vec3 sky=uHemiS.rgb/(3.14159*.91),fc=uFogC.rgb/max(.05,dot(uFogC.rgb,vec3(.33)))*dot(sky,vec3(.33)); vec3 up=mix(mix(sky,fc,.55)*1.35,sky*.8,sqrt(max(h,0.))); vec2 a=normalize(d.xz+1e-5),s=normalize(uSun.xz+1e-5); up+=uSunL.rgb*(.09*pow(max(dot(a,s),0.),4.)*pow(1.-abs(h),6.)+.16*pow(max(dot(d,uSun),0.),40.)); if(h>.02) up+=aur_(d.xz/max(h,.16)*46.)*smoothstep(.02,.35,h)*.55; vec3 dn=uHemiG.rgb/3.14159*(1.05+.25*pow(1.-abs(h),4.)); return mix(dn,up,smoothstep(-.06,.05,h)); }
vec2 ham(int i,int n){ uint b=uint(i); b=(b<<16u)|(b>>16u); b=((b&0x55555555u)<<1u)|((b&0xAAAAAAAAu)>>1u); b=((b&0x33333333u)<<2u)|((b&0xCCCCCCCCu)>>2u); b=((b&0x0F0F0F0Fu)<<4u)|((b&0xF0F0F0F0u)>>4u); b=((b&0x00FF00FFu)<<8u)|((b&0xFF00FF00u)>>8u); return vec2((float(i)+.5)/float(n),float(b)*2.3283064365386963e-10); }
void main(){ vec2 c=v*2.-1.; int f=int(uFace.x+.5); vec3 N=normalize(f==0?vec3(1.,-c.y,-c.x):f==1?vec3(-1.,-c.y,c.x):f==2?vec3(c.x,1.,c.y):f==3?vec3(c.x,-1.,-c.y):f==4?vec3(c.x,-c.y,1.):vec3(-c.x,-c.y,-1.)); if(uFace.y<.02&&uFace.z<.5){ o=vec4(env(N),1.); return; }
 vec3 u=normalize(cross(abs(N.y)<.95?vec3(0.,1.,0.):vec3(1.,0.,0.),N)),w=cross(N,u); vec3 s=vec3(0.); float k=0.; int n=uFace.z>.5?64:32; float a=uFace.y*uFace.y; for(int i=0;i<n;i++){ vec2 q=ham(i,n); float ph=6.28318*q.x,ct=uFace.z>.5?sqrt(1.-q.y):sqrt((1.-q.y)/(1.+(a*a-1.)*q.y)),st=sqrt(max(0.,1.-ct*ct)); vec3 H=u*(cos(ph)*st)+w*(sin(ph)*st)+N*ct; if(uFace.z>.5){ s+=env(H); k+=1.; } else { vec3 L=reflect(-N,H); float nl=dot(N,L); if(nl>0.){ s+=env(L)*nl; k+=nl; } } } o=vec4(s/max(k,1e-3),1.); })";
// ---------------------------------------------------------------- snow, spindrift and embers that live on the graphics card
inline const char* const G_STORM_VS = R"(
layout(location=0) in vec4 p; layout(location=1) in vec4 v; out vec4 tP,tV; uniform vec4 uC,uW,uEm[6]; uniform sampler2DArray uTex; uniform sampler2D uHigh;
float h1(float n){ return fract(sin(n*127.1)*43758.5453); }
vec3 swirl(vec3 q,float t){ float a=texture(uTex,vec3(q.xz*.031+t*.013,0.)).r-.5,b=texture(uTex,vec3(q.zy*.037-t*.011+.4,0.)).r-.5,c=texture(uTex,vec3(q.xy*.029+t*.017+.7,14.)).r-.5; return vec3(a*4.+b*2.,c*1.6,b*4.-a*2.); }
void main(){ float s=v.w,dt=uC.w; vec3 q=p.xyz,w=v.xyz; float a=p.w; vec2 uv=(q.xz+384.5)/769.; float g=textureLod(uHigh,uv,0.).r; g=max(g,0.)+max(0.,deepAt(q.xz)-.02); float r1=h1(s*91.7+floor(uTime*3.)),r2=h1(s*17.3+floor(uTime*3.)*1.7),r3=h1(s*53.1+uTime);
 if(s<.74){ // flakes: fall, drift, land, rest, begin again
  if(a>0.){ vec3 to=vec3(uW.x,0.,uW.y)*(.75+.5*h1(s*7.))+vec3(0.,-(1.0+.9*h1(s*3.))*(1.+length(uW.xy)*.05),0.)+swirl(q,uTime)*(.55+length(uW.xy)*.2); w+=(to-w)*(1.-exp(-dt*3.2)); q+=w*dt; if(q.y<g){ q.y=g+.01; w=vec3(0.); a=0.; } } else a-=dt*.7;
  vec3 d=q-uC.xyz; if(a<-1.||d.y<-7.||d.y>21.){ q=uC.xyz+vec3((r1-.5)*46.,15.+5.*r3,(r2-.5)*46.); a=1.; w=vec3(uW.x,-1.5,uW.y); } if(abs(d.x)>23.){ q.x-=sign(d.x)*46.; a=1.; } if(abs(d.z)>23.){ q.z-=sign(d.z)*46.; a=1.; } }
 else if(s<.985){ // what the wind lifts off the ground
  a-=dt*(.45+.5*h1(s*5.)); vec3 to=vec3(uW.x,0.,uW.y)*(1.15+.5*h1(s*9.))+swirl(q*2.,uTime*2.)*vec3(.6,.5,.6)+vec3(0.,(g+.12+.5*h1(s*11.)-q.y)*1.6,0.); w+=(to-w)*(1.-exp(-dt*5.)); q+=w*dt; vec3 d=q-uC.xyz; if(a<=0.||max(abs(d.x),abs(d.z))>24.){ q=uC.xyz+vec3((r1-.5)*46.,0.,(r2-.5)*46.); float g2=textureLod(uHigh,(q.xz+384.5)/769.,0.).r; q.y=max(g2,0.)+max(0.,deepAt(q.xz)-.02)+.06; a=1.; w=vec3(uW.x,0.,uW.y); } }
 else { int i=int(h1(s*31.)*5.999); vec4 e=uEm[i]; a-=dt*(.35+.55*h1(s*13.)); w+=(vec3(uW.x*.35,1.5+1.2*h1(s*19.),uW.y*.35)+swirl(q*3.,uTime*3.)*1.1-w)*(1.-exp(-dt*2.6)); q+=w*dt; if(a<=0.){ q=e.xyz+vec3(r1-.5,r3*.3,r2-.5)*.5; w=vec3(0.,1.2,0.); a=e.w>0.?.35+.65*r1:0.; } if(e.w<=0.) a=0.; }
 tP=vec4(q,a); tV=vec4(w,s); gl_Position=vec4(2.,2.,2.,1.); })";
inline const char* const G_STORMDRAW_VS = R"(
layout(location=0) in vec4 p; layout(location=1) in vec4 v; uniform vec4 uC,uW,uTintC; out vec4 vC; out vec2 u; float h1(float n){ return fract(sin(n*127.1)*43758.5453); }
void main(){ u=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; float s=v.w,k=0.,z=.03,st=0.; vec3 c=vec3(0.); if(s<.74){ k=step(h1(s*77.),uC.w)*(p.w>0.?1.:max(0.,1.+p.w)); z=.028+.05*h1(s*23.); c=uTintC.rgb; st=.012; } else if(s<.985){ float a=p.w; k=uW.z*smoothstep(0.,.25,a)*smoothstep(1.,.7,a)*.34; z=.10+.22*h1(s*29.); c=uTintC.rgb; st=.055; } else { k=min(1.,p.w*1.5)*step(p.y,1e4); z=.013+.016*h1(s*37.); c=mix(vec3(2.6,.5,.05),vec3(4.,1.7,.4),p.w)*1.6; st=.03; }
 if(s<.985){ vec3 l=vec3(0.); for(int i=0;i<LAMPS;i++){ if(uLP[i].w<=0.) break; float r=distance(p.xyz,uLP[i].xyz); l+=uLC[i].rgb*.10/(1.+r*r*.5); } c+=l; k*=1.-uTintC.a; } if(k<.01){ gl_Position=vec4(2.,2.,2.,1.); return; }
 vec2 d=vec2(dot(v.xyz,uRight.xyz),dot(v.xyz,uUp.xyz)); float sp=length(d); d=sp>.01?d/sp:vec2(0.,1.); vec2 n=vec2(-d.y,d.x); vec2 q=n*u.x*z*.5+d*u.y*(z*.5+sp*st); vC=vec4(c,k); gl_Position=uVP*vec4(p.xyz+uRight.xyz*q.x+uUp.xyz*q.y,1.); })";
inline const char* const G_STORMDRAW_FS = R"(
in vec4 vC; in vec2 u; out vec4 o; void main(){ float a=1.-smoothstep(.25,1.,length(u)); if(a<.01) discard; o=vec4(vC.rgb,min(1.,vC.a)*a*.92); })";
