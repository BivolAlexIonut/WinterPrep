import json,sys,os; sys.path.insert(0,'work')
from needs import *
O=json.load(open('work/score.json'))
def good(s,kind):
    q=s['z']
    if kind=='bed': return q-.35*s['sd']-.25*s['jump']+(min(24,s['b']-s['a'])-12)*.03
    q+=min(1,(s['snr']-14)/22)*1.1+min(1,(s['pre']-8)/20)*.5-max(0,(s['tail']+22))/14-60*min(.04,s['clip'])+min(1,(s['bw']-2500)/6000)*.5
    if kind=='hit': q-=max(0,s['att']-.05)*4
    return q
def pick(n,ban=(),per=None):
    rx,lab,no,says,kind,k,secs,m=ALL[n]; F={}
    for s in O.get(n,[]):
        if s['id'] in ban: continue
        s['q']=good(s,kind); F.setdefault(s['id'],[]).append(s)
    if not F: return []
    # a file with several good moments gives takes that belong together
    r=[]; lim=per or {'hit':max(3,int(k*.6+.5)),'cry':3,'phrase':2,'bed':1}[kind]
    for i,l in F.items(): l.sort(key=lambda s:-s['q']); t=l[:lim]; r.append((sum(s['q'] for s in t)/len(t)+.22*min(len(t),lim)*(kind=='hit'),i,t))
    r.sort(key=lambda z:-z[0]); o=[]; best=max(s['q'] for _,_,t in r[:6] for s in t)
    for sc,i,t in r:
        for s in t:
            if len(o)<k and s['q']>best-(2.2 if kind!='bed' else 9): o.append(s)
        if len(o)>=k: break
    return o
if __name__=='__main__':
    for n in sys.argv[1:] or ALL:
        l=pick(n); print(f"== {n} ({ALL[n][3]}) {len(l)}/{ALL[n][5]}")
        seen=set()
        for s in l:
            t=R[s['id']]; f=' '*4 if s['id'] in seen else ' ** '; seen.add(s['id']); print(f"{f}{s['id']} {t['k']} z{s['z']:+.1f} q{s.get('q',0):.1f} {s['b']-s['a']:.2f}s snr{s.get('snr',0):.0f} bw{s.get('bw',0)/1000:.0f}k | {t['t'][:44]} | {s['heard'][0][:46]}")
