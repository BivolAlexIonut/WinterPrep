"""Real instruments (VSCO-2-CE and VCSL, CC0): every sample trimmed, its true pitch measured, played at any note."""
import os,glob,re,json,hashlib,pickle
import numpy as np, soundfile as sf, soxr
SR=48000; A='work/inst/VSCO-2-CE/'; B='work/inst/VCSL/'
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def pc(name):
    m=re.search(r'(?:^|_)([A-G])(#?)(\d)(?:_|\.)',os.path.basename(name)); return ((N[m[1]]+(1 if m[2] else 0))%12,int(m[3])) if m else None
def load(p):
    x,r=sf.read(p,dtype='float32',always_2d=True)
    if x.shape[1]==1: x=np.repeat(x,2,1)
    x=x[:,:2]
    if r!=SR: x=soxr.resample(x,r,SR)
    m=np.abs(x).max(1); pk=m.max()+1e-9; i=int(np.argmax(m>pk*.012)); i=max(0,i-int(.004*SR)); x=x[i:].copy()
    e=np.sqrt(np.maximum(0,np.convolve((x**2).mean(1),np.ones(2400)/2400,'same'))); on=np.nonzero(e>e.max()*.0016)[0]; x=x[:min(len(x),on[-1]+2400)] if len(on) else x
    f=min(240,len(x)); n=min(96,len(x)); x[:n]*=np.linspace(0,1,n)[:,None]; x[-f:]*=np.linspace(1,0,f)[:,None]; return x
def pitch(x,cls):
    """the octave the name does not tell reliably: the candidate of that note class the wave repeats at"""
    m=x.mean(1); a=int(.12*SR); s=m[a:a+int(1.2*SR)]
    if len(s)<SR*.25: s=m[:int(.8*SR)]
    n=2**17; S=np.abs(np.fft.rfft(s*np.hanning(len(s)),n)); fr=SR/n; best=(-1,0,0)
    ac=np.fft.irfft(np.abs(np.fft.rfft(s,2*len(s)))**2); ac/=ac[0]+1e-9
    for o in range(1,8):
        mid=12*(o+1)+cls; f=440*2**((mid-69)/12)
        if f<28 or f>4500: continue
        lag=SR/f
        if lag>len(s)*.6: continue
        k=np.arange(int(lag*.97),int(lag*1.03)+2); v=ac[k].max(); h=np.arange(int(lag*.5*.97),int(lag*.5*1.03)+2); u=ac[h].max() if len(h) else 0; sc=v-max(0,u)*.6
        if sc>best[0]: best=(sc,mid,f)
    f0=best[2]; num=den=0
    for h in range(1,7):
        c=f0*h; lo,hi=int(c*.965/fr),int(c*1.035/fr)+1
        if hi>=len(S): break
        k=lo+int(np.argmax(S[lo:hi]))
        if 0<k<len(S)-1: al,be,ga=np.log(S[k-1:k+2]+1e-9); d=.5*(al-ga)/(al-2*be+ga+1e-12); num+=S[k]*((k+d)*fr/h); den+=S[k]
    return best[1],(num/den if den else f0),best[0]
class Inst:
    def __init__(s,glb,vel=None,tuned=True):
        key=hashlib.md5((glb+str(tuned)).encode()).hexdigest()[:10]; c=f'work/cache_{key}.pkl'
        if os.path.exists(c): s.z=pickle.load(open(c,'rb')); return
        s.z=[]
        for p in sorted(glob.glob(glb)):
            q=pc(p)
            if tuned and not q: continue
            v=vel(os.path.basename(p)) if vel else 1
            if v is None: continue
            x=load(p)
            if tuned: mid,f,sc=pitch(x,q[0]); s.z.append((mid,f,v,x,os.path.basename(p)))
            else: s.z.append((0,0,v,x,os.path.basename(p)))
        for i,(m,f,v,x,n) in enumerate(s.z): r=np.sqrt((x[:SR]**2).mean()); s.z[i]=(m,f,v,x*(.1/(r+1e-6))**.8,n)
        pickle.dump(s.z,open(c,'wb'))
