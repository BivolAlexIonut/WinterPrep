"""stage 1: cut every candidate into the moments it holds, and measure them"""
from needs import *; from bank import rd,hp,SR,fade
import numpy as np,os,json,sys
from concurrent.futures import ProcessPoolExecutor
W='work/fsd/wav/'
def env(x,ms=5): h=int(ms*SR/1000); n=len(x)//h; return np.sqrt((x[:n*h].reshape(n,h)**2).mean(1)+1e-12),h
def moments(x,kind,secs):
    e,h=env(x); d=20*np.log10(e+1e-7); pk=d.max(); fl=np.percentile(d,10); o=[]
    if kind=='bed':
        n=int(min(secs+2,len(x)/SR)*SR)
        if len(x)<6*SR: return []
        for a in range(0,max(1,len(x)-n+1),max(1,int(3*SR))):
            s=x[a:a+n]; b,_=env(s,400); q=20*np.log10(b+1e-7); o.append((a,a+n,dict(sd=float(q.std()),pk=float(q.max()),jump=float(np.abs(np.diff(q)).max() if len(q)>1 else 0))))
        return sorted(o,key=lambda z:z[2]['sd']+.5*z[2]['jump'])[:4]
    if pk-fl<9 and kind!='phrase' : return []
    # smooth the level, find where it leaps
    k=np.convolve(e,np.ones(3)/3,'same'); q=20*np.log10(k+1e-7); thr=max(pk-(26 if kind=='hit' else 30),fl+8); hot=q>thr; i=0; n=len(q); gap={'hit':10,'cry':26,'phrase':50}[kind]
    runs=[]
    while i<n:
        if hot[i]:
            j=i; last=i
            while j<n and j-last<=gap:
                if hot[j]: last=j
                j+=1
            runs.append((i,last)); i=j
        else: i+=1
    if kind=='hit': # one attack to a cut
        R2=[]
        for a,b in runs:
            c=a; m=q[a]
            for t in range(a+12,b-2):
                if q[t]-q[max(a,t-8):t-1].min()>9 and q[t]>q[a:b+1].max()-14 and t-c>24: R2.append((c,t-3)); c=t-2
            R2.append((c,b))
        runs=R2
    for a,b in runs:
        ln=(b-a)*h/SR
        if ln<(.02 if kind=='hit' else .15): continue
        s=max(0,a*h-int(.006*SR)); mx=int(secs*(1.0 if kind=='hit' else 1.35)*SR); 
        # let it ring till it is gone, or till the next thing begins
        t=b; nxt=min([r[0] for r in runs if r[0]>b] or [n]); 
        while t<nxt-3 and q[t]>max(fl+4,q[a:b+1].max()-42) and (t*h-s)<mx: t+=1
        f=min(len(x),s+mx,t*h+int(.02*SR)); y=x[s:f]
        if len(y)<.03*SR: continue
        p=q[a:b+1].max(); pre=q[max(0,a-14):max(1,a-3)]; cut=20*np.log10(np.sqrt((y[-480:]**2).mean())+1e-7)-p; S=np.abs(np.fft.rfft(y*np.hanning(len(y))))**2; c=np.cumsum(S)/S.sum(); bw=float(np.searchsorted(c,.985)/len(S)*SR/2); clip=float((np.abs(y)>.985).mean()); att=float(np.argmax(q[a:b+1]>p-6)*h/SR)
        o.append((s,f,dict(pk=float(p),snr=float(p-fl),pre=float(p-pre.max()) if len(pre) else 40.,tail=float(cut),bw=bw,clip=clip,att=att,len=len(y)/SR)))
    o.sort(key=lambda z:-(min(45,z[2]['snr'])+min(30,z[2]['pre'])*.4+min(0,-z[2]['tail']-25)*.5-200*min(.05,z[2]['clip'])+min(8000,z[2]['bw'])/1000-(max(0,z[2]['att']-.06)*60 if kind=='hit' else 0)+(z[2]['pk']-pk)*.5)); return o[:10 if kind=='hit' else 6]
def one(n):
    rx,lab,no,says,kind,k,secs,m=ALL[n]; o=[]
    for v in cands(n):
        p=W+v['id']+'.wav'
        if not os.path.exists(p) or os.path.getsize(p)<2000: continue
        try: x=rd(p)
        except Exception: continue
        if len(x)>90*SR: x=x[:90*SR]
        x=hp(x,25)
        for a,b,q in moments(x,kind,secs): o.append(dict(n=n,id=v['id'],a=a/SR,b=b/SR,**q))
    return n,o
if __name__=='__main__':
    w=sys.argv[1:] or list(ALL); D={}
    if os.path.exists('work/seg.json') and sys.argv[1:]: D=json.load(open('work/seg.json'))
    with ProcessPoolExecutor(4) as p:
        for n,o in p.map(one,w): D[n]=o
    json.dump(D,open('work/seg.json','w')); print(len(D),sum(len(o) for o in D.values()),'moments'); print(' '.join(f'{n}:{len(o)}' for n,o in D.items()))
