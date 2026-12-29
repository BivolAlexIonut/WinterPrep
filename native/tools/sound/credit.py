"""who recorded what: CREDITS-AUDIO.md for the repository, and the list the game shows"""
import json,sys,os,glob; sys.path.insert(0,'work')
R=json.load(open('work/fsd/ix.json')); U=json.load(open('work/used.json')); T=json.load(open('work/cues.json')); N='../../'
U['w_giant1']=['19519','220058']; U['w_fear1']=['19519']; U['m_night2']=['19519']; U['drone']=['19519','220058']
have={os.path.basename(p).split('.')[0] for p in glob.glob(N+'assets/sounds/*.ogg')}; ids={}
for n,l in U.items():
    if n in have:
        for i in l: ids.setdefault(i,[]).append(n)
by=[R[i] for i in ids if R[i]['k']=='by']; z=[R[i] for i in ids if R[i]['k']=='cc0']; ver=lambda u:u.rstrip('/').split('/')[-1]
def esc(s): return s.replace('|','/').replace('\n',' ').strip()
def author(l): 
    d={}; [d.setdefault(v['u'],[]).append(v) for v in l]; return sorted(d.items(),key=lambda k:k[0].lower())
o=['# Who recorded the sounds','','Every effect, animal and place in Mørketid begins as a recording of the real thing. The recordings were cut, cleaned, levelled, layered and, for creatures nobody has recorded, moved in pitch. The music was written for the game and is played by recorded instruments.','',
'- **Recordings**: [Freesound](https://freesound.org), through the dataset FSD50K by Eduardo Fonseca, Xavier Favory, Jordi Pons, Frederic Font and Xavier Serra ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). Only recordings under CC0 or CC BY are used; each keeps the licence its author gave it.','- **Instruments**: [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE) and [VCSL](https://github.com/sgossner/VCSL) by Versilian Studios and contributors, CC0 1.0.','- **Chosen and checked with** [earshot](https://github.com/Leonxlnx/earshot) by Leon Lin (MIT); some sounds are new takes from its library, which was learned from public-domain recordings.','- **Decoder**: stb_vorbis by Sean Barrett, public domain / MIT.','',f'## Creative Commons Attribution ({len(by)} recordings)','','All changed: cut, cleaned, levelled, some layered or moved in pitch.','','| Recording | By | Licence | Used in |','|---|---|---|---|']
for a,l in author(by): 
    for v in l: o.append(f"| [{esc(v['t'])}](https://freesound.org/s/{v['id']}/) | {esc(a)} | [CC BY {ver(v['lic'])}](https://creativecommons.org/licenses/by/{ver(v['lic'])}/) | {', '.join(ids[v['id']][:4])} |")
o+=['',f'## Public domain, CC0 ({len(z)} recordings)','','No credit is asked for. Thank you all the same.','','| Recording | By | Used in |','|---|---|---|']+[f"| [{esc(v['t'])}](https://freesound.org/s/{v['id']}/) | {esc(a)} | {', '.join(ids[v['id']][:4])} |" for a,l in author(z) for v in l]
open(N+'CREDITS-AUDIO.md','w').write('\n'.join(o)+'\n')
lic={}; [lic.setdefault(ver(v['lic']),[]).append(v) for v in by]
C=[{'t':'Everything you hear begins as a recording of the real thing, cut and shaped for the game. The music was written for Mørketid and is played by recorded instruments.'},{'h':'Under Creative Commons Attribution'}]
for k in sorted(lic,reverse=True): C.append({'t':f'CC BY {k} (creativecommons.org/licenses/by/{k}). From freesound.org, changed:'}); C+= [{'t':f"{a}: "+', '.join(esc(v['t'])+' (#'+v['id']+')' for v in l)} for a,l in author(lic[k])]
C+=[{'h':'Given to everyone (CC0)'},{'t':', '.join(a for a,_ in author(z))+'. Thank you.'},{'h':'And'},{'t':'Recordings from Freesound through the dataset FSD50K by E. Fonseca, X. Favory, J. Pons, F. Font and X. Serra (CC BY 4.0). Instruments from VSCO 2 Community Edition and VCSL by Versilian Studios (CC0). Chosen with earshot by Leon Lin (MIT). stb_vorbis by Sean Barrett.'}]
T['credits']=C; D=lambda v:json.dumps(v,ensure_ascii=False,separators=(', ',': ')); open(N+'data/sounds.json','w').write('{"clips": {},\n"cues": {\n'+',\n'.join('  '+D(k)+': '+D(v) for k,v in T['cues'].items())+'\n},\n"credits": [\n'+',\n'.join('  '+D(v) for v in C)+'\n]}\n'); print(len(by),'by',len(z),'cc0'); miss=[n for n in have if n not in U and n[:2] not in('m_','s_','w_','u_')]; print('from earshot or the band:',' '.join(sorted(miss)))
