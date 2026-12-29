"""stage 3: the takes the game carries, from the moments that were chosen, and who recorded them"""
import sys; sys.path.insert(0,'work')
from bank import *; from pick import pick,ALL,R; import json
USED={} ; W='work/fsd/wav/'
MAN='work/used.json'
def cut(s,pre=0,post=0): return rd(W+s['id']+'.wav',max(0,s['a']-pre),s['b']+post)
def use(name,s,how=''): USED.setdefault(name,[]).append(s['id'])
def quiet(x): # what hisses under a recording, taken away between the partials: a gentle spectral gate from its own quietest tenth
    n=1024; h=256; w=np.hanning(n+1)[:n]; m=1+max(0,(len(x)-n+h-1)//h); 
    if m<8: return x
    p=np.pad(x,(n,n)); m=(len(p)-n)//h+1; F=np.stack([np.fft.rfft(p[i*h:i*h+n]*w) for i in range(m)]); A=np.abs(F); lo=np.percentile(A[A.sum(1)>0],8,0) if (A.sum(1)>0).sum()>4 else A.min(0); G=np.clip((A-1.1*lo)/(A+1e-9),.42,1); G=(G+np.roll(G,1,0)+np.roll(G,-1,0))/3; F*=G; y=np.zeros(len(p)); q=np.zeros(len(p))
    for i in range(m): y[i*h:i*h+n]+=np.fft.irfft(F[i],n)*w; q[i*h:i*h+n]+=w*w
    return (y/np.maximum(q,1e-3))[n:n+len(x)].astype('float32')
# name: (loudness, longest, high-pass, low-pass, own ideas)
SET=dict(st_snow=(-15,.6,80),st_deep=(-14,.8,60),st_ice=(-15,.5,80),st_wood=(-14,.5,50),st_grass=(-16,.6,90),st_gravel=(-15,.5,80),st_stone=(-15,.5,60),st_mud=(-15,.6,60),st_leaves=(-16,.6,90),st_wade=(-15,.8,60),swim=(-15,1.1,60),ski=(-17,1.0,90),creak=(-17,1.0,70),cloth=(-17,.7,110),gear=(-18,.6,120),craft=(-16,1.0,80),pick=(-17,.4,100),page=(-17,.7,110),basket=(-17,.6,100),paw=(-18,.35,60),slam=(-9,2.4,24),quake=(-11,3.4,22),thunder=(-9,3.4,24),rockfall=(-11,3.0,30),treefall=(-11,4.5,30),heavystep=(-11,1.0,24))
def plain(n,ban=(),per=None,k=None,semi=0,fn=None,clean=True,only=None):
    l=pick(n,ban,per) if only is None else only
    if k: l=l[:k]
    if not l: print('NOTHING for',n); return
    db,mx,f=(SET.get(n,(-13,None,40))+(None,))[:3]; mx=mx or ALL[n][6]*1.35; clear(n); i=0
    for s in l:
        x=cut(s); x=hp(x,f); x=quiet(x) if clean and s['snr']<27 else x; x=trim(x,-44,tail=mx); 
        if semi: x=pit(x,semi)
        if fn: x=fn(x)
        x=fade(x,o=min(.12,len(x)/SR*.35)); put(n,i,level(x,db)); i+=1; use(n,s)
def wide(s,secs,off): # one microphone, two ears: each hears another stretch of the same place
    x=rd(W+s['id']+'.wav'); n=len(x); a=int(s['a']*SR); need=int((secs+2)*SR); L=x[a:a+need]; 
    if len(L)<need: # too short: laid over itself till it is long enough
        o=x[int(s['a']*SR):int(s['b']*SR)]; f=min(int(1.2*SR),len(o)//4); y=o.copy()
        while len(y)<need+int(off*SR): t=np.linspace(0,np.pi/2,f); y=np.concatenate([y[:-f],y[-f:]*np.cos(t)+o[:f]*np.sin(t),o[f:]])
        L=y[:need]; r=y[int(off*SR):int(off*SR)+need]
    else: b=(a+int(off*SR)); r=x[b:b+need] if b+need<=n else np.roll(L,len(L)//2)
    m=min(len(L),len(r)); L,r=L[:m],r[:m]; g=np.sqrt((L**2).mean()/((r**2).mean()+1e-12)); r=r*np.clip(g,.5,2); return np.stack([L*.82+r*.28,r*.82+L*.28],1)
def bedof(n,k=1,L=-24,f=30,top=None,mixin=()):
    import pyloudnorm as pl; l=pick(n)
    if not l: return print('NOTHING for',n)
    secs=ALL[n][6]; y=None
    for j,s in enumerate(l[:k]): x=hp(wide(s,secs,3.1+j),f); x=x*10**((-24-pl.Meter(SR).integrated_loudness(x))/20); y=x if y is None else y[:min(len(y),len(x))]+x[:min(len(y),len(x))]*.7; use(n,s)
    if top: y=lp(y,top)
    # sudden loud moments would betray the loop
    e=np.sqrt(np.convolve((y**2).mean(1),np.ones(9600)/9600,'same')); g=np.minimum(1,(np.median(e)*2.6)/(e+1e-9)); y=y*np.convolve(g,np.ones(4800)/4800,'same')[:,None]
    s=min(secs,len(y)/SR-1.6); y=loop(y,s,1.5); y=y*10**((L-pl.Meter(SR).integrated_loudness(y))/20); m=np.abs(y).max(); y=y if m<.9 else np.tanh(y/.9)*.9; clear(n); put(n,0,y,.38); print(n,round(s,1),'s',[s['id'] for s in l[:k]])
def cent(x): S=np.abs(np.fft.rfft(x*np.hanning(len(x))))**2; f=np.fft.rfftfreq(len(x),1/SR); return float((S*f).sum()/(S.sum()+1e-12))
def throat(kind,srcs,ban=(),semi=0,fn=None,lo=45,top=None):
    """a creature from the voices of real ones: which moment is a growl, a cry of pain, a roar"""
    l=[]
    for q in srcs:
        n,sh=(q if isinstance(q,tuple) else (q,0))
        for s in pick(n,ban,4): x=trim(quiet(hp(cut(s),lo)),-40,tail=3.2); x=pit(x,semi+sh) if semi+sh else x; l.append((x,s))
    l=[(x,s) for x,s in l if len(x)>.12*SR]
    if not l: return print('NOTHING for throat',kind)
    d=lambda q:len(q[0])/SR; c=[(d(q),cent(q[0]),q) for q in l]; C=np.median([z[1] for z in c]); D=np.median([z[0] for z in c]); o={}
    o['roar']=sorted(c,key=lambda z:-(min(z[0],2.6)/D-abs(np.log(z[1]/C))*.5))[:3]; o['growl']=sorted(c,key=lambda z:z[1]/C-min(1.2,z[0]/D)*.5)[:3]; o['pain']=sorted(c,key=lambda z:-(z[1]/C)+max(0,z[0]-.7)*1.5)[:3]; o['attack']=sorted(c,key=lambda z:abs(z[0]-min(.8,D))*1.4+abs(np.log(z[1]/C)))[:3]; o['death']=sorted(c,key=lambda z:-(z[0]/D)+abs(z[1]/C-1))[1:3] or c[:1]
    for w,t in o.items():
        n=f'v_{kind}_{w}'; clear(n)
        for i,(_,_,(x,s)) in enumerate(t):
            y=x.copy()
            if w=='attack': y=y[:int(1.1*SR)]
            if w=='pain': y=pit(y,1.5)[:int(.8*SR)]
            if w=='death': m=len(y); r=np.cumsum(np.linspace(1,.72,int(m*1.18))); r=r[r<m-1]; y=np.interp(r,np.arange(m),y).astype('float32'); y*=np.linspace(1,.35,len(y))
            if fn: y=fn(y)
            if top: y=lp(y,top)
            put(n,i,level(fade(y,.003,min(.25,len(y)/SR*.35)),-12 if w in('roar','attack','pain','death') else -15)); use(n,s)
def double(semi,g=.8,delay=.012): return lambda x:mix((x,0,1),(pit(x,semi)[:int(len(x)*1.35)],delay,g))
def body(semi=-12,g=.9,drive=1.6): return lambda x:grit(mix((x,0,1),(lp(pit(x,semi),1800)[:int(len(x)*1.5)],.01,g)),drive)*.6
def misty(x): # breath of the dead: its own echo comes first
    r=x[::-1]; h=np.random.default_rng(3).normal(size=int(.9*SR))*np.exp(-np.arange(int(.9*SR))/SR*6); w=fftconvolve(r,h)[:len(x)+int(.5*SR)][::-1]; w=lp(w/np.abs(w).max(),3800).astype('float32'); return mix((w,0,.55),(x/np.abs(x).max(),.45,.8))
def save(): 
    o=json.load(open(MAN)) if os.path.exists(MAN) else {}; o.update({k:list(dict.fromkeys(v)) for k,v in USED.items()}); json.dump(o,open(MAN,'w'))
