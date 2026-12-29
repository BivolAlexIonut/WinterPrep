import sys,os,json,glob; sys.path.insert(0,'work'); os.environ['EARSHOT_THREADS']='4'
from bank import *; from earshot.models import clap
C=clap.get(); V=json.load(open('work/earshot/earshot/data/vocab.json')); voc=[]
def walk(v):
    if isinstance(v,str): voc.append(v)
    elif isinstance(v,dict): [walk(q) for q in v.values()]
    elif isinstance(v,list): [walk(q) for q in v]
walk(V); voc=[t for t in dict.fromkeys(voc) if 8<len(t)<120 and '{' not in t][:700]; VE=C.embed_text(voc)
S=[l.strip().split('|') for l in open('seqs.txt') if '|' in l]; X=[]; w=[]
for n,gap,t in S:
    if sys.argv[1:] and n not in sys.argv[1:]: continue
    p=sorted(glob.glob(f'{OUT}{n}.*.ogg')); 
    if not p: print('none',n); continue
    l=[rd(q) for q in p]; l=(l*8)[:max(3,min(8,int(9/float(gap))))]; X.append(mix(*[(x,i*float(gap)+.03*(i%2),1) for i,x in enumerate(l)])[:10*SR]); w.append((n,t))
E=C.embed_audio(X,batch=8); T=C.embed_text([t for _,t in w]); q=E@VE.T; r=[]
for i,(n,t) in enumerate(w): r.append(((float(E[i]@T[i])-q[i].mean())/q[i].std(),n,t,[voc[j] for j in np.argsort(-q[i])[:3]]))
for z,n,t,h in sorted(r): print(f'{z:+.1f} {n:13s} {t[:44]:44s} | '+' ; '.join(a[:30] for a in h))
