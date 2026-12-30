from PIL import Image,ImageDraw,ImageFont; import numpy as np, math
W,H,S=315,410,2; w,h=W*S,H*S; F=lambda z:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf',z)
RED,BLK=(190,24,24),(24,20,20)
def suit(d,k,x,y,r):
    c=RED if k in(0,1) else BLK
    if k==0: d.polygon([(x+r*1.0*math.sin(t)**3,y-r*(.8125*math.cos(t)-.3125*math.cos(2*t)-.125*math.cos(3*t)-.0625*math.cos(4*t))) for t in np.linspace(0,2*math.pi,50)],fill=c)
    elif k==1: d.polygon([(x,y-r),(x+r*.75,y),(x,y+r),(x-r*.75,y)],fill=c)
    elif k==2: [d.ellipse((x+a*r-r*.46,y+b*r-r*.46,x+a*r+r*.46,y+b*r+r*.46),fill=c) for a,b in((0,-.45),(-.5,.2),(.5,.2))]; d.polygon([(x-r*.1,y),(x+r*.1,y),(x+r*.35,y+r),(x-r*.35,y+r)],fill=c)
    else: d.polygon([(x+r*math.sin(t)**3,y-r*.12+r*(.8125*math.cos(t)-.3125*math.cos(2*t)-.125*math.cos(3*t)-.0625*math.cos(4*t))*.92) for t in np.linspace(0,2*math.pi,50)],fill=c); d.polygon([(x-r*.08,y),(x+r*.08,y),(x+r*.35,y+r),(x-r*.35,y+r)],fill=c)
def face(d,kind,x,y,r):
    K=(24,18,16); L=int(r*.06)
    e=lambda cx,cy,a,b,f,o=K:d.ellipse((x+cx*r-a*r,y+cy*r-b*r,x+cx*r+a*r,y+cy*r+b*r),fill=f,outline=o,width=L if o else 0)
    p=lambda q,f:(d.polygon([(x+a*r,y+b*r) for a,b in q],fill=f),d.line([(x+a*r,y+b*r) for a,b in q+q[:1]],fill=K,width=L))
    if kind=='K':      # the boar with a crown
        [p([(s*.55,-.55),(s*1.0,-1.0),(s*.9,-.2)],(96,62,42)) for s in(-1,1)]; e(0,0,.85,.9,(112,74,50)); p([(-.62,-.72),(-.7,-1.42),(-.32,-1.02),(0,-1.5),(.32,-1.02),(.7,-1.42),(.62,-.72)],(226,176,60)); e(0,.42,.42,.3,(196,130,112)); [e(s*.16,.42,.07,.1,K,None) for s in(-1,1)]; [p([(s*.42,.62),(s*.62,.1),(s*.6,.62)],(240,234,214)) for s in(-1,1)]; [e(s*.34,-.16,.14,.12,(240,220,90)) for s in(-1,1)]; [e(s*.32,-.15,.05,.09,K,None) for s in(-1,1)]; [d.line([(x+s*.62*r,y-.5*r),(x+s*.16*r,y-.28*r)],fill=K,width=L*2) for s in(-1,1)]
    elif kind=='Q':    # a pig with make-up
        [p([(s*.45,-.6),(s*.95,-.95),(s*.88,-.2)],(236,150,160)) for s in(-1,1)]; e(0,0,.82,.88,(246,176,184)); e(0,.22,.34,.24,(228,130,146)); [e(s*.13,.22,.06,.09,K,None) for s in(-1,1)]; [e(s*.36,-.2,.17,.17,(250,250,250)) for s in(-1,1)]; [e(s*.34,-.17,.08,.1,(60,90,170),None) for s in(-1,1)]; [d.line([(x+s*(.36+.18*math.cos(a))*r,y+(-.2-.18*math.sin(a))*r),(x+s*(.36+.32*math.cos(a))*r,y+(-.2-.34*math.sin(a))*r)],fill=K,width=L) for s in(-1,1) for a in(.5,1.0,1.5)]; p([(-.3,.6),(-.1,.5),(0,.56),(.1,.5),(.3,.6),(0,.78)],(200,20,40)); [e(s*.62,.16,.13,.1,(240,110,130),None) for s in(-1,1)]; p([(-.3,-1.0),(-.62,-1.2),(-.62,-.78),(0,-.95),(.62,-.78),(.62,-1.2),(.3,-1.0),(0,-.92)],(200,30,60))
    else:              # the monster with its party hat
        p([(-.34,-.72),(.3,-.8),(.02,-1.6)],(200,40,40)); e(.02,-1.6,.12,.12,(244,240,226)); e(0,0,.72,.92,(206,204,192)); [d.line([(x+a*r,y-.8*r),(x+(a*1.5)*r,y+.6*r)],fill=K,width=L*2) for a in(-.52,-.6,.52,.6)]; [e(s*.28,-.18,.2,.24,K,None) for s in(-1,1)]; [e(s*.26,-.16,.05,.05,(230,40,30),None) for s in(-1,1)]; p([(-.4,.3),(.4,.3),(.26,.72),(-.26,.72)],(30,8,8)); [p([(a,.3),(a+.12,.3),(a+.06,.46)],(240,236,220)) for a in(-.36,-.2,-.05,.1,.24)]
