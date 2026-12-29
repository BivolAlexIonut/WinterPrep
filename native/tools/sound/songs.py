from band import *
import functools
C4,D4,E4,F4,G4,A4,B4,C5,D5,E5,F5,G5,A5,B5,C6,D6=60,62,64,65,67,69,71,72,74,76,77,79,81,83,84,86
Fs4,Cs5,Fs5,Gs4,Gs5,Bb4=66,73,78,68,80,70
SWELL=[(0,.25),(.45,1),(1,.35)]; BREATH=[(0,.5),(.4,1),(1,.55)]
FD=B+'Membranophones/Struck Membranophones/Frame Drum/'; BD=B+'Membranophones/Struck Membranophones/Bass Drum 2/'; GD=A+'VSCO 1 Percussion/drums/other/ethnic/giant/'
# the song of the long night: sixteen bars of three, D dorian
TA=[(D5,2),(E5,1),(F5,2),(E5,1),(D5,2),(A4,1),(B4,3),(C5,2),(B4,1),(A4,2),(G4,1),(A4,5),(None,1)]
TB=[(D5,2),(E5,1),(F5,2),(G5,1),(A5,2),(G5,1),(E5,3),(F5,1),(E5,1),(D5,1),(C5,2),(E5,1),(D5,5),(None,1)]
HA=[(50,57,62,65),(53,57,62,69),(55,59,62,67),(55,59,62,67),(48,55,60,64),(53,57,60,65),(45,52,57,64),(45,52,57,60)]
HB=[(50,57,62,65),(53,57,60,69),(48,55,60,67),(48,55,60,64),(50,57,62,65),(45,52,57,64),(50,57,62,69),(50,57,62,69)]
def arp(s,at,ch,v=.4,g=1,pat=(0,1,2,3,2,1),step=.5,k='harp',up=0):
    for i,p in enumerate(pat): s.note(k,at+i*step,2.2,ch[p%len(ch)]+up,v*(1.12 if i==0 else .85+.1*s.R.random()),g,hum=.014)
def pad(s,at,ch,dur,v=.3,g=1,ks=('cello','viola','violins')):
    s.note('cello',at,dur,ch[0],v,g*.8,att=1.1,rel=1.4,sw=BREATH); s.note('cello',at,dur,ch[1],v,g*.55,att=1.3,rel=1.4,sw=BREATH)
    if 'viola' in ks: s.note('viola',at,dur,ch[2],v,g*.6,att=1.5,rel=1.4,sw=BREATH)
    if 'violins' in ks: s.note('violins',at,dur,ch[3],v,g*.5,att=1.7,rel=1.5,sw=BREATH)
def theme(s,at,seq,k,v=.5,g=1,up=0,orn=.25): return s.line(k,at,[(None if q[0] is None else q[0]+up,q[1]) for q in seq],v,g,orn=orn,att=.07,rel=.3)
def title():
    s=Song(69,0,3); bars=lambda n:n*3; s=Song(69,(4+16+16+4)*3*60/69+1,3,7)
    for b in range(4): arp(s,bars(b),HA[0] if b<2 else HB[7],.32+.04*b,.9)
    s.note('bass',0,12,38,.3,.8,att=2,rel=2); s.note('cello',3,9,50,.3,.6,att=2.5,rel=1.5)
    t=bars(4); [arp(s,t+3*i,c,.42) for i,c in enumerate(HA+HB)]; theme(s,t,TA,'trec',.6,1.0); theme(s,t+24,TB,'trec',.6,1.0)
    for i,c in enumerate(HA+HB):
        if i%1==0: s.note('cello',t+3*i,3,c[0],.35,.62,att=.35,rel=.7); s.note('viola',t+3*i,3,c[2],.3,.36,att=.6,rel=.8)
    t=bars(20); [arp(s,t+3*i,c,.5,.85) for i,c in enumerate(HA+HB)]
    for i,c in enumerate(HA+HB): s.note('bass',t+3*i,3,c[0]-12,.5,.85,att=.12,rel=.6); s.note('cello',t+3*i,3,c[1],.5,.6,att=.25,rel=.6); s.note('viola',t+3*i,3,c[2],.5,.55,att=.3,rel=.7)
    theme(s,t,TA,'violins',.7,.85); theme(s,t,TA,'violin',.7,.5); theme(s,t+24,TB,'violins',.9,.95); theme(s,t+24,TB,'violin',.9,.55); theme(s,t+24,TB,'horn',.7,.75,-12,0)
    d=[smp(BD+f'bassdrum_hit_{q}.wav') for q in('mp1','mf1','f')]; fd=[smp(FD+f'HDrumL_Hit_v{v}_rr{r}_Sum.wav') for v in(2,3) for r in(1,2)]
    for i in range(16): s.drum(d[0 if i<8 else 1],t+3*i,.55 if i<8 else .8,.05); s.drum(fd[i%2],t+3*i+2,.22,-.15); (i>=8 and s.drum(fd[2+i%2],t+3*i+1.5,.2,.2))
    s.drum(smp(BD+'bassdrum_roll_mf.wav'),t+21,.25,0); t=bars(36)
    for b in range(3): arp(s,t+3*b,HB[7],.4-.08*b,.9)
    s.chord('cello',t,8,(50,57),.35,.6,att=.3,rel=3); s.note('bass',t,8,38,.4,.8,rel=3); s.note('harp',t+9,5,38,.5,1); s.note('harp',t+9.1,5,50,.4,.9); s.note('harp',t+9.2,5,62,.35,.8); save('m_title',s.mix(3.2,1.2,lufs=-19))
