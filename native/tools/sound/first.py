from bank import *
E0={}
for p in sorted(glob.glob('work/e0_?/*.wav')): n=re.sub(r'[-_]?\d+$','',os.path.basename(p)[:-4]); E0.setdefault(n,[]).append(p)
g=lambda n:[rd(p) for p in E0.get(n,[])]
SAME='st_snow st_deep st_ice st_wood st_grass st_gravel st_stone st_mud st_leaves st_twigs st_wade swim ski clomp creak cloth paw hoof heavystep chop crackwood treefall nail anvil grind brush plank rockfall earth shovel ignite match whoosh_fire logfall logknock sizzle flip stir pour eat sip plate pick drop coins page lidopen lidshut ironopen ironshut basket dooropen doorshut latch flesh blade blunt punch bone shell icehit shield pan sw_light sw_heavy sw_blade sw_giant slam bow draw nock crossbow gun arrowhit thunder quake glassbreak watercrash plop gust steam v_dog_bark v_goat v_sheep v_purr v_pig v_owl v_crow v_duck v_hen v_bird flap heart icecrack beam'.split()
AL=dict(pierce='blade',rockhit='rockhit',pebbles='st_gravel',craft='cloth',rubble='rockfall',body_snow='st_deep',trap='clash',rope='creak',snowgrab='st_snow',scratch='brush',sniff='v_pant',embers='ignite',whisk='st_leaves',branch='crackwood',twig='twig',swordring='clash',grab='pick',gear='coins',tele='gust',v_howl='v_wolf_howl',v_foxcall='v_puppy',v_moose='v_cow',v_stag='v_cow',v_swan='v_geese',v_grouse='v_hen',v_eagle='v_crow',v_squirrel='v_monkey',v_seal='v_pig',v_woodpecker='nock',v_man_gasp='v_gasp',v_woman_gasp='v_gasp',icesong='icecrack',radio='gust',bell='anvil')
def go():
    for n in SAME: takes(n,g(n)) if g(n) else print('none',n)
    for n,s in AL.items(): takes(n,g(s)) if g(s) else print('none',n,s)
    # throats, for now from the same few animals
    src=dict(man='v_gasp',woman='v_gasp',wolf='v_dog_bark',dog='v_dog_bark',fox='v_puppy',bear='v_bear',bull='v_cow',deer='v_goat',horse='v_horse',goat='v_goat',sheep='v_sheep',boar='v_pig',cat='v_cat',small='v_monkey',seal='v_pig',walrus='v_lion',troll='v_lion',giant='v_eleph',ghost='v_wolf_howl',witch='v_monkey',wyrm='v_lion',deep='v_eleph',fire='v_lion',bird='v_crow',bug='v_cat'); sh=dict(wolf=-5,seal=-2,walrus=-4,troll=-6,giant=-12,ghost=-7,wyrm=-7,deep=-16,fire=-5,boar=-3)
    for k,s in src.items():
        l=g(s)
        for w,p in dict(attack=1,pain=3,roar=-1,death=-3,growl=-4).items(): takes(f'v_{k}_{w}',[pit(x,sh.get(k,0)+p) for x in l[:2]],tail=2.4)
    takes('v_ghost',[pit(x,-6) for x in g('v_wolf_howl')[:2]]); takes('v_bug',[pit(x,5) for x in g('v_cat')[:2]])
    beds()
def beds():
    for n,t in dict(bed_wind_open=20,bed_wind_trees=20,bed_gale=20,bed_wind_house=20,bed_night=20,bed_shore=20,bed_river=16,bed_room=16,bed_fire=16,bed_fire_big=16,bed_stove=16,bed_fry=5,bed_boil=12,bed_steam=12).items():
        if E0.get(n): x=rd(E0[n][0],mono=False); x=np.repeat(x,2,1) if x.shape[1]==1 else x; bed(n,x,t)
def bed(n,x,t,L=-24):
    import pyloudnorm as pl; clear(n); y=loop(hp(x,25),t,min(1.5,t*.12)); y=y*10**((L-pl.Meter(SR).integrated_loudness(y))/20); m=np.abs(y).max(); y=y if m<.95 else np.tanh(y*.95/.95)*.95; put(n,0,y,.4)
