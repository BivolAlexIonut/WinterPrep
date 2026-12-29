"""stage 2: earshot's ear says how well each moment is what was asked for, and what it might be instead"""
import sys,os,json,time; sys.path.insert(0,'work'); os.environ.setdefault('EARSHOT_THREADS','4')
import numpy as np
from needs import *; from bank import rd,SR
from earshot.models import clap
C=clap.get(); D=json.load(open('work/seg.json')); EC='work/emb.npz'; E=dict(np.load(EC)) if os.path.exists(EC) else {}
V=json.load(open('work/earshot/earshot/data/vocab.json')); voc=[]
def walk(v):
    if isinstance(v,str): voc.append(v)
    elif isinstance(v,dict): [walk(q) for q in v.values()]
    elif isinstance(v,list): [walk(q) for q in v]
walk(V); voc=[t for t in dict.fromkeys(voc) if 8<len(t)<120][:700]; VE=C.embed_text(voc)
w=sys.argv[1:] or list(D); t0=time.time(); todo=[]
def few(l,m=56): # the best of every file first, then the second best…
    F={}; [F.setdefault(s['id'],[]).append(s) for s in l]; o=[]
    for r in range(10): o+=[t[r] for t in F.values() if len(t)>r]
    return o[:m]
for n in w: D[n]=few(D[n])
for n in w:
    for s in D[n]:
        k=f"{s['id']}_{s['a']:.3f}_{s['b']:.3f}"
        if k not in E: todo.append((k,s))
print(len(todo),'to hear',flush=True); cache={}
def audio(s):
    i=s['id']
    if i not in cache: 
        if len(cache)>6: cache.clear()
        cache[i]=rd('work/fsd/wav/'+i+'.wav')
    x=cache[i][int(s['a']*SR):int(min(s['b'],s['a']+10)*SR)]; return x/(np.abs(x).max()+1e-9)*.7
todo.sort(key=lambda z:z[1]['id'])
for i in range(0,len(todo),16):
    c=todo[i:i+16]; e=C.embed_audio([audio(s) for _,s in c],batch=16)
    for (k,_),v in zip(c,e): E[k]=v.astype('float32')
    if i%240==0 or i+16>=len(todo): np.savez(EC+'.tmp.npz',**E); os.replace(EC+'.tmp.npz',EC); print(i,round(time.time()-t0),'s',flush=True)
O={} if not os.path.exists('work/score.json') else json.load(open('work/score.json'))
for n in w:
    if not D[n]: O[n]=[]; continue
    says=ALL[n][3]; T=C.embed_text([says,'the sound of '+says])
    A=np.stack([E[f"{s['id']}_{s['a']:.3f}_{s['b']:.3f}"] for s in D[n]]); q=A@VE.T; m,sd=q.mean(1),q.std(1); z=((A@T.T).mean(1)-m)/sd; top=np.argsort(-q,1)[:,:2]
    O[n]=[dict(s,z=round(float(z[i]),2),heard=[voc[j] for j in top[i]]) for i,s in enumerate(D[n])]
json.dump(O,open('work/score.json','w')); print('done',round(time.time()-t0))