def day1(): # first light: harp and a cello that answers
    s=Song(63,94,11,7); P=[HA[0],HA[2],HA[4],HA[6],HB[1],HB[2],HA[0],HA[6]]; mel=[(A4,1.5),(G4,.5),(F4,1),(E4,3),(None,1),(G4,1),(A4,1),(D4,3),(None,1),(D5,1.5),(C5,.5),(A4,1),(B4,3),(G4,1),(F4,1),(E4,1),(D4,4),(None,2)]
    for r in range(4):
        for i,c in enumerate(P):
            t=r*24+3*i
            if r==0 and i>5 or r==3 and i>4: s.note('harp',t,3,c[0],.35,.9); continue
            arp(s,t,c,.34+.05*(r%2),.95,(0,2,3,1,3,2) if r%2 else (0,1,3,2),.5 if r%2 else .75)
    s.line('cello',24,[(m and m-12,d) for m,d in mel],.55,.95,orn=.15,att=.12); s.line('trec',48,mel,.5,.7,orn=.3); s.line('cello',48,[(50,6),(48,6),(53,6),(50,6)],.3,.6,att=.8,rel=1.2); s.line('violin',74,[(D5,4),(E5,2),(A4,6),(None,1)],.3,.4,att=.5,rel=1.5); save('m_day1',s.mix(2.8,1.1,lufs=-21))
def day2(): # white plain: two recorders over open strings
    s=Song(56,100,12,7)
    for i,(a,b,c) in enumerate([(38,50,57),(36,48,55),(41,53,57),(43,50,55),(38,50,57),(36,48,60),(45,52,57),(38,50,57)]): t=i*12*56/60/1.0*60/56*1.0; t=i*11.6; s.note('bass',t,11,a,.3,.75,att=2,rel=2.5,sw=BREATH); s.note('cello',t+.5,11,b,.3,.55,att=2.4,rel=2.5,sw=BREATH); s.note('viola',t+1,10.5,c,.25,.42,att=2.6,rel=2.6,sw=BREATH)
    m1=[(D4,2),(E4,1),(G4,1),(A4,4),(None,2),(G4,1),(E4,1),(F4,1),(D4,5),(None,3)]; m2=[(A4,2),(C5,1),(B4,1),(G4,4),(None,2),(A4,1),(B4,1),(C5,1),(A4,5),(None,3)]
    s.line('brec',8,m1,.5,.95,orn=.3); s.line('trec',31,m2,.5,.75,orn=.3); s.line('brec',31+2,[(D4,6),(B4-12,6),(A4-12,8)],.4,.6); s.line('trec',55,m1,.5,.7,orn=.4); s.line('brec',56,[(m and m-5,d) for m,d in m1],.4,.6); s.line('violin',72,[(A4,3),(D5,5),(None,1),(C5,2),(A4,6)],.3,.42,att=.4,rel=1.5)
    for t in(4,27,51,66,84): [s.note('harp',t+i*.4,3,m,.3,.7) for i,m in enumerate((62,69,74,76)[:3+int(s.R.random()*2)])]
    save('m_day2',s.mix(3.4,1.3,lufs=-21.5))
