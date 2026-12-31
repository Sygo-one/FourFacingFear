from cellar import *
def mtex():
    y,x=np.mgrid[0:N,0:N]; p=256; u=((x+(y//p%2)*p//2)%p)/p*2-1; v=(y%p)/p*2-1
    r=np.hypot(u,v*.8); a=np.arctan2(v*.8,u); d=ss(.06,-.02,np.abs(r-(.52+.16*np.cos(6*a)))-.045)+ss(.05,-.02,r-(.17+.07*np.cos(4*a+.8)))+ss(.05,-.02,np.abs(np.abs(u)-.93+.05*np.sin(v*12))-.012)+ss(.05,-.02,np.hypot(np.abs(u)-.52,np.abs(v)-.72)-.09); d=np.clip(d,0,1)
    b=per(70,81)+.4*per(14,82); st=ss(.5,1.9,b); dr=ss(.6,2.0,per(9,83,14)+.7*per(60,84)); tear=ss(2.05,2.2,per(34,85)+.35*per(6,86))
    c=L([.030,.070,.052],[.105,.120,.060],d); c=c*(1-.55*st)[...,None]*(1-.5*dr)[...,None]*(1+.10*per(2,87))[...,None]; c=c*(1-tear[...,None])+np.array([.17,.15,.12])*tear[...,None]*(1+.15*per(4,88))[...,None]; out('Wallpaper',c,.72+.1*st-.25*d,d*1.6-tear*4+.15*per(3,89),.4)
H_=320
def mw(m,x0,x1,z0=0,z1=H_,w=True):
    L_=x1-x0; c=(x0+x1)/2
    if z1>104: m.box((c,0,(max(z0,104)+z1)/2),(L_,20,z1-max(z0,104)),'Wallpaper')
    if z0<104:
        m.box((c,0,52),(L_,22,104),'Wood')
        for s in(-1,1):
            m.box((c,s*12,8),(L_,4,16),'Beam'); m.box((c,s*12.5,103),(L_,6,6),'Beam')
            n=max(1,round(L_/62)); [m.box((x0+(i+.5)*L_/n,s*11.4,55),(5,3,82),'Beam') for i in range(n)]
    if z1==H_: [m.box((c,s*13,H_-8),(L_,8,16),'Beam') for s in(-1,1)]
def mwall(l=500): m=M(); mw(m,-l/2,l/2); return m
def mdoorway():
    m=M(); mw(m,-250,-53); mw(m,53,250); m.box((0,0,(214+H_)/2),(106,20,H_-214),'Wallpaper'); [m.box((0,s*13,H_-8),(106,8,16),'Beam') for s in(-1,1)]
    for x in(-1,1): m.box((x*58,0,110),(12,31,220),'Beam')
    m.box((0,0,220),(130,33,12),'Beam'); [m.lathe((0,s*17,232),[(0,-10),(9,-4),(7,6),(0,14)],'Gold',10) for s in(-1,1)]; return m
def mwindow():
    m=M(); mw(m,-250,-62); mw(m,62,250); m.box((0,0,52),(124,22,104),'Wood'); m.box((0,0,(262+H_)/2),(124,20,H_-262),'Wallpaper'); m.box((0,0,183),(124,3,158),'Night')
    for x in(-62,0,62): m.box((x,0,183),(7 if x else 4,28 if x else 8,162),'Beam')
    for z in(104,183,262): m.box((0,0,z),(134,30 if z!=183 else 8,8 if z!=183 else 4),'Beam')
    [m.box((dx,s*16,z),(150,3,17),'Wood',a,1) for s in(-1,1) for z,a,dx in((140,9,-3),(196,-12,4),(240,5,0))]; [m.box((0,s*13,H_-8),(124,8,16),'Beam') for s in(-1,1)]
    for s in(-1,1):
        for sx in(-1,1):
            X=np.linspace(66,112,20)*sx; X=np.sort(X); Y=s*(17+3.2*np.sin(np.arange(20)*1.5)); m.add(np.concatenate([np.c_[X,Y,X*0+20],np.c_[X,Y,X*0+282]]),[[i,i+1,i+21,i+20] for i in range(19)],'Red'); m.add(np.concatenate([np.c_[X,Y,X*0+20],np.c_[X,Y,X*0+282]]),[[i+20,i+21,i+1,i] for i in range(19)],'Red')
        m.cyl((0,s*19,284),2.4,250,'Gold',10,ax=0)
    return m
def mfloor(): m=M(); m.box((0,0,-5),(500,500,10),'Wood'); return m
def mceil(): m=M(); m.box((0,0,H_+5),(500,500,10),'Wood'); [m.box((x,0,H_-11),(20,500,22),'Beam') for x in(-125,125)]; m.box((0,0,H_-8),(500,16,16),'Beam'); return m
def mdoor():
    m=M(); m.box((50,0,106.8),(103.6,7,213.4),'Wood')          # fills the doorway: 104 x 214
    for s in(-1,1):
        for x,z,w,h in((28,152,32,92),(72,152,32,92),(28,52,32,72),(72,52,32,72)): m.box((x,s*4,z),(w+6,2,h+6),'Beam'); m.box((x,s*5,z),(w-6,2,h-6),'Wood')
        m.lathe((90,s*4,102),[(0,0)],'Gold',8) if 0 else None; m.cyl((90,s*7,102),1.6,8,'Gold',10,ax=1); m.lathe((90,s*12,102),[(0,-4),(4,0),(0,4)],'Gold',12); m.box((90,s*4.5,98),(7,1.5,20),'Gold')
    return m
def fireplace():      # front +X, against the wall at x=0
    m=M(); m.box((22,-72,62),(44,36,124),'Stone'); m.box((22,72,62),(44,36,124),'Stone'); m.box((22,0,112),(44,108,26),'Stone'); m.box((25,0,131),(60,196,12),'Beam'); m.box((3,0,50),(4,108,100),'Black'); m.box((16,0,228),(32,120,186),'Brick'); m.box((40,0,3),(80,190,6),'Stone')
    r=np.random.default_rng(3); [m.box((22+r.uniform(-6,6),r.uniform(-22,22),11+i*5),(12,62,9),'Rust',r.uniform(-24,24)) for i in range(5)]; [m.lathe((24+r.uniform(-8,8),r.uniform(-26,26),22),[(0,0),(5,5),(3.5,16),(0,30+r.uniform(-8,8))],'Glow',7) for i in range(6)]
    [m.box((42,y,17),(3,3,34),'Iron') for y in(-34,34)]; m.box((42,0,17),(2.5,68,2.5),'Iron'); m.lathe((28,-70,137),[(0,0),(6,0),(8,12),(4,20),(5,24),(0,24)],'Gold',14); m.lathe((28,66,137),[(0,0),(9,1),(11,7),(10,14),(6,18),(0,19)],'White',14); [m.lathe((37,66+y*4,147),[(0,-2.6),(2.4,0),(0,2.6)],'Black',8) for y in(-1,1)]; return m
def chandelier():
    m=M(); m.cyl((0,0,-20),1,40,'Iron',6); m.lathe((0,0,-62),[(0,-10),(5,-4),(9,4),(5,14),(7,20),(3,24),(0,24)],'Gold',14)
    for i in range(8):
        a=i*pi/4; c,s=np.cos(a),np.sin(a); m.tube([(6*c,6*s,-58),(26*c,26*s,-68),(46*c,46*s,-62),(50*c,50*s,-52)],1.4,'Gold',6); m.lathe((50*c,50*s,-52),[(0,0),(6,1),(7,3),(0,3)],'Gold',10); m.cyl((50*c,50*s,-42),2,14,'White',8); m.lathe((50*c,50*s,-35),[(0,0),(1.7,3),(1,7),(0,11)],'Glow',7)
    return m
def bookcase():
    m=M(); r=np.random.default_rng(8); m.box((2,0,122),(4,140,244),'Wood'); [m.box((20,y,122),(40,6,244),'Beam') for y in(-70,70)]; [m.box((20,0,z),(40,140,5),'Beam') for z in(4,50,96,142,188)]; m.box((21,0,243),(48,154,9),'Beam')
    for z in(6.5,52.5,98.5,144.5,190.5):
        y=-65
        while y<60:
            w=r.uniform(3.4,8); h=r.uniform(26,38)
            if r.random()<.13: y+=r.uniform(6,16); continue
            m.box((20+r.uniform(-3,4),y+w/2,z+h/2),(24,w-.4,h),r.choice(['Red','Bottle','Bottle2','Rust','Cloth','Black','Bottle3']),r.uniform(-2,2),0); y+=w
    m.lathe((22,30,190.5),[(0,0),(9,1),(11,7),(10,14),(6,18),(0,19)],'White',14); return m
def armchair():
    m=M(); m.box((0,0,30),(66,72,20),'Red'); m.box((4,0,43),(58,50,10),'Red'); m.box((-30,0,76),(14,70,86),'Red',-7,1); [m.box((0,y*36,46),(66,13,30),'Red') for y in(-1,1)]; [m.cyl((0,y*36,62),7.5,68,'Red',14,ax=0) for y in(-1,1)]; [m.lathe((x*27,y*31,0),[(0,0),(3,0),(5,18),(0,20)],'Beam',8) for x in(-1,1) for y in(-1,1)]
    m.box((-34,0,120),(13,54,8),'Beam',-7,1); [m.lathe((-21.5+(z-76)*-.12,y,z),[(0,-1.6),(1.6,0),(0,1.6)],'Gold',6) for z in(66,84,102) for y in(-18,0,18)]; return m
def rug():
    m=M(); m.box((0,0,.4),(330,230,.8),'Gold'); m.box((0,0,.5),(318,218,1),'Red'); m.box((0,0,.6),(270,170,1.2),'Gold'); m.box((0,0,.7),(264,164,1.4),'Black'); m.box((0,0,.8),(236,136,1.6),'Red'); [m.box((x,0,.9),(s,s,1.8),c,45) for x in(-72,0,72) for s,c in((62,'Gold'),(56,'Black'))]; [m.box((sx*167,y,.3),(8,2,.6),'White') for sx in(-1,1) for y in np.linspace(-110,110,23)]; return m
def candletable():
    m=M(); m.lathe((0,0,0),[(0,0),(22,0),(20,4),(5,10),(4,60),(7,68),(0,68)],'Beam',14); m.lathe((0,0,68),[(0,0),(34,0),(34,4),(0,4)],'Wood',26); m.lathe((0,0,72),[(0,0),(9,0),(8,3),(2,6),(2,26),(0,26)],'Gold',12); m.tube([(0,-15,104),(0,-13,94),(0,0,92),(0,13,94),(0,15,104)],1.4,'Gold',7)
    for y in(-15,0,15): m.lathe((0,y,104),[(0,0),(4,0),(4,2),(0,2)],'Gold',10); m.cyl((0,y,112),1.8,13,'White',8); m.lathe((0,y,118),[(0,0),(1.6,3),(1,6),(0,10)],'Glow',7)
    m.box((-6,20,73.5),(16,11,3),'Red',20); return m
def picture(mat):
    def f():
        m=M(); [m.box((3,y*47,0),(8,12,136),'Gold') for y in(-1,1)]; [m.box((3,0,z*62),(8,106,12),'Gold') for z in(-1,1)]; [m.lathe((7,y*47,z*62),[(0,-9),(8,-3),(8,3),(0,9)],'Gold',10) for y in(-1,1) for z in(-1,1)]; m.box((0,0,0),(3,92,122),'Beam'); return m
    return f
def frame():
    m=M(); m.box((0,0,152),(6,262,236),'Wood'); [m.box((2,y*132,150),(14,14,300),'Beam') for y in(-1,1)]; m.box((2,0,36),(14,276,14),'Beam'); m.box((2,0,294),(16,290,14),'Beam'); m.box((3.4,0,190),(2,250,3),'Gold'); [m.lathe((4,y*132,305),[(0,-6),(9,0),(6,10),(8,16),(0,26)],'Gold',12) for y in(-1,1)]
    [m.lathe((10,y*132,z),[(0,-5),(4.5,0),(0,5)],'Gold',9) for y in(-1,1) for z in(70,150,230)]; return m
def mat_():
    m=M(); m.box((0,0,.5),(400,400,1),'Gold'); m.box((0,0,.7),(388,388,1.4),'Green'); m.box((0,0,.9),(330,330,1.8),'Gold'); m.box((0,0,1),(322,322,2),'Green')
    [m.box((x,0,1.2),(70,26,2.4),'GlowGreen') for x in(-30,)]; m.add([(18,-52,2.5),(80,0,2.5),(18,52,2.5)],[[0,1,2]],'GlowGreen'); return m
MAN=dict(ManorWall=mwall,ManorWallHalf=lambda: mwall(250),ManorDoorway=mdoorway,ManorWindow=mwindow,ManorFloor=mfloor,ManorCeiling=mceil,ManorDoor=mdoor,Fireplace=fireplace,Chandelier=chandelier,Bookcase=bookcase,Armchair=armchair,Rug=rug,CandleTable=candletable,PictureFrame=picture('x'),GlyphFrame=frame,ExitMat=mat_)
COL.update(Night=((.03,.05,.10),.12,0))
