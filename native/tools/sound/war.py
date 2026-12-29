from songs import *
VP=A+'VSCO 1 Percussion/'
def wrap(y,n): # what rings past the end comes round to the beginning
    o=y[:n].copy(); r=y[n:2*n]; o[:len(r)]+=r; return o
class Loop(Song):
    def __init__(s,bpm,bars,beats,seed): s.len=int(round(bars*beats*60/bpm*SR)); super().__init__(bpm,s.len/SR,seed,8)
    def out(s,hall,size,wetg=1): y=s.dry+wetg*rev(s.wet,hall,size); y=sosfilt(butter(2,30,'hp',fs=SR,output='sos'),y,axis=0); return wrap(y,s.len)
def hits(): 
    g=GD; return dict(big=[smp(g+'hand/EthnicLargeHand_hit_ff_1.wav'),smp(g+'hand/EthnicLargeHand_hit_ff_2.wav'),smp(g+'hand/EthnicLargeHand_hit_f_1.wav')],mal=[smp(p) for p in sorted(glob.glob(g+'mallet/*.wav'))],stk=[smp(p) for p in sorted(glob.glob(g+'sticks/*.wav'))][:6],bd=[smp(BD+'bassdrum_hit_f.wav'),smp(BD+'bassdrum_hit_ff.wav')],fl=[smp(FD+f'HDrumL_Hit_v{v}_rr{r}_Sum.wav') for v in(2,3) for r in(1,2)],fs=[smp(FD+f'HDrumS_HitMuted_v{v}_rr{r}_Sum.wav') for v in(2,3) for r in(1,2)],tn=[smp(p) for p in sorted(glob.glob(VP+'drums/tenor/tenor_lower/*.wav'))][:8],sus=[smp(p) for p in sorted(glob.glob(VP+'varMetal/Cymbals/susp/*.wav'))])
def beat(s,seq,at,bars,xs,g,pan=0,r=1,wet=.25,acc=None): # a line of sixteenths per bar
    for b in range(bars):
        p=seq[b%len(seq)]
        for i,c in enumerate(p):
            if c!='.': s.drum(xs[int(s.R.integers(len(xs)))],at+b*4+i*4/len(p),g*(1 if c=='X' else .55 if c=='x' else .3)*(1+.06*s.R.normal()),pan,r*(1+.012*s.R.normal()),wet)