def fiddle(): # a springar: the third beat short, the fiddle over its own strings
    s=Song(118,58,13,4); s.scale={2,4,6,7,9,11,1}; P1=[(A4,1),(B4,.5),(Cs5,.5),(D5,.9),(Cs5,.5),(B4,.5),(A4,1),(B4,.4),(A4,.5),(Fs4,1.5),(E4,.5),(Fs4,1),(G4,.5),(A4,.5),(B4,.5),(Cs5,.5),(D5,1),(A4,1),(D5,1.9),(None,.1)]; P2=[(D5,1),(E5,.5),(Fs5,.5),(E5,.9),(D5,.5),(Cs5,.5),(D5,1),(B4,.4),(A4,.5),(B4,1),(G4,.5),(A4,.5),(Fs4,.9),(E4,.5),(Fs4,.5),(A4,1),(E4,.9),(D4,2.9),(None,.1)]
    t=2
    for r,p in enumerate((P1,P1,P2,P2,P1,P2)):
        n=s.line('violin',t,p,.7,1,leg=.03,orn=.35,att=.018,rel=.09); q=t
        while q<n-.4: s.note('violin',q,1.5,57 if r%2 else 62,.5,.34,att=.04,rel=.2); s.note('viola',q,1.4,50,.4,.3,att=.05,rel=.2); q+=1.5
        if r>1:
            q=t
            while q<n-.4: s.note('cspic',q,.7,38+12*0+0,.6,.6); s.note('harp',q+1,1.2,62,.4,.5); s.note('harp',q+1,1.2,66,.4,.45); s.note('harp',q+2,1.2,69,.35,.45); q+=2.95
        t=n
    fd=[smp(FD+f'HDrumS_HitMuted_v{v}_rr{r}_Sum.wav') for v in(2,3) for r in(1,2)]; q=2+2*17
    while q<t: s.drum(fd[2],q,.3,.1,wet=.2); s.drum(fd[0],q+1.9,.18,.1,wet=.2); q+=2.95
    s.chord('violin',t,3,(62,69),.6,.6); y=s.mix(1.5,.6,lufs=-20); save('m_fiddle',y[:int((t*s.b+4)*SR)])
def night1(): # under the lights
    s=Song(50,112,14,8)
    for i,(ch) in enumerate([(50,57,64,69),(48,55,64,71),(53,60,64,69),(50,57,62,69),(46,53,62,69),(48,55,64,67),(50,57,64,69)]): t=i*13; [s.note(k,t+.6*j,13.5,m+(12 if k!='cello' else 0),.12,g,att=3,rel=3.5,sw=BREATH) for j,(k,m,g) in enumerate((('cello',ch[0],.7),('viola',ch[1],.4),('violins',ch[2],.34),('violins',ch[3],.3)))]
    for t,m in((4,76),(17,74),(29,81),(43,76),(56,77),(70,79),(82,74)): s.note('vibow',t,9,m,.4,.55,att=.8,rel=3)
    for i,(t,m) in enumerate([(8,74),(8.9,81),(9.8,86),(22,76),(22.9,79),(34,72),(35,81),(36,88),(48,74),(49,77),(61,69),(62,74),(63,81),(75,76),(76,83),(86,74),(87,81)]): s.note('chime' if i%3==0 else 'harp',t,5,m,.3,.62)
    s.line('trec',38,[(E5,3),(D5,1),(A4,5),(None,3),(C5,2),(B4,2),(G4,1),(A4,7)],.4,.42,att=.2,rel=1,orn=.2); save('m_night1',s.mix(4.6,1.6,lufs=-22))
def night2(): # the long dark
    s=Song(48,104,15,8)
    for i,(a,b) in enumerate([(38,45),(36,43),(38,45),(34,41),(33,45),(38,45)]): t=i*13.6; s.note('bass',t,14,a,.3,1,att=3,rel=3,sw=BREATH); s.note('cello',t+1,13,b+(12 if i%2 else 0),.2,.6,att=3.5,rel=3,sw=SWELL); s.note('btrem' if False else 'viola',t+5,8,b+24+(1 if i==3 else 0),.12,.26,att=3,rel=3,sw=SWELL)
    s.line('brec',10,[(57,3),(60,1),(59,2),(55,1),(57,6),(None,4),(62,3),(60,1),(57,2),(53,2),(52,6),(None,5),(57,2),(59,1),(60,2),(57,1),(50,8)],.5,.85,orn=.3,att=.12,rel=.6)
    for t,m in((3,50),(20,45),(34,50),(47,46),(61,45),(74,50)): s.note('harp',t,6,m-12,.5,.9); s.note('harp',t+.06,6,m,.4,.7)
    for t,d in((14,12),(41,12),(68,12)): s.note('throat',t,d,38,.4,.42,att=3,rel=3,sw=SWELL)
    s.note('horn',58,7,50,.1,.5,att=1.5,rel=2.5,sw=SWELL); s.note('horn',66,8,45,.1,.5,att=1.5,rel=2.5,sw=SWELL); save('m_night2',s.mix(4.4,1.6,lufs=-22))
