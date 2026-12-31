# what to do against the boar, in three pictures. The keys are drawn by the game, at the places given by KEYS in the HUD
from PIL import Image,ImageDraw,ImageFont,ImageFilter; import numpy as np, math
S=3; W,H=1536,512; INK=(22,14,12,255); CR=(242,230,200,255); GR=(96,200,60,255); RD=(226,52,34,255); GO=(255,184,46,255); FUR=(120,82,54,255); PK=(200,112,100,255)
fm=lambda z: ImageFont.truetype('/tmp/hf/PermanentMarker.ttf',z*S)
im=None; d=None
def k(P): return [(x*S,y*S) for x,y in P]
def poly(P,f,w=6,o=INK): d.polygon(k(P),fill=f); w and d.line(k(list(P)+[P[0],P[1]]),fill=o,width=int(w*S),joint='curve')
def line(P,w,f=INK): d.line(k(P),fill=f,width=int(w*S),joint='curve'); [d.ellipse([(x-w/2)*S,(y-w/2)*S,(x+w/2)*S,(y+w/2)*S],fill=f) for x,y in(P[0],P[-1])]
def ell(x,y,a,b,f,w=6,o=INK): d.ellipse([(x-a)*S,(y-b)*S,(x+a)*S,(y+b)*S],fill=f,outline=o if w else None,width=int(w*S))
def rect(x,y,X,Y,f,w=6,r=8): d.rounded_rectangle([x*S,y*S,X*S,Y*S],radius=r*S,fill=f,outline=INK if w else None,width=int(w*S))
def text(x,y,t,z,f): d.text((x*S,y*S),t,font=fm(z),fill=f,anchor='mm',stroke_width=int(3*S),stroke_fill=INK)
def cloud(x,y,a,b,n=40,seed=1): r=np.random.default_rng(seed); return [(x+a*(1+r.uniform(-.02,.02))*math.copysign(abs(math.cos(t))**.55,math.cos(t)),y+b*(1+r.uniform(-.03,.03))*math.copysign(abs(math.sin(t))**.55,math.sin(t))) for t in np.linspace(0,2*math.pi,n)[:-1]]
def card(i,c): poly(cloud(256+512*i,256,236,238,60,i+2),(24,18,15,236),0); P=cloud(256+512*i,256,236,238,60,i+2); d.line(k(P+[P[0]]),fill=c,width=9*S,joint='curve')
def tick(x,y,s=1): line([(x-26*s,y),(x-6*s,y+22*s),(x+32*s,y-28*s)],22*s,INK); line([(x-26*s,y),(x-6*s,y+22*s),(x+32*s,y-28*s)],12*s,GR)
def cross(x,y,s=1): [line([(x-a*24*s,y-24*s),(x+a*24*s,y+24*s)],w*s,c) for w,c in((22,INK),(12,RD)) for a in(-1,1)]
def boar(x,y,s,mood):
    q=lambda a,b:(x+a*s,y+b*s)
    for e in(-1,1): poly([q(e*52,-44),q(e*92,-104),q(e*24,-74)],FUR); poly([q(e*56,-54),q(e*80,-88),q(e*40,-70)],PK,0)
    ell(x,y,84*s,80*s,FUR); poly([q(-20,-74),q(-8,-104),q(2,-82),q(12,-108),q(22,-72)],(60,40,28,255),4)
    if mood!='drink':
        for e in(-1,1): poly([q(e*40,34),q(e*66,-4),q(e*62,46)],CR,4)
        ell(x,y+24*s,40*s,30*s,PK); [ell(x+e*14*s,y+24*s,6*s,11*s,INK,0) for e in(-1,1)]
    for e in(-1,1):
        ex,ey=x+e*38*s,y-24*s
        if mood=='look': ell(ex,ey,21*s,22*s,(255,255,250,255),5); ell(ex,ey+2*s,8*s,10*s,(190,20,10,255),0); line([(ex-e*24*s,ey-20*s),(ex+e*24*s,ey-36*s)],10*s)
        elif mood=='tired': line([(ex-16*s,ey-4*s),(ex,ey+8*s),(ex+16*s,ey-4*s)],7*s)
        else: line([(ex-15*s,ey+3*s),(ex,ey-10*s),(ex+15*s,ey+3*s)],7*s)
    if mood=='tired': poly([q(-14,62),q(14,62),q(12,96),q(0,104),q(-12,96)],PK,5); [poly([q(a,b-20),q(a+10,b),q(a,b+10),q(a-10,b)],(120,200,240,255),4) for a,b in((-104,-20),(106,6),(-96,50))]
    if mood=='drink': mug(x,y+36*s,s*1.05,-1,.6)
def mug(x,y,s,side=1,fill=1.):
    d.arc([(x+side*30*s-26*s)*S,(y-24*s)*S,(x+side*30*s+26*s)*S,(y+28*s)*S],0,360,fill=INK,width=int(20*s*S)); d.arc([(x+side*30*s-21*s)*S,(y-19*s)*S,(x+side*30*s+21*s)*S,(y+23*s)*S],0,360,fill=CR,width=int(9*s*S))
    rect(x-36*s,y-44*s,x+36*s,y+46*s,(236,232,214,255),6*s+1,8); rect(x-28*s,y+40*s-72*s*fill,x+28*s,y+40*s,GO,0,4); [ell(x+a*s,y-42*s,17*s,13*s,(255,252,240,255),4*s) for a in(-24,0,24)]; [line([(x+a*s,y-16*s),(x+a*s,y+28*s)],5*s,(214,140,30,255)) for a in(-12,12)]
