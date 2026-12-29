"""choices made by hand after listening, and the things nobody recorded, built from what they are made of"""
from make_all import *
O=json.load(open('work/score.json')); M={}
for l in O.values():
    for s in l: M.setdefault(s['id'],{})[(round(s['a'],2),round(s['b'],2))]=s
from pick import good
def of(ids,n,lo=.05,hi=9,per=3,kind='hit'):
    o=[]
    for i in ids:
        i=str(i); l=[dict(s,q=good(dict(s,z=min(4,s['z'])),kind)) for s in M.get(i,{}).values() if 'snr' in s and lo<=s['b']-s['a']<=hi]; l.sort(key=lambda s:-s['q']); t=[]
        for s in l:
            if all(abs(s['a']-u['a'])>.04 for u in t): t.append(s)
            if len(t)>=per: break
        o+=t
        if not t: print('  no moment in',i,R[i]['t'][:40])
    return o[:n]
def F(n,ids,k=None,lo=.05,hi=9,per=3,**kw): 
    if n not in ALL: ALL[n]=(None,None,None,n,'hit',k or 6,hi,0)
    plain(n,only=of(ids,k or ALL[n][5],lo,hi,per),**kw)
def raw(i,a,b): USED.setdefault('_',[]).append(str(i)); return hp(rd(W+f'{i}.wav',a,b),30)
RNG=np.random.default_rng(5)
def grains(x,secs,env,size=.05,dens=70,p=(0,0)): # the texture of a recording, drawn out as long as wanted
    n=int(secs*SR); y=np.zeros(n+int(.2*SR),'float32'); m=int(size*SR); w=np.hanning(m).astype('float32')
    for _ in range(int(secs*dens)):
        a=RNG.integers(0,max(1,len(x)-m)); t=RNG.random(); g=pit(x[a:a+m],RNG.uniform(*p)) if p!=(0,0) else x[a:a+m]; g=g[:m]; q=np.interp(t,[c[0] for c in env],[c[1] for c in env]); i=int(t*n); y[i:i+len(g)]+=g*w[:len(g)]*q
    return y
def comp(n,l,db=-13,f=40,mx=None,ids=()): 
    clear(n)
    for k,x in enumerate(l): x=fade(trim(hp(x,f),-46,tail=mx),o=min(.2,len(x)/SR*.35)); put(n,k,level(x,db))
    USED[n]=[str(i) for i in ids]; print(n,len(l),'built')
def one(i,k=0,lo=.05,hi=9): l=of([i],k+1,lo,hi,k+1); return trim(hp(cut(l[min(k,len(l)-1)]),30),-46)
def steps():
    F('st_snow',[231852,421022,187381,382275],8,per=3); F('creak',[268238,340212,340224,158199,219499,398746],7,per=2); F('beam',[340224,158199,95264,18068],6,per=2); 
    snow=np.concatenate([cut(s) for s in of([379207,379212,94367,231852],16,per=5)]); U=[379207,379212,94367,231852]
    comp('ski',[grains(snow,.9+.1*k,[(0,0),(.3,1),(.6,.8),(1,0)],.07,130) for k in range(4)],-18,140,ids=U); comp('shovel',[mix((grains(snow,.42,[(0,.2),(.25,1),(.8,.7),(1,0)],.045,190,(-2,2)),0,1),(cut(s),.52,.9)) for s in of([379207,379212],5,per=3)],-14,70,ids=U); comp('snowgrab',[grains(snow,.32,[(0,.1),(.3,1),(1,0)],.03,170,(1,4)) for k in range(4)],-17,140,ids=U)
    F('body_snow',[346694,346692,332661,412125],6,fn=lambda x:mix((lp(x,2600),0,1),(grains(snow,.5,[(0,1),(1,0)],.05,120),.02,.35*np.abs(x).max()/ (np.abs(snow).max()+1e-9))))
    l=pick('x_cloth'); print('x_cloth',[(s['id'],s['z'],R[s['id']]['t'][:30]) for s in l]); plain('cloth',only=(of([161415,94367],3,per=2)+l)[:7])
