import sys,os,json,glob; sys.path.insert(0,'work'); os.environ['EARSHOT_THREADS']='4'
import numpy as np
from needs import *; from bank import rd,SR; from earshot.models import clap
C=clap.get(); V=json.load(open('work/earshot/earshot/data/vocab.json')); voc=[]
def walk(v):
    if isinstance(v,str): voc.append(v)
    elif isinstance(v,dict): [walk(q) for q in v.values()]
    elif isinstance(v,list): [walk(q) for q in v]
walk(V); voc=[t for t in dict.fromkeys(voc) if 8<len(t)<120][:700]; VE=C.embed_text(voc)
def _s():
  pass
says={l.split('|')[0]:l.strip().split('|')[1] for l in open('work/says.txt') if '|' in l}
w=[n for n in says if (not sys.argv[1:] or any(n.startswith(a) for a in sys.argv[1:])) and os.path.exists(f'heard/{n}.wav')]; X=[]
for n in w: x=rd(f'heard/{n}.wav'); e=np.abs(x)>np.abs(x).max()*.004; b=np.nonzero(e)[0][-1]; X.append(x[:max(4800,b)]/(np.abs(x).max()+1e-9)*.7)
E=C.embed_audio(X,batch=12); T=C.embed_text([says[n] for n in w]); q=E@VE.T; m,s=q.mean(1),q.std(1); r=[]
for i,n in enumerate(w): z=(float(E[i]@T[i])-m[i])/s[i]; r.append((z,n,says[n],[voc[j] for j in np.argsort(-q[i])[:2]]))
for z,n,t,h in sorted(r): print(f'{z:+.1f} {n:20s} {t[:52]:52s} | {h[0][:36]} ; {h[1][:30]}')