def music():
    for p in sorted(glob.glob('work/out/*.wav')):
        n=os.path.basename(p)[:-4]; x,r=sf.read(p,dtype='float32'); clear(n)
        if n[:2]=='m_': f=int(2.5*SR); x[-f:]*=np.linspace(1,0,f)[:,None]**1.5
        put(n,0,x,.45 if n[0]!='w' else .42)
def ui():
    from band import inst,shift,smp,A,B; BD=B+'Membranophones/Struck Membranophones/Bass Drum 2/'
    def nt(k,mid,v=.6,dur=1.2):
        I=inst(k); z=min(I.z,key=lambda z:abs(z[0]-mid)+abs(z[2]-v)*3); x=shift(z[3],440*2**((mid-69)/12)/z[1]).mean(1)[:int(dur*SR)]; return fade(x,o=min(.5,dur*.6))
    H=lambda m,**k:nt('harp',m,**k); K=[rd(p) for p in E0['nock']]
    takes('u_tick',[mix((lp(k,3500),0,1),(H(62,dur=.12),0,.35)) for k in K[:3]],-16,.14); takes('u_harp',[H(m) for m in(62,65,69,72)],-16); takes('u_good',[mix((H(69),0,1),(H(74),.09,.9))],-16); takes('u_ding',[mix((H(74),0,1),(H(81),.08,.8),(nt('chime',86,dur=1),.08,.35))],-16); takes('u_no',[mix((H(57,dur=.4),0,1),(H(53,dur=.5),.11,.9))],-16); takes('u_warn',[mix((nt('cello',50,dur=.7),0,1),(nt('cello',51,dur=.7),0,.7))],-16); takes('u_got',[mix((lp(k,3000),0,.8),(H(m,dur=.35),0,.5)) for k,m in zip(K,(74,76,79))],-16,.35); takes('u_warm',[mix(*[(H(m,dur=2),i*.12,.8) for i,m in enumerate((50,57,62,66,69))])],-15); takes('u_glass',[nt('chime',m,dur=2.2) for m in(81,86,88)]+[nt('vibow',81,dur=2.2)],-16)
    takes('gong',[smp(A+'VSCO 1 Percussion/varMetal/Gong/gong_hit_f.wav').mean(1)],-13,6); takes('drumlow',[smp(BD+f'bassdrum_hit_{q}.wav').mean(1) for q in('f','mf1')]+[smp(A+'VSCO 1 Percussion/drums/other/ethnic/giant/hand/EthnicLargeHand_hit_ff_1.wav').mean(1)],-12,1.8); takes('drumhigh',[smp(B+f'Membranophones/Struck Membranophones/Frame Drum/HDrumL_Hit_v3_rr{r}_Sum.wav').mean(1) for r in(1,2)],-13,1.2); takes('horncall',[mix((nt('horn',50,1,2.8),0,1),(nt('horn',57,1,2.7),.05,.8),(nt('tbn',38,.6,2.7),0,.7))],-14); takes('warhorn',[grit(mix((nt('tbn',43,1,1.5),0,1),(nt('horn',50,1,1.5),.02,1),(nt('tbn',50,1,3),1.25,1.1),(nt('horn',57,1,3),1.25,1.2),(nt('tuba',38,1,3),1.25,.8)),1.6)],-12,5); takes('drone',[mix(*[(nt('bass',m,.6,7),0,a) for m,a in((38,1),(45,.6))],(nt('cello',50,.6,7),.3,.6),(nt('btrem',38,.8,6),.8,.5),(nt('throat',38,.6,7),.2,1.3),(nt('karg',50,.6,3),2.6,.9))],-14)
    t=np.arange(int(1.1*SR))/SR; takes('sub',[np.sin(2*np.pi*(34*t+ (92-34)/9*(1-np.exp(-9*t))))*np.exp(-t*4.2)*np.minimum(1,t/.004)],-10)
if __name__=='__main__': os.makedirs(OUT,exist_ok=True); w=sys.argv[1:] or ['go','music','ui']; [globals()[a]() for a in w]
