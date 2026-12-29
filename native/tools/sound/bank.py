"""Turns raw recordings into the takes the game carries: trimmed, cleaned, levelled, mono (beds stereo and seamless)."""
import sys,os,glob,json,re; sys.path.insert(0,'work')
import numpy as np, soundfile as sf, soxr
from scipy.signal import butter,sosfilt,sosfiltfilt,fftconvolve
SR=48000; OUT='../../assets/sounds/'
def rd(p,a=0,b=None,mono=True):
    x,r=sf.read(p,dtype='float32',always_2d=True)
    if r!=SR: x=soxr.resample(x,r,SR)
    x=x[int(a*SR):None if b is None else int(b*SR)]
    if mono: 
        # the louder channel when the two fight, the sum when they agree
        if x.shape[1]>1: m=x.mean(1); e=(m**2).sum(); l=max((x[:,c]**2).sum() for c in range(x.shape[1])); x=m if e>.35*l else x[:,int(np.argmax((x**2).sum(0)))]
        else: x=x[:,0]
    return x.copy()
def hp(x,f): return sosfiltfilt(butter(2,f,'hp',fs=SR,output='sos'),x,axis=0).astype('float32')
def lp(x,f): return sosfiltfilt(butter(2,f,'lp',fs=SR,output='sos'),x,axis=0).astype('float32')
def pit(x,semi): r=2**(semi/12); n=int(len(x)/r); return np.interp(np.arange(n)*r,np.arange(len(x)),x).astype('float32') if semi<=0 else soxr.resample(x,int(SR*r),SR).astype('float32')
def trim(x,th=-46,pre=.003,post=.02,tail=None):
    e=np.sqrt(np.convolve(x**2,np.ones(240)/240,'same')); pk=e.max()+1e-9; on=np.nonzero(e>pk*10**(-28/20))[0]; off=np.nonzero(e>pk*10**(th/20))[0]
    if not len(on): return x
    a=max(0,on[0]-int(pre*SR)); b=min(len(x),off[-1]+int(post*SR)); x=x[a:b]
    if tail: x=x[:int(tail*SR)]
    return x
def fade(x,i=.002,o=.03): n=min(len(x),int(i*SR)); m=min(len(x)//2,int(o*SR)); x=x.copy(); x[:n]*=np.linspace(0,1,n); x[len(x)-m:]*=np.cos(np.linspace(0,np.pi/2,m))**2; return x
def level(x,db=-13,win=.05,pk=.93):
    w=int(win*SR); e=np.sqrt(np.convolve(x**2,np.ones(w)/w,'same')).max()+1e-9; g=10**(db/20)/e; p=np.abs(x).max()+1e-9; g=min(g,1.45*pk/p); x=x*g; m=np.abs(x); k=pk*.7
    if m.max()>k: x=np.sign(x)*np.where(m<k,m,k+(pk-k)*np.tanh((m-k)/(pk-k)))
    return x.astype('float32')
def mix(*l): # (array, seconds, gain)…
    n=max(len(x)+int(t*SR) for x,t,g in l); y=np.zeros(n,'float32')
    for x,t,g in l: i=int(t*SR); y[i:i+len(x)]+=x*g
    return y
def grit(x,d): return np.tanh(x/(np.abs(x).max()+1e-9)*d).astype('float32')
def loop(x,secs,xf=1.5): # stereo in, seamless out
    n=int(secs*SR); f=int(xf*SR); x=x[:n+f] if len(x)>=n+f else x; n=len(x)-f; t=np.linspace(0,np.pi/2,f)[:,None]; y=x[:n].copy(); y[:f]=y[:f]*np.sin(t)+x[n:n+f]*np.cos(t); return y.astype('float32')
def put(name,k,x,q=.42):
    os.makedirs(OUT,exist_ok=True); x=np.asarray(x,'float32')
    with sf.SoundFile(f'{OUT}{name}.{k}.ogg','w',SR,1 if x.ndim==1 else 2,format='OGG',subtype='VORBIS',compression_level=1-q) as f:
        for i in range(0,len(x),4096): f.write(x[i:i+4096])
def clear(name): [os.remove(p) for p in glob.glob(f'{OUT}{name}.*.ogg')]
def takes(name,l,db=-13,tail=None,f=30,o=.03,win=.05,th=-46,q=.42):
    clear(name)
    for k,x in enumerate(l): x=trim(hp(x,f),th,tail=tail); put(name,k,level(fade(x,o=o if not tail else max(o,min(.25,tail*.3))),db,win),q)