def cosy1(): # by the fire: a slow waltz for two harps and a bowed zither
    s=Song(84,92,16,6); s.scale={7,9,11,0,2,4,6}; G=[(43,55,59,62),(50,57,62,66),(52,59,64,67),(48,55,60,64),(43,55,59,62),(45,57,60,64),(50,57,62,66),(43,55,59,62)]; M=[(B4,2),(D5,1),(A4,2),(Fs4,1),(G4,1),(A4,1),(B4,1),(G4,3),(D5,2),(B4,1),(C5,1),(B4,1),(A4,1),(Fs4,2),(A4,1),(G4,3)]; M2=[(D5,1),(E5,1),(Fs5,1),(D5,2),(A4,1),(B4,2),(E5,1),(E5,2),(C5,1),(D5,2),(B4,1),(C5,1),(A4,1),(E4,1),(Fs4,1),(G4,1),(A4,1),(G4,3)]
    for r in range(5):
        t=2+r*24
        for i,c in enumerate(G): s.note('harp',t+3*i,2.6,c[0],.42,.95); [s.note('harp',t+3*i+1+j,1.6,m,.28,.62,hum=.02) for j in(0,1) for m in(c[1+j],c[3-j*0] if j else c[2])]
        if r in(1,4): s.line('pluck',t,[(m+0,d) for m,d in M],.5,.8); 
        if r==2: s.line('trec',t,M2,.5,.7,orn=.3)
        if r==3: s.line('psalt',t,[(m if m>=69 else m+12,d) for m,d in M],.4,.42,att=.08,rel=.5)
        if r==0: s.line('harp',t,M,.5,.85)
        if r>=2: [s.note('cello',t+3*i,3,c[0]+(12 if c[0]<45 else 0),.25,.5,att=.4,rel=.9) for i,c in enumerate(G)]
    save('m_cosy1',s.mix(1.6,.6,wetg=.8,lufs=-21))
def cosy2(): # half asleep
    s=Song(58,82,17,7); s.scale={2,4,6,7,9,11,1}; P=[(50,57,62,66),(47,54,62,66),(43,55,59,62),(45,57,61,64)]*4; M=[(Fs4,2),(A4,1),(B4,3),(A4,2),(Fs4,1),(E4,3),(Fs4,2),(A4,1),(D5,3),(B4,1),(A4,1),(Fs4,1),(E4,3)]
    for i,c in enumerate(P): t=1+3*i*1.5; arp(s,t,c,.3,.9,(0,2,1,3,2,3),.75)
    s.line('harp',19,[(m+12,d*1.5) for m,d in M],.42,.75); s.line('brec',55-18,[(m,d*1.5) for m,d in M],.4,.55,orn=.2,att=.15,rel=.7); [s.note('cello',19+i*4.5,4.6,c[0],.18,.5,att=1.2,rel=1.5,sw=BREATH) for i,c in enumerate(P[4:14])]; save('m_cosy2',s.mix(2.2,.8,lufs=-22))
def storm():
    s=Song(60,84,18,7); bd=[smp(BD+f'bassdrum_hit_{q}.wav') for q in('mp1','mp2','mf1','mf2')]; ro=smp(BD+'bassdrum_roll_mp.wav')
    for i,(a,b,c) in enumerate([(38,50,57),(38,53,58),(36,51,55),(38,50,56),(34,50,53),(36,48,55),(38,50,57)]): t=i*11.5; s.note('bass',t,12,a,.5,.95,att=1.5,rel=2,sw=BREATH); s.note('ctrem',t+.4,11.5,b,.4,.5,att=2,rel=2,sw=SWELL); s.note('vtrem',t+2,9,c+12,.3,.4,att=2,rel=2,sw=SWELL); s.note('ntrem',t+4,7,c+24,.3,.26,att=2,rel=2,sw=SWELL)
    for i in range(20): t=i*4; s.drum(bd[i%4],t,.75,.1); s.drum(bd[(i+1)%4],t+.42,.4,.1)
    for t in(8,31,54,70): s.drum(ro,t,.35,-.1)
    s.line('horn',22,[(50,3),(53,1),(52,4),(None,3),(50,3),(48,1),(45,6)],.4,.75,att=.3,rel=1); s.line('horn',56,[(57,3),(56,1),(53,4),(None,2),(50,8)],.5,.8,att=.3,rel=1); save('m_storm',s.mix(3.4,1.3,lufs=-20))
