"""The band: plays scores with recorded instruments, sits them in a hall."""
import sys; sys.path.insert(0,"work"); from concurrent.futures import ProcessPoolExecutor
from t0 import T
from inst import *
from collections import Counter
from scipy.signal import butter,sosfilt,fftconvolve
_I={}
def inst(k):
    if k in _I: return _I[k]
    if k in('throat','karg'): # voices held on one note
        x,r=sf.read('work/fsd/wav/'+('19519' if k=='throat' else '220058')+'.wav',dtype='float32'); x=soxr.resample(x,r,SR); a,b,f=((2.5,14.6,77.9) if k=='throat' else (2.6,5.2,117.2)); x=x[int(a*SR):int(b*SR)]; x=sosfilt(butter(2,60,'hp',fs=SR,output='sos'),x).astype('float32'); x=np.stack([x,np.roll(x,int(.011*SR))],1); 
        class Q: pass
        q=Q(); q.z=[(69+12*np.log2(f/440),f,.5,x*(.1/np.sqrt((x**2).mean())),k)]; _I[k]=q; return q
    g,f=T[k]; I=Inst(g,f); off=[z[0]-(pc(z[4])[0]+12*(pc(z[4])[1]+1)) for z in I.z]; o=Counter(off).most_common(1)[0][0]
    if k in('ctrem','btrem','bass','cello','bspic','cspic','horn','vibow'): o=12
    z=[]
    for (m,f0,v,x,n) in I.z:
        t=pc(n)[0]+12*(pc(n)[1]+1)+o; c=1200*np.log2(f0/(440*2**((m-69)/12))) if m else 0; z.append((t,440*2**((t-69+max(-30,min(30,c))/100)/12),v,x,n))
    I.z=z; _I[k]=I; return I
PAN={'throat':0,'karg':-.1,'cello':.28,'bass':.38,'viola':.12,'violins':-.32,'violin':-.12,'horn':-.42,'harp':-.22,'psalt':.2,'pluck':.24,'trec':.08,'brec':.16,'flute':.05,'tbn':.4,'tuba':.32,'cspic':.28,'bspic':.36,'vspic':.1,'nspic':-.32,'ctrem':.28,'vtrem':.1,'ntrem':-.34,'btrem':.36,'vibow':-.05,'chime':.15}
WET={'throat':.4,'karg':.45,'harp':.34,'psalt':.42,'pluck':.4,'trec':.44,'brec':.42,'flute':.45,'violin':.36,'horn':.5,'tbn':.42,'tuba':.4,'cspic':.22,'bspic':.2,'vspic':.24,'nspic':.28,'vibow':.5,'chime':.5}
def shift(x,r):
    if abs(r-1)<1e-4: return x
    n=int(len(x)/r); p=np.arange(n)*r; i=p.astype(int); f=(p-i)[:,None].astype('float32'); i=np.clip(i,1,len(x)-3); a,b,c,d=x[i-1],x[i],x[i+1],x[i+2]
    return b+.5*f*(c-a+f*(2*a-5*b+4*c-d+f*(3*(b-c)+d-a)))
