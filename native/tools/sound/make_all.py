from final import *
from concurrent.futures import ProcessPoolExecutor
BAN=json.load(open('work/ban.json')) if os.path.exists('work/ban.json') else {}
FORCE=json.load(open('work/force.json')) if os.path.exists('work/force.json') else {}
SPECIAL=dict(heavystep=dict(fn=body(-7,.8,1.4)),slam=dict(fn=lambda x:mix((x,0,1),(lp(pit(x,-9),260)[:int(2.4*SR)],0,.7))),rockfall=dict(semi=-2),treefall=dict(clean=False),body_snow=dict(fn=lambda x:lp(x,3200)),snowgrab=dict(k=4),quake=dict(fn=lambda x:lp(x,900)),blunt=dict(fn=lambda x:mix((x,0,1),(lp(pit(x,-6),500)[:int(.4*SR)],0,.6))),flesh=dict(k=7),st_ice=dict(semi=2),icesong=dict(clean=False),bow=dict(k=6),shield=dict(k=5),thunder=dict(clean=False),bell=dict(semi=-2),sw_giant=dict(semi=-5),gust=dict(clean=False),steam=dict(clean=False),craft=dict(k=5))
PL=[n for n,v in ALL.items() if v[4]!='bed' and not n.startswith('v_')]
SING=dict(v_howl='v_howl',v_dog_bark='v_dog_bark',v_purr='v_purr',v_bird='v_bird',v_crow='v_crow',v_owl='v_owl',v_woodpecker='v_woodpecker',v_duck='v_duck',v_swan='v_swan',v_grouse='v_grouse',v_hen='v_hen',v_eagle='v_eagle',v_man_gasp='v_man_gasp',v_woman_gasp='v_woman_gasp',v_goat='v_goat',v_sheep='v_sheep',v_stag='v_stag')
SP=dict(v_moose=('v_bull',-3,4),v_seal=('v_seal',0,4),v_squirrel=('v_squirrel',0,3),v_foxcall=('v_foxcall',0,4),v_ghost=('v_ghost',-2,4),v_bug=('v_bug',0,4),v_pig=('v_boar',0,5))
TH=dict(man=(['v_man_hurt'],),woman=(['v_woman_hurt'],),wolf=(['v_wolf'],),dog=(['v_dog_bark',('v_wolf',3)],),fox=(['v_foxcall',('v_cat',2)],),bear=(['v_bear'],),bull=(['v_bull'],),deer=(['v_stag'],),horse=(['v_horse'],),goat=(['v_goat'],),sheep=(['v_sheep'],),boar=(['v_boar'],),cat=(['v_cat'],),small=(['v_small','v_squirrel'],),seal=(['v_seal'],),walrus=(['v_seal',('v_bull',-3)],-3),bird=(['v_eagle',('v_crow',-4)],-3),bug=(['v_bug',('v_cat',5)],0,lambda x:mix((x,0,1),(pit(x,-9)[:len(x)],.006,.6))),troll=(['v_troll',('v_bear',-3)],-2,body(-9,.7,1.5)),giant=(['v_troll',('v_bear',-3)],-7,body(-12,.9,1.7)),ghost=(['v_ghost'],-3,misty),witch=(['v_witch'],0,double(-5,.5,.02)),wyrm=(['v_dragon',('v_cat',-9)],-3,body(-8,.7,1.5)),deep=(['v_bull',('v_dragon',-6)],-12,body(-9,.9,1.6)),fire=(['v_dragon'],-4,None))
def job(j):
    k,n=j; ban=BAN.get(n,[])
    try:
        if k=='p': plain(n,ban,**SPECIAL.get(n,{}))
        elif k=='s': plain(n,ban)
        elif k=='x':
            src,semi,c=SP[n]; l=pick(src,BAN.get(src,[])); SET[n]=(-13,3,50); ALL[n]=ALL[src]; plain(n,semi=semi,only=l[:c],fn=misty if n=='v_ghost' else None)
        elif k=='t': a=TH[n]; throat(n,a[0],sum((BAN.get(q if isinstance(q,str) else q[0],[]) for q in a[0]),[]),a[1] if len(a)>1 else 0,a[2] if len(a)>2 else None)
        elif k=='b': bedof(n,**BED.get(n,{}))
    except Exception as e: import traceback; traceback.print_exc(); print('FAILED',j,e)
    return USED
BED=dict(bed_wind_open=dict(k=2),bed_wind_trees=dict(k=2),bed_gale=dict(k=2),bed_wind_house=dict(k=1),bed_night=dict(top=5000),bed_room=dict(top=2500),bed_stove=dict(top=4200),bed_fire_big=dict(k=2),bed_fire=dict(k=1),bed_cave=dict(k=1))
if __name__=='__main__':
    w=set(sys.argv[1:]); J=[('p',n) for n in PL]+[('s',n) for n in SING]+[('x',n) for n in SP]+[('t',n) for n in TH]+[('b',n) for n in ALL if ALL[n][4]=='bed']; J=[j for j in J if not w or j[1] in w or j[0]+':' in w]
    with ProcessPoolExecutor(4) as p:
        for u in p.map(job,J):
            for k,v in u.items(): USED[k]=v
    save(); print(len(J),'jobs')