def stingers():
    s=Song(72,9,20,4); [s.note('harp',i*.33,4,m,.6,.9) for i,m in enumerate((50,57,62,66,69,74,78,81))]; s.chord('horn',2,5,(50,57,62,66),.7,.6,att=.15,rel=1.5,sw=SWELL); s.chord('violins',2,6,(74,78,81),.6,.5,att=.5,rel=2,sw=SWELL); s.note('bass',2,6,38,.6,.8,rel=2); s.drum(smp(BD+'bassdrum_hit_f.wav'),2,.8); s.drum(smp(A+'VSCO 1 Percussion/varMetal/Cymbals/susp/'+'susp_hit_softmall_roll2_cresc.wav'),2,.1); save('s_triumph',s.mix(3.4,1.3,lufs=-18))
    s=Song(60,7,21,4); s.chord('cello',0,6,(50,53),.4,.7,att=.4,rel=3,sw=SWELL); s.note('bass',0,7,38,.6,1,att=.2,rel=3); s.line('brec',1,[(57,1.5),(53,1),(52,1),(50,3)],.5,.8,rel=1.2); s.note('harp',0,5,38,.6,1); save('s_death',s.mix(4,1.4,lufs=-19))
    s=Song(66,12,22,5); th=[(D5,1.4),(E5,.7),(F5,1.4),(G5,.7),(A5,4)]; s.line('violins',1,th,.8,.9,att=.12,rel=1.2); s.line('horn',1,[(m-12,d) for m,d in th],.7,.9,att=.12,rel=1.2); [s.chord('viola',t,d,c,.6,.5,att=.3,rel=1) for t,d,c in((0,3,(62,65,69)),(3,2.2,(64,67,72)),(5.2,5,(66,69,74)))]; [s.note('cello',t,d,c,.6,.8,att=.2,rel=1) for t,d,c in((0,3,50),(3,2.2,48),(5.2,5,50))]; s.note('bass',5.2,5,38,.7,.9,rel=1.5); [s.note('harp',5.2+i*.16,4,m,.6,.6) for i,m in enumerate((62,66,69,74,78,81,86))]; s.drum(smp(BD+'bassdrum_roll_mf.wav'),3.4,.35); s.drum(smp(BD+'bassdrum_hit_ff.wav'),5.2,.9); save('s_dawn',s.mix(3.4,1.3,lufs=-18))
    s=Song(90,3,23,3); [s.note('harp',i*.22,2.5,m,.6,.9) for i,m in enumerate((62,69,74,78))]; s.note('chime',.66,3,86,.5,.5); save('s_goal',s.mix(1.8,.8,lufs=-19)); s=Song(90,4,24,4); [s.note('harp',i*.16,3,m,.6,.9) for i,m in enumerate((62,66,69,74,78,81))]; s.chord('violins',.8,2.4,(74,78),.4,.5,att=.3,rel=1.2,sw=SWELL); s.note('horn',.8,2.4,62,.3,.5,att=.3,rel=1); save('s_level',s.mix(2.4,1,lufs=-19)); s=Song(60,6,25,5); s.note('vibow',0,5,74,.5,.8,att=.2,rel=2); [s.note('chime',.2+i*.35,4,m,.4,.7) for i,m in enumerate((74,77,81,88))]; s.note('cello',0,4,50,.3,.6,att=.5,rel=2); save('s_rune',s.mix(4,1.5,lufs=-20))
ALL=[title,day1,day2,fiddle,night1,night2,cosy1,cosy2,storm,stingers]
def go(i): ALL[i]()
if __name__=='__main__':
    for k in T: Inst(*T[k])
    w=[int(a) for a in sys.argv[1:]] or range(len(ALL))
    with ProcessPoolExecutor(4) as p: list(p.map(go,w))