class Song:
    def __init__(s,bpm,secs,seed=1,tail=5): s.bpm=bpm; s.b=60/bpm; s.n=int((secs+tail)*SR); s.secs=secs; s.scale={2,4,5,7,9,11,0}; s.dry=np.zeros((s.n,2),'float32'); s.wet=np.zeros((s.n,2),'float32'); s.R=np.random.default_rng(seed); s.t0=0
    def above(s,m): return next(m+i for i in(1,2,3) if (m+i)%12 in s.scale)
    def put(s,x,t,g,pan=0,wet=.35):
        i=int(max(0,t)*SR); 
        if i>=s.n: return
        x=x[:s.n-i]; a=(pan+1)*np.pi/4; w=1.41421*np.array([np.cos(a),np.sin(a)],'float32'); mid=x.mean(1,keepdims=True); y=(x*.55+mid*.45)*w*g; s.dry[i:i+len(y)]+=y*(1-wet*.5); s.wet[i:i+len(y)]+=y*wet
    def note(s,k,at,dur,mid,v=.5,g=1,att=None,rel=None,sw=None,hum=.012,bend=0,sec=False):
        """at and dur in beats (or seconds with sec)"""
        I=inst(k); q=1 if sec else s.b; t=at*q+s.t0+s.R.normal()*hum; D=dur*q; d=[(abs(z[0]-mid)*1.0+(0 if z[0]>=mid-7 else 3)+abs(z[2]-v)*5+s.R.random()*.8,i) for i,z in enumerate(I.z)]; _,f,sv,x,_n=I.z[min(d)[1]]; r=440*2**((mid-69+s.R.normal()*.025)/12)/f*SR/SR; y=shift(x,r)
        plucked=k in('harp','pluck','chime','cspic','bspic','vspic','nspic'); at_=att if att is not None else (0 if plucked else .06); re_=rel if rel is not None else (.9 if k in('harp','pluck','chime') else .16 if plucked else .35)
        need=int((D+re_)*SR)
        while len(y)<need and not plucked: # hold it: cross into the steady middle again
            a=int(len(y)*.35); b=int(len(y)*.8); c=int(.25*SR); w=np.linspace(0,1,c)[:,None]**.5; seg=y[a:]; e=y[:b].copy(); 
            if b-c<a or len(seg)<c+10: break
            e[-c:]=e[-c:]*(1-np.linspace(0,1,c)[:,None])**.5+seg[:c]*w; y=np.concatenate([e,seg[c:]])
        y=y[:need].copy(); n=len(y); 
        if at_>0: m=min(n,int(at_*SR)); y[:m]*=np.sin(np.linspace(0,np.pi/2,m))[:,None]**1.5
        m=min(n,int(re_*SR)); y[n-m:]*=np.cos(np.linspace(0,np.pi/2,m))[:,None]**1.6
        if sw: # a breath: soft, full, soft
            p=np.linspace(0,1,n); y*=np.interp(p,[c[0] for c in sw],[c[1] for c in sw])[:,None].astype('float32')
        s.put(y,t,g*(.35+.75*v),PAN.get(k,0),WET.get(k,.34))
    def line(s,k,at,seq,v=.5,g=1,leg=.12,orn=0,**kw):
        """[(midi or None, beats[, velocity])…]; notes lean into each other"""
        t=at
        for q in seq:
            m,d=q[0],q[1]; w=q[2] if len(q)>2 else v
            if m is not None:
                if orn and s.R.random()<orn and d>=1: s.note(k,t,.16,s.above(m),w*.7,g*.6,att=.015,rel=.05); s.note(k,t+.14,d-.14+leg,m,w,g,**{**kw,'att':.02})
                else: s.note(k,t,d+leg,m,w,g,**kw)
            t+=d
        return t
    def chord(s,k,at,dur,ms,v=.4,g=1,**kw):
        for m in ms: s.note(k,at,dur,m,v,g,hum=.03,**kw)
    def drum(s,x,at,g=1,pan=0,r=1,wet=.3,hum=.005,sec=False): s.put(shift(x,r),at*(1 if sec else s.b)+s.t0+s.R.normal()*hum,g,pan,wet)
    def mix(s,hall=2.6,size=1,hp=28,wetg=1.,gain=None,lufs=-20,trim=True):
        y=s.dry+wetg*rev(s.wet,hall,size); y=sosfilt(butter(2,hp,'hp',fs=SR,output='sos'),y,axis=0)
        return master(y,lufs) if lufs is not None else y
_ir={}
def ir(T60,size):
    if (T60,size) in _ir: return _ir[T60,size]
    R=np.random.default_rng(7); n=int(T60*1.25*SR); o=np.zeros((n,2)); t=np.arange(n)/SR
    for ch in range(2):
        w=R.normal(size=n); 
        for lo,hi,k in((20,250,1.12),(250,1000,1.),(1000,3500,.74),(3500,9000,.42),(9000,20000,.2)):
            b=sosfilt(butter(2,[lo,hi],'bp',fs=SR,output='sos'),w); o[:,ch]+=b*np.exp(-6.9*t/(T60*k))*(.9 if hi<3000 else .6)
        pre=int(.022*size*SR); o[:,ch]=np.concatenate([np.zeros(pre),o[:-pre,ch]])*np.minimum(1,np.arange(n)/(.03*size*SR)); 
        for q in range(9): d=int((.007+R.random()*.055)*size*SR); o[d,ch]+=(.5-.04*q)*R.choice([-1,1])*6
    o/=np.sqrt((o**2).sum(0)).mean(); _ir[T60,size]=o; return o
def rev(w,T60,size): h=ir(T60,size); return np.stack([fftconvolve(w[:,c],h[:,c])[:len(w)] for c in(0,1)],1)*.9
def lufs(y):
    import pyloudnorm as pl; return pl.Meter(SR).integrated_loudness(y)
def master(y,L=-20,ceil=.82):
    y=y*10**((L-lufs(y))/20); return limit(y,ceil)
def limit(y,ceil=.82):
    from scipy.ndimage import minimum_filter1d,uniform_filter1d
    p=np.abs(y).max(1); g=np.minimum(1,ceil/(p+1e-9)); w=int(.006*SR); g=uniform_filter1d(minimum_filter1d(g,2*w+1),w); return y*g[:,None]
def save(name,y): 
    sf.write(f'work/out/{name}.wav',y.astype('float32'),SR,subtype='PCM_16'); print(name,round(len(y)/SR,1),'s',round(lufs(y),1),'LUFS peak',round(float(np.abs(y).max()),2),flush=True)
def smp(p,tune=1):
    x=load(p); return x*(.1/(np.sqrt((x[:SR]**2).mean())+1e-6))
os.makedirs('work/out',exist_ok=True)