CH=[50,50,46,48,50,50,53,48,43,43,50,50,46,48,50,50]; THIRD={50:53,46:50,48:52,53:57,43:46,45:48}
def battle(which):
    H=hits(); L=[Loop(112,16,4,30+i) for i in range(4)]; a,b,c,d=L
    beat(a,['X..xx..xX.x.x...','X..xx..xX.x.x.xx'],0,16,H['fl'],.62,-.1); beat(a,['..x...x...x...xx'],0,16,H['fs'],.34,.25)
    for i,r in enumerate(CH): [a.note('bspic',i*4+k*.5,.4,r-12+(12 if k in(3,6) else 0),.75 if k%4==0 else .5,.95) for k in range(8)]
    for i in range(0,16,4): a.note('btrem' if 0 else 'bass',i*4,16.5,38,.3,.45,att=.8,rel=1)
    beat(b,['X.......X..x....','X.....x.X..x..xx'],0,16,H['big'],.95,0,.92,.3); beat(b,['....x.......x...','....x.......x.xx'],0,16,H['tn'],.5,.2)
    pat=(0,0,7,0,12,0,7,3,0,0,7,0,12,10,7,3)
    for i,r in enumerate(CH):
        for k,q in enumerate(pat): q=(THIRD[r]-r if q==3 else q); b.note('cspic',i*4+k*.25,.22,r+q-(12 if r>=50 and 0 else 0),.8 if k%4==0 else .45,.8,hum=.006)
    m=[(62,3),(65,1),(64,2),(60,2),(62,3),(57,1),(60,4),(62,3),(65,1),(69,2),(67,2),(65,2),(64,2),(62,4)]; m2=[(67,3),(69,1),(70,2),(67,2),(69,6),(None,2),(70,3),(69,1),(67,2),(64,2),(62,8)]
    c.line('horn',0,[(q and q-0,x) for q,x in m],.85,1.0,att=.06,rel=.3); c.line('horn',32,m2,.95,1.05,att=.06,rel=.3); c.line('tbn',32,[(q and q-12,x) for q,x in m2],.8,.7,att=.06,rel=.3)
    for i,r in enumerate(CH): [c.note('vspic',i*4+k*.5+.25*(k%2),.25,r+12+(7 if k%3 else 0),.6,.5) for k in range(8)]; c.note('tbn',i*4,3.6,r-12,.6,.6,att=.08,rel=.3)
    beat(c,['X...x...X...x.x.'],0,16,H['mal'] or H['big'],.5,-.2)
    for i,r in enumerate(CH):
        for k in range(16): d.note('nspic',i*4+k*.25,.2,r+24+(0,7,12,7,0,7,(THIRD[r]-r)+12,7)[k%8],.8 if k%4==0 else .5,.42,hum=.006)
        d.note('tuba',i*4,3.7,r-12,.8,.7,att=.05,rel=.3)
    d.line('violins',0,[(q and q+12,x) for q,x in m],.9,.8,att=.08,rel=.3); d.line('violins',32,[(q and q+12,x) for q,x in m2],1,.9,att=.08,rel=.3); beat(d,['X..x..x.X..x..x.','X..x..x.X.xxXxXx'],0,16,H['bd'],.6,0); beat(d,['x.xxx.xxx.xxx.xx'],0,16,H['stk'],.28,.3)
    for t in(0,32): d.drum(H['sus'][len(H['sus'])//2],t,.22,-.3,wet=.5)
    stems('w_beast',L,1.9,.9)
def giant():
    H=hits(); L=[Loop(88,16,4,40+i) for i in range(4)]; a,b,c,d=L; R=[50,50,51,50,46,46,45,45,50,50,53,51,43,46,45,50]
    beat(a,['X.....x.x...','X.....x.x.xx'],0,16,H['big'],1.1,0,.72,.42); beat(a,['...x.....x..'],0,16,H['fl'],.4,.2,.85)
    for i,r in enumerate(R): a.note('bass',i*4,4.2,r-12,.7,1.0,att=.15,rel=.5); a.note('cello',i*4,4.2,r,.5,.5,att=.25,rel=.6)
    for i,r in enumerate(R): a.note('throat',i*4,4.15,r-12,.6,.75,att=.25,rel=.5); (i%4==3 and a.note('karg',i*4,3.6,r-12,.7,.6,att=.1,rel=.6))
    beat(b,['X..x..X..x.x','X..x..X.xx.x'],0,16,H['bd'],.8,0,.85); beat(b,['x.xx.xx.xx.x'],0,16,H['tn'],.42,-.25,.9)
    for i,r in enumerate(R):
        for k in range(12): b.note('cspic',i*4+k/3,.28,r+(0,12,7,0,12,7,1 if r in(50,45) else 2,12,7,0,12,THIRD.get(r,r+3)-r)[k],.85 if k%3==0 else .5,.85,hum=.007); (k%3==0 and b.note('bspic',i*4+k/3,.4,r-12,.8,.8))
    th=[(62,4),(64,2),(65,4),(64,2),(62,4),(57,2),(59,6),(60,4),(59,2),(57,4),(55,2),(57,10),(None,2)]; th=[(q,x*.5*1.5) for q,x in th]; tot=sum(x for _,x in th)
    c.line('horn',0,th,.95,1.05,att=.07,rel=.4); c.line('tbn',0,[(q and q-12,x) for q,x in th],.85,.8,att=.07,rel=.4); c.line('horn',32,[(q and q+3 if q in(62,) else q,x) for q,x in th],1,1.05,att=.07,rel=.4); c.line('tuba',32,[(q and q-24,x) for q,x in th],.9,.8,att=.07,rel=.4)
    for i,r in enumerate(R): c.note('ctrem',i*4,4.1,r+12,.6,.45,att=.3,rel=.4); c.note('vtrem',i*4,4.1,THIRD.get(r,r+3)+12,.6,.4,att=.3,rel=.4)
    for i,r in enumerate(R): d.note('ntrem',i*4,4.1,r+24,.9,.55,att=.2,rel=.4); d.note('ntrem',i*4,4.1,r+31,.9,.4,att=.2,rel=.4); [d.note('vspic',i*4+k/3,.25,r+12+(0,7,12)[k%3],.75,.5) for k in range(12)]
    d.line('violins',0,[(q and q+12,x) for q,x in th],1,.9,att=.08,rel=.4); d.line('violins',32,[(q and q+12,x) for q,x in th],1,.95,att=.08,rel=.4); beat(d,['X.xx.xX.xxxx'],0,16,H['mal'] or H['big'],.7,.1,.8)
    for t in(0,32,48): d.drum(H['sus'][len(H['sus'])//2],t,.26,-.3,wet=.5); d.drum(smp(sorted(glob.glob(VP+'varMetal/Gong/gong_hit_f.wav'))[0]),t,.35,.2,.8,.5)
    stems('w_giant',L,2.6,1.2)
def fear():
    H=hits(); L=[Loop(72,8,4,50+i) for i in range(2)]; a,b=L
    for i in range(4): a.note('bass',i*8,8.5,38 if i%2==0 else 39,.4,1,att=1,rel=1.5,sw=BREATH); a.note('ctrem',i*8,8.5,50 if i<2 else 51,.3,.5,att=1.5,rel=1.5,sw=SWELL); a.note('vtrem',i*8+3,5,(68,69,72,68)[i],.3,.3,att=1.5,rel=1.2,sw=SWELL)
    for i in range(16): a.drum(H['bd'][0],i*2,.5,0,.8); a.drum(H['bd'][0],i*2+.42,.32,0,.8)
    a.note('throat',0,15.5,38,.5,.4,att=2,rel=2,sw=SWELL); a.note('throat',16,15.5,38,.5,.45,att=2,rel=2,sw=SWELL)
    beat(b,['x.....x...x.....','x.....x...x..xx.'],0,8,H['fl'],.5,.1,.9)
    for i in range(8): [b.note('cspic',i*4+k*.5,.3,50+(0,0,1,0,3,1,0,-2)[k],.5,.6) for k in range(8)]
    b.line('horn',8,[(56,3),(57,5)],.3,.6,att=.8,rel=1.2); b.line('horn',24,[(60,3),(56,5)],.3,.6,att=.8,rel=1.2); stems('w_fear',L,3,1.2)
def stems(n,L,hall,size):
    y=[l.out(hall,size) for l in L]; k=[]; acc=0
    full=sum(y); g=10**((-17-lufs(full))/20); pk=np.abs(full*g).max(); print(n,'full peak',round(float(pk),2))
    for i,x in enumerate(y): x=limit(x*g,.7); sf.write(f'out/{n}{i+1}.wav',x.astype('float32'),SR); acc=acc+x; print(n,i+1,round(len(x)/SR,2),'s stem',round(lufs(x),1),'sum',round(lufs(acc),1))
def run(i): (battle if i==0 else giant if i==1 else fear)(*([0] if i==0 else []))
if __name__=='__main__':
    with ProcessPoolExecutor(3) as p: list(p.map(run,range(3)))
