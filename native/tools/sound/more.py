import sys; sys.path.insert(0,'work'); sys.path.insert(0,'work/fsd')
import needs; from needs import *
X={
'x_bell':(r'(church|big|old|ship|tower|temple|alarm|hand).?bell|bell.*(toll|church|ring)',"Church_bell Bell",r'bicycle|bike|jingle|door|synth|phone|school|traffic|glocken','a big old bell tolling','phrase',3,4.0,26),
'x_woman':(r'(female|woman|girl).*(grunt|effort|attack|fight|hya|kiai|shout|yell|hit|die|death|warrior|battle|ouch|pain)|kiai|martial',"Human_voice Shout Yell Screaming",r'laugh|sex|orgasm|crowd|child|baby|talk|sing','a woman shouting with effort in a fight','cry',12,1.0,30),
'x_man':(r'(male|man|guy|warrior|soldier|viking).*(attack|fight|shout|yell|effort|battle|die|death|war ?cry)|war ?cry|battle ?cry',"Human_voice Shout Yell Screaming",r'laugh|sex|orgasm|crowd|child|baby|talk|sing|woman|female|girl','a man shouting with effort in a fight','cry',12,1.0,30),
'x_wood':(r'(wooden|wood).*(crate|box|creak|drop|crash|door)|crate',None,r'snare|block|guitar|synth|car','a heavy wooden crate dropped','hit',6,1.0,20),
'x_stone':(r'(stone|rock|boulder|brick|gravel|pebble).*(drop|throw|roll|scrape|grind|slid|fall|stack|drag)',None,r'water|bath|skip|car|music|guitar|splash|roll n','stones falling and knocking on each other','hit',8,1.0,24),
'x_cloth':(r'(foley|cloth|jacket|coat|fabric|leather).*(movement|rustl|handl|rub|foley|swish|mov)',None,r'zip|rip|tear|paper','clothes rustling as someone moves','hit',8,.8,20),
'x_throat':(r'didgeridoo|drone.*voice|monk|chant|throat',"Singing Human_voice Didgeridoo Wind_instrument_and_woodwind_instrument",r'reversed|synth|slash|clear|cough','men chanting a low drone','phrase',4,8.0,14),
}
needs.ALL.update(X)
if __name__=='__main__':
    g=[(v['part'],v['id']) for n in X for v in cands(n)]; open('work/fsd/get.txt','w').write('\n'.join(f'{p}/{i}' for p,i in sorted(set(g)))); print(len(set(g)))