PIP={2:[(0,-1),(0,1)],3:[(0,-1),(0,0),(0,1)],4:[(-1,-1),(1,-1),(-1,1),(1,1)]}; PIP[5]=PIP[4]+[(0,0)]; PIP[6]=PIP[4]+[(-1,0),(1,0)]; PIP[7]=PIP[6]+[(0,-.5)]; PIP[8]=PIP[7]+[(0,.5)]; PIP[9]=PIP[4]+[(-1,-.34),(1,-.34),(-1,.34),(1,.34),(0,0)]; PIP[10]=PIP[4]+[(-1,-.34),(1,-.34),(-1,.34),(1,.34),(0,-.67),(0,.67)]
def base(): i=Image.new('RGB',(w,h),(196,186,160)); d=ImageDraw.Draw(i); d.rounded_rectangle((8,8,w-9,h-9),40,(236,228,204),(70,56,44),6); return i,d
N=['A','2','3','4','5','6','7','8','9','10','J','Q','K']
def card(v,k):
    i,d=base(); c=RED if k in(0,1) else BLK
    d.text((72,78),N[v],font=F(112 if v!=9 else 92),fill=c,anchor='mm'); suit(d,k,72,176,34); q=i.crop((14,14,136,226)).rotate(180); i.paste(q,(w-137,h-227)); d=ImageDraw.Draw(i)
    if v==0: suit(d,k,w/2,h/2,150); [d.ellipse((w/2+s*46-20,h/2-46,w/2+s*46+20,h/2-6),fill=(250,250,240)) for s in(-1,1)]; [d.ellipse((w/2+s*46-8,h/2-30,w/2+s*46+8,h/2-12),fill=(10,10,10)) for s in(-1,1)]
    elif v<10: [suit(d,k,w/2+a*108,h/2+b*230,50) for a,b in PIP[v+1]]
    else: d.rounded_rectangle((140,150,w-141,h-151),24,(214,196,150),(70,56,44),5); face(d,N[v],w/2,h/2+50,150)
    return i
def back():
    i,d=base(); d.rounded_rectangle((36,36,w-37,h-37),26,(120,20,24),(70,10,12),6); [d.line([(x,40),(x+h,40+h)],fill=(150,40,42),width=8) for x in range(-h,w,56)]; [d.line([(x,40),(x-h,40+h)],fill=(150,40,42),width=8) for x in range(0,w+h,56)]
    m=Image.new('L',(w,h)); ImageDraw.Draw(m).rounded_rectangle((36,36,w-37,h-37),26,255); b,_=base(); b.paste(i,(0,0),m); d=ImageDraw.Draw(b); d.rounded_rectangle((36,36,w-37,h-37),26,None,(226,176,60),8); d.ellipse((w/2-150,h/2-150,w/2+150,h/2+150),fill=(226,176,60),outline=(70,10,12),width=8); face(d,'K',w/2,h/2+30,92); return b
at=Image.new('RGB',(W*13,H*5),(120,20,24))
for k in range(4):
    for v in range(13): at.paste(card(v,k).resize((W,H),Image.LANCZOS),(v*W,k*H))
[at.paste(back().resize((W,H),Image.LANCZOS),(v*W,4*H)) for v in range(13)]
at.resize((2048,2048),Image.LANCZOS).save('out/T_Cards.png'); at.crop((W*8,0,W*13,H*5)).resize((800,1041)).save('/tmp/a/cards.png')