def work():
    st=[one(369981,k) for k in range(3)]; an=one(386117) if '386117' in M else one(434339); s2=[s for s in pick('x_stone') if s['id']!='211454']; print('x_stone',[(s['id'],s['z'],R[s['id']]['t'][:34]) for s in s2]); st+=[trim(hp(cut(s),40),-44,tail=.8) for s in s2[:6]]; ids=[369981,434339]+[s['id'] for s in s2]
    nm=lambda x:x/(np.abs(x).max()+1e-9)
    comp('rockhit',[mix((nm(pit(x,RNG.uniform(-2,1))),0,1),(hp(nm(an),2200)[:int(.35*SR)],0,.22),(lp(nm(pit(x,-9)),900)[:int(.3*SR)],0,.5)) for x in st[:7]],-13,50,.9,ids); comp('pebbles',[mix(*[(nm(pit(st[RNG.integers(len(st))],RNG.uniform(5,11)))[:int(.18*SR)],float(t),float(RNG.uniform(.15,.6))) for t in np.sort(RNG.random(9)*.7)]) for _ in range(4)],-16,120,1.1,ids)
    boom=one(132929,0,.5); fall=lambda n,secs:mix(*[(nm(pit(st[RNG.integers(len(st))],RNG.uniform(-12,-1)))[:int(.6*SR)],float(t),float(RNG.uniform(.25,1))) for t in np.sort(RNG.random(n)**1.4*secs)])
    comp('rockfall',[mix((nm(fall(34,1.9)),0,1),(nm(lp(boom,1400))[:int(2.4*SR)],0,.55)) for _ in range(4)],-10,28,3,ids+[132929]); comp('rubble',[nm(fall(16,1.0)) for _ in range(4)],-13,60,1.8,ids)
    cr=[one(i) for i in(352178,352185,354104,177214)]; tr=one(257650,0,.2); wd=pick('x_wood'); print('x_wood',[(s['id'],s['z'],R[s['id']]['t'][:34]) for s in wd]); lv=one(321671); br=[one(i) for i in(257652,354102,354099)]
    comp('treefall',[mix((nm(cr[k]),0,.6),(nm(tr),.25,.9),(nm(cr[k+1]),.7,.5),(nm(pit(grains(lv,1.6,[(0,.1),(.7,1),(1,.2)],.06,120),-2)),.8,.45),(nm(pit(boom,-3))[:int(1.6*SR)],2.0,.7),(nm(br[k]),2.05,.8),(nm(br[2]),2.3,.5),(nm(cut(of([346694],1)[0])),2.0,.9)) for k in(0,1)],-11,28,4.6,[352178,352185,354104,257650,321671,257652,354102,354099,132929,346694])
    F('plank',[352178,352185,178593,104003,352184,352188],6,per=1); F('drop',[389630,346692,108617],4,per=2,fn=lambda x:lp(x,4200)); F('page',[211246,382654,261403],6,per=2,hi=1.4); F('rope',[145034,351422],4,per=2); F('basket',[145034,340212],3,per=2,semi=5); F('heavystep',[174940,400997,401126,235689],5,per=2,fn=body(-5,.7,1.3)); F('slam',[366086,218483,108641,232358,80401,186932],6,per=1,**SPECIAL['slam']); F('ignite',[186932,124372,387924,181577],4,per=2); F('embers',[256642,17742,191579,316682],5,per=2,hi=2); F('flip',[413202,221788,234590],4,per=2,hi=1.2); F('craft',[84693,7974,332087],5,per=2,hi=1.4); F('scratch',[332087,104008],4,per=2)
    lt=one(145034); kn=[one(i) for i in(406277,406270,88499)]; cl=pick('x_cloth') or of([161415],2); comp('pick',[mix((nm(trim(cut(cl[k%len(cl)]),tail=.3)),0,.8),(nm(lp(kn[k%3],1800))[:int(.2*SR)],.06,.45),(nm(pit(lt,2))[:int(.16*SR)],.03,.3 if k%2 else 0)) for k in range(6)],-17,90,.45,[145034,406277,406270,88499]+[s['id'] for s in cl])
    F('lidopen',[273466,398749,390124,216881,200426],5,per=1,lo=.3,fn=lambda x:pit(x,1)[:int(1.15*SR)]); F('lidshut',[108471,433587,117643],5,per=2,hi=1.2); F('plate',[339675,209006,127200],4,per=2); F('crossbow',[219455,65734,394178],4,per=2,semi=-1); F('swordring',[326795,326838,326800,326848,68736],6,per=1); F('trap',[334683,351312],3,per=2,semi=3); ALL['x_bell']=__import__('more').X['x_bell']; b=pick('x_bell'); print('x_bell',[(s['id'],s['z'],R[s['id']]['t'][:40]) for s in b]); plain('bell',only=b[:3])
def later(): # what the listener could not name the first time
    nm=lambda x:x/(np.abs(x).max()+1e-9); snow=[trim(cut(s),-44) for s in of([379207,379212,231852],7,per=3)]; th=[one(i) for i in(346694,346692,332661)]
    comp('body_snow',[mix((nm(x),0,1),(nm(pit(snow[(k+3)%len(snow)],-3)),.05,.8),(nm(lp(th[k%3],500))[:int(.4*SR)],0,.7)) for k,x in enumerate(snow[:6])],-14,45,.9,[379207,379212,231852,346694,346692,332661])
    F('flap',[207387,330963,330965,330966,330967],5,per=1,lo=.15,hi=2.2); fire=rd(W+'400900.wav'); f2=rd(W+'17742.wav'); comp('embers',[fade(x[int(a*SR):int((a+1.1)*SR)],.05,.6) for x,a in((fire,3),(fire,9),(f2,2),(f2,6),(fire,15)) if len(x)>(a+1.2)*SR],-17,100,1.2,[400900,17742])
    kn=[one(349267,k) for k in(0,1)]+[one(i) for i in(177045,406270,406277)]; comp('logfall',[mix((nm(kn[k]),0,1),(nm(lp(pit(kn[(k+1)%5],-3),1600)),.07+.02*k,.6)) for k in range(5)],-13,60,.8,[349267,177045,406270,406277])
    F('beam',[268238,398749,340212,95264,390124],6,per=2,lo=.3,hi=4,semi=-4); F('hoof',[321974,159498,220028,321951],6,per=2,hi=.5); F('st_grass',[85603,319224,210866,353799,166510],6,per=2,hi=.7); comp('st_twigs',[one(i) for i in(354102,322415,257101,257652)],-15,90,.5,[354102,322415,257101,257652]); F('branch',[352178,352184,164472,415289],5,per=1,hi=1.6); F('draw',[145034,351422,340212],3,per=1,hi=1.4,semi=3)