def tilted(f,cx,cy,a):
    global im,d
    o,od=im,d; im=Image.new('RGBA',o.size,(0,0,0,0)); d=ImageDraw.Draw(im); f(); t=im.rotate(a,center=(cx*S,cy*S),resample=Image.BICUBIC); im,d=o,od; im.alpha_composite(t); d=ImageDraw.Draw(im)
def cactus(x,y,s,drunk=True):
    poly([(x-34*s,y),(x+34*s,y),(x+26*s,y+50*s),(x-26*s,y+50*s)],(190,92,50,255)); C=(74,150,70,255)
    for P in([(x-58*s,y-66*s),(x-58*s,y-40*s),(x-20*s,y-36*s)],[(x+56*s,y-84*s),(x+56*s,y-56*s),(x+20*s,y-50*s)]): line(P,34*s); line(P,22*s,C)
    rect(x-30*s,y-128*s,x+30*s,y+4*s,C,6,28*s); [line([(x+a*s,y-104*s),(x+a*s,y-14*s)],3*s,(46,104,48,255)) for a in(-12,12)]; [ell(x+a*s,y-138*s+b*s,11*s,11*s,(240,110,150,255),4*s) for a,b in((-12,0),(12,0),(0,-10))]
    [ell(x+a*s,y-84*s,7*s,8*s,(255,255,255,255),3*s) for a in(-12,12)]; [ell(x+a*s,y-83*s,3*s,4*s,INK,0) for a in(-10,10)]; d.arc([(x-13*s)*S,(y-76*s)*S,(x+13*s)*S,(y-54*s)*S],10,170,fill=INK,width=int(4*s*S))
def bar(x,y,w,g0,g1,p,ok):
    rect(x-w/2,y-22,x+w/2,y+22,(70,60,54,255)); rect(x-w/2+w*g0,y-18,x-w/2+w*g1,y+18,GR,0,2); px=x-w/2+w*p; rect(px-6,y-40,px+6,y+40,(255,255,255,255) if ok else (255,220,214,255),4,3)
def new():
    global im,d
    im=Image.new('RGBA',(W*S,H*S),(0,0,0,0)); d=ImageDraw.Draw(im)
def done(n): im.resize((W,H),Image.LANCZOS).save(f'out/T_{n}.png')
def arms(x,y,s,win):          # two fists, the one of the player pushes to the left when he wins
    a=-34 if win else 34
    def f(): line([(x-3*s,y+90*s),(x,y)],46*s); line([(x-3*s,y+90*s),(x,y)],34*s,(232,170,130,255)); ell(x,y-6*s,34*s,30*s,(232,170,130,255)); [line([(x-26*s+i*17*s,y-24*s),(x-26*s+i*17*s,y-4*s)],6*s,(150,90,64,255)) for i in range(4)]; line([(x+42*s,y+88*s),(x+8*s,y+4*s)],0.1)
    tilted(f,x,y+92*s,a)
new()
card(0,GR); boar(256,120,.62,'look'); bar(256,238,350,.55,.76,.655,True); text(256,322,'CLICK ON GREEN',40,CR); tick(414,96,1.15)
card(1,RD); bar(768,104,350,.55,.76,.30,False); bar(768,204,350,.55,.76,.92,False); cross(960,58,.9); text(768,322,'TOO SOON, TOO LATE:',36,CR); text(768,376,'HE PUSHES YOU DOWN',36,RD); tilted(lambda:(ell(768,452,1,1,INK,0)),768,452,0)
poly([(768-60,420),(768+60,420),(768,474)],RD)
card(2,GO); boar(1280,146,.92,'tired'); text(1280,322,'HE IS TIRED:',40,CR); text(1280,374,'CLICK FAST!',44,GO)
done('HelpArm')
new()
card(0,GR); boar(150,150,.72,'drink'); cactus(356,254,.95)
tilted(lambda: mug(300,96,.62,-1,.5),300,96,-62); line([(330,112),(348,128),(352,150)],9,INK); line([(330,112),(348,128),(352,150)],6,GO); text(256,338,'HE DRINKS: POUR!',38,CR); tick(446,70,1.0)
card(1,RD); boar(768,160,1.12,'look'); text(768,322,'HE LOOKS AT YOU:',36,CR); text(768,376,'LET GO!',46,RD); cross(958,72,1.0)
card(2,GO); [mug(1188+x*92,120,.78,1,.05 if x<2 else .9) for x in range(3)]; [tick(1188+x*92-4,196,.62) for x in(0,1)]; text(1280,292,'EMPTY 3 MUGS',42,CR); text(1280,350,'BEFORE HE DOES',38,GO); boar(1280,440,.40,'drink')
done('HelpBeer')
