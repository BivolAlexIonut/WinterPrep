import json,re,sys
R=json.load(open('work/fsd/ix.json'))
def find(rx,lab=None,no=None,where='td g',n=None):
    p=re.compile(rx,re.I); q=re.compile(no,re.I) if no else None; o=[]
    for v in R.values():
        if not v['k']: continue
        s=v['t']+' | '+' '.join(v['tags']); full=s+' | '+v['d']
        if lab and not set(lab)&set(v['lab']): continue
        a=len(p.findall(v['t']))*3+len(p.findall(' '.join(v['tags'])))+.5*len(p.findall(v['d']))
        if a<=0 or (q and q.search(s)): continue
        o.append((a+(.3 if v['k']=='cc0' else 0),v))
    o.sort(key=lambda z:-z[0]); return [v for _,v in o[:n]]
if __name__=='__main__':
    for w in sys.argv[1:]:
        l=find(w); print(f'== {w}: {len(l)}'); [print('  ',v['id'],v['k'],v['u'],'|',v['t'][:70],'|',','.join(v['lab'])[:60]) for v in l[:9]]
