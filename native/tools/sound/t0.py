import sys; sys.path.insert(0,'work')
from inst import *
from concurrent.futures import ProcessPoolExecutor
def v(n): m=re.search(r'_v(\d)',n); return (int(m[1])-1)/2 if m else 1
def vf(n): return 1 if '_f.' in n else .3
T={'cello':(A+'Strings/Cello Section/susvib/*.wav',v),'bass':(A+'Strings/Solo Contrabass/SusVib/*.wav',v),'viola':(A+'Strings/Viola Section/susvib/*.wav',v),'violins':(A+'Strings/Violin Section/susVib/*.wav',v),'violin':(A+'Strings/Solo Violin/Arco Vib/*.wav',vf),'horn':(A+'Brass/F Horn/sus/*.wav',v),'harp':(B+'Chordophones/Composite Chordophones/Folk Harp/*.wav',v),'psalt':(B+'Chordophones/Zithers/Psaltery, Bowed and Plucked/LongBow/*.wav',None),'pluck':(B+'Chordophones/Zithers/Psaltery, Bowed and Plucked/Pluck/*.wav',None),'trec':(B+'Aerophones/Edge-blown Aerophones/Baroque Tenor Recorder/SusVib/*.wav',None),'brec':(B+'Aerophones/Edge-blown Aerophones/Baroque Bass Recorder/SusVib/*.wav',None),'flute':(A+'Woodwinds/Flute/susvib/*.wav',None),'tbn':(A+'Brass/Tenor Trombone/sus/*.wav',v),'tuba':(A+'Brass/Tuba/sus/*.wav',v),'cspic':(A+'Strings/Cello Section/spic/*.wav',v),'bspic':(A+'Strings/Solo Contrabass/Spic/*.wav',v),'vspic':(A+'Strings/Viola Section/spic/*.wav',v),'nspic':(A+'Strings/Violin Section/Spic/*.wav',v),'ctrem':(A+'Strings/Cello Section/trem/*.wav',v),'vtrem':(A+'Strings/Viola Section/trem/*.wav',v),'ntrem':(A+'Strings/Violin Section/Trem/*.wav',v),'btrem':(A+'Strings/Solo Contrabass/Trem/*.wav',v),'vibow':(B+'Idiophones/Struck Idiophones/Vibraphone/Bowed/*.wav',None),'chime':(B+'Idiophones/Struck Idiophones/Hand Chimes/*.wav',None)}
def one(k):
    g,f=T[k]; I=Inst(g,f)
    if not I.z: return k+' EMPTY'
    return f"{k} {len(I.z)} range {min(z[0] for z in I.z)}-{max(z[0] for z in I.z)} cents {np.round([1200*np.log2(z[1]/(440*2**((z[0]-69)/12))) for z in I.z][::max(1,len(I.z)//10)]).astype(int).tolist()} oct {sorted({z[0]-(pc(z[4])[0]+12*(pc(z[4])[1]+1)) for z in I.z})} len {np.median([len(z[3]) for z in I.z])/SR:.1f}"
if __name__=='__main__':
    with ProcessPoolExecutor(4) as p:
        for r in p.map(one,T): print(r)