def chant(): # voices from the throat, moved to the key of the drums
    import more; ALL.update(more.X); l=pick('x_throat')+pick('v_throat'); import librosa
    for s in l:
        x=cut(s); f,v,_=librosa.pyin(x[:int(6*SR)].astype('float64'),fmin=45,fmax=400,sr=SR,frame_length=4096); print(s['id'],s['z'],R[s['id']]['t'][:36],round(len(x)/SR,1),'s f0',round(float(np.nanmedian(f)),1),'voiced',round(float(np.mean(v)),2),'spread',round(float(np.nanstd(12*np.log2(f/np.nanmedian(f)))),2))
def ice(): # a sheet of ice carries the high notes ahead of the low ones: a crack far away arrives as a falling whistle
    l=[]; ids=[177214,263920,263931,267573]
    for k,i in enumerate(ids):
        x=one(i)[:int(.25*SR)]; n=int(3.2*SR); X=np.fft.rfft(np.pad(x,(0,n-len(x)))); f=np.fft.rfftfreq(n,1/SR); d=(.9+.35*k); tau=d*np.sqrt(180/np.maximum(f,60)); ph=-2*np.pi*np.cumsum(tau)*(f[1]-f[0]); y=np.fft.irfft(X*np.exp(1j*ph)*(f>120)*np.exp(-f/9000),n).astype('float32'); r=y+np.concatenate([np.zeros(int(.31*SR)),y])[:n]*.35+np.concatenate([np.zeros(int(.74*SR)),y])[:n]*.18; l.append(r)
    comp('icesong',l,-15,90,3.2,ids); F('icecrack',[177214,267573,263905,263920,263931,342546],6,per=1,hi=2.5)
def voices():
    def ex(kind,**w):
        for e,(ids,hi,semi) in w.items():
            n=f'v_{kind}_{e}'; ALL[n]=(None,None,None,n,'hit',4,hi,0); SET[n]=(-12 if e!='growl' else -15,hi,70); F(n,ids,4,per=1,lo=.12,hi=hi*1.5,semi=semi)
    ex('man',pain=([399626,404327,427972,218894,340916,344407],.8,0),attack=([218894,340916,404327,427972],.8,1),roar=([249807,402645,323079,323081,323084],2.2,0),death=([404327,166943,220289],2.0,-1),growl=([218895,218893,399626],1.4,-3))
    ex('woman',pain=([277562,220307,425782,278108,333267],.8,0),attack=([220307,278108,271242],.8,0),roar=([169811,406088,278108],2.0,0),death=([277562,169811],1.8,-2),growl=([425782,333267],1.0,-2))
    F('v_howl',[399184,399186,398430,220106,378334],4,per=1,lo=1.2,hi=8); F('v_foxcall',[415209,316915,31676,45199],4,per=1,lo=.3,hi=2,semi=2); throat('fox',['v_cat'],semi=3); throat('seal',[('v_dog_bark',-4),('v_boar',-1)],fn=lambda x:grit(x,2.2)*.6); throat('walrus',[('v_dog_bark',-8),('v_bull',-2)],fn=body(-7,.6,1.8)); F('v_seal',[386766,328728,393828],4,per=2,semi=-5,fn=lambda x:grit(x,2.4)*.6); F('v_stag',[169540,263487,263488,103428],5,per=2,lo=.5,hi=4)
def beds():
    for n,ids,k in(('bed_gale',[113173,320693],dict(L=-22)),('bed_wind_open',[400992,320693],dict(L=-25,top=3000)),('bed_wind_trees',[371719,51034],dict(L=-24)),('bed_wind_house',[26189,320693],dict(L=-24)),('bed_shore',[388970,391974],{}),('bed_room',[26189],dict(top=700,L=-28)),('bed_night',[333900],dict(top=2600,L=-28)),('bed_river',[434345,238506],{})):
        l=[max((s for s in M[str(i)].values() if 'sd' in s),key=lambda s:-s['sd'],default=None) for i in ids if str(i) in M]; l=[s for s in l if s]; 
        if not l: print('no bed',n); continue
        g=globals(); old=g['pick']; import final; final.pick=lambda *_:l; bedof(n,k=len(l),**k); final.pick=old
if __name__=='__main__':
    for a in sys.argv[1:]: globals()[a]()
    save()
