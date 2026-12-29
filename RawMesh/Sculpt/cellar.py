from props import *
pi=np.pi
def ctex():
    y,x=np.mgrid[0:N,0:N]; rows=16; h=N//rows; i=y//h; w=N//4; r=np.random.default_rng(61); xs=(x+(i%2)*w//2)%N; k=xs//w; e=np.minimum(np.minimum(y%h,h-1-y%h),np.minimum(xs%w,w-1-xs%w))+.9*per(5,62)
    mortar=ss(6,3.4,e); tone=r.uniform(.55,1.25,(rows,4))[i,k]; hue=r.uniform(0,1,(rows,4))[i,k]; rough=per(3,63)+.8*per(14,64)
    c=L([.115,.045,.030],[.085,.055,.042],hue)*tone[...,None]; c=c*(1+.12*rough)[...,None]; c=c*(1-mortar[...,None])+np.array([.075,.068,.058])*mortar[...,None]
    damp=ss(.2,1.9,per(70,65)+.4*per(18,66)); c=c*(1-.62*damp)[...,None]; salt=ss(1.5,2.4,per(24,67)+.5*per(5,68)); c=c*(1-.6*salt)[...,None]+np.array([.16,.155,.14])*(.6*salt)[...,None]
    out('Brick',c,.88-.3*damp,rough*1.1-mortar*9,.45)
    g=per(50,71)+.6*per(12,72)+.35*per(3,73); cr=ss(.05,.012,np.abs(per(60,74)))*ss(.2,1,per(90,75)); wet=ss(.6,1.7,per(80,76)); c=L([.050,.047,.043],[.115,.108,.098],ss(-2.2,2.2,g)); c=c*(1-.8*cr)[...,None]*(1-.5*wet)[...,None]; out('Concrete',c,.85-.55*wet,g*.9-cr*6,.35)
def wall(): m=M(); m.box((0,0,135),(500,20,270),'Brick'); [m.box((0,y*11,6),(500,3,12),'Concrete') for y in(-1,1)]; return m
def arch():
    m=M(); [m.box((x*165,0,135),(170,20,270),'Brick') for x in(-1,1)]; m.box((0,0,250),(160,20,40),'Brick')
    for x in(-1,1): m.box((x*82,0,115),(7,27,230),'Beam')
    m.box((0,0,233),(178,27,8),'Beam'); return m
def post(): m=M(); m.box((0,0,135),(34,34,270),'Concrete'); return m
def floor(): m=M(); m.box((0,0,-5),(500,500,10),'Concrete'); return m
def ceiling():
    m=M(); m.box((0,0,275),(500,500,10),'Concrete'); [m.box((x,0,263),(16,500,14),'Beam') for x in(-125,125)]; m.cyl((0,-60,258),5,500,'Iron',10,ax=0); m.cyl((60,0,252),3.2,500,'Rust',8,ax=1); return m
def gate():
    m=M(); [m.cyl((x,0,114),1.7,228,'Iron',8) for x in np.linspace(-72,72,9)]; [m.box((0,0,z),(156,5,6),'Iron') for z in(10,80,150,222)]; [m.lathe((x,0,0),[(0,-8),(2.4,0)],'Iron',6) for x in np.linspace(-72,72,9)]; return m
def lamp_():
    m=M(); m.cyl((0,0,-6),6,12,'Iron',14); m.lathe((0,0,0),[(0,-27),(4.5,-24),(5.5,-19),(3,-12)],'Glow',12); [m.tube([(7*np.cos(a),7*np.sin(a),-10),(8*np.cos(a),8*np.sin(a),-22),(0,0,-32)],.5,'Iron',5) for a in np.arange(4)*pi/2]; return m
def lever():
    m=M(); m.box((0,0,2),(44,44,4),'Iron'); m.cyl((0,0,48),5,92,'Iron',12); m.box((0,0,104),(16,34,46),'Rust'); m.box((8.4,0,104),(1.2,6,38),'Black'); m.box((8,-11,121),(2,4,4),'Gold'); m.tube([(0,12,82),(-4,20,50),(-6,18,4)],1.6,'Black',6); return m
def handle(): m=M(); m.cyl((0,0,0),4,9,'Iron',12,ax=1); m.tube([(0,0,0),(34,0,0)],1.8,'Iron',8); m.lathe((38,0,0),[(0,-5),(4,-3),(5,0),(4,3),(0,5)],'Red',12); return m
def clock():
    m=M(); m.box((0,0,8),(44,58,16),'Beam'); m.box((-2,0,80),(32,40,130),'Wood'); m.box((0,0,172),(42,56,54),'Wood'); m.box((0,0,201),(48,64,6),'Beam'); m.lathe((-3,0,204),[(20,0),(12,12),(0,17)],'Beam',4)
    m.cyl((22,0,172),21,2.5,'Gold',32,ax=0); m.cyl((23.2,0,172),18.5,2,'White',32,ax=0); [m.box((24.6,15.5*np.sin(a),172+15.5*np.cos(a)),(.6,1.4,4),'Black',-np.degrees(a),0) for a in np.arange(12)*pi/6]; m.box((25,3.5,177),(.6,1.6,13),'Black',-35,0); m.box((25,-5,170),(.6,1.8,11),'Black',70,0)
    m.box((14.4,0,82),(1,26,92),'Black'); m.box((15.2,3,92),(1,1.2,60),'Gold',4,0); m.cyl((15.4,5,60),7,1.5,'Gold',20,ax=0); return m
def piano():
    m=M(); m.box((-22,0,62),(34,142,124),'Wood'); m.box((-20,0,126),(42,148,5),'Beam'); m.box((12,0,68),(38,142,9),'Wood'); m.box((16,0,73.5),(22,126,3),'White')
    [m.box((11,-61+122*(i+.7)/52,76),(13,1.4,2),'Black') for i in range(51) if i%7 not in(1,4)]; [m.box((26,y*64,32),(8,8,64),'Beam') for y in(-1,1)]; m.box((-4,0,96),(3,60,34),'Beam'); m.box((-1.8,-10,97),(.5,24,28),'White',3,0); m.box((-1.8,15,97),(.5,22,28),'White',-4,0); m.box((58,6,44),(34,62,7),'Red',8); [m.box((58+x*12,6+y*24,20),(4,4,41),'Beam') for x in(-1,1) for y in(-1,1)]; return m
def bathtub():
    m=M(); A=np.linspace(0,2*pi,33)
    def R(z,rx,ry): return np.c_[rx*np.cos(A),ry*np.sin(A),A*0+z]
    rings=[R(16,24,50),R(24,33,62),R(58,38,69),R(62,42,73),R(62,36,67),R(56,34,65),R(30,28,56)]; V=np.concatenate(rings); n=33; m.add(V,[[i*n+j,i*n+j+1,(i+1)*n+j+1,(i+1)*n+j] for i in range(6) for j in range(32)],'White'); w=R(47,33,64); m.add(np.r_[w,[[0,0,47]]],[[j,j+1,33] for j in range(32)],'Blood')
    [m.lathe((x*22,y*44,0),[(0,0),(5,1),(4,8),(7,18)],'Gold',10) for x in(-1,1) for y in(-1,1)]; m.tube([(0,74,0),(0,76,70),(0,72,86),(0,58,86),(0,56,78)],1.8,'Gold',8); [m.cyl((x*9,74,72),3,3,'Gold',8) for x in(-1,1)]; return m
def wheelchair():
    m=M(); 
    for y in(-1,1):
        P=[(-8+31*np.cos(a),y*31,31+31*np.sin(a)) for a in np.linspace(0,2*pi,28)]; m.tube(P,1.7,'Black',6); [m.tube([(-8,y*31,31),(-8+30*np.cos(a),y*31,31+30*np.sin(a))],.4,'Iron',4) for a in np.arange(12)*pi/6]; m.cyl((-8,y*31,31),4,5,'Iron',10,ax=1)
        m.tube([(32+9*np.cos(a),y*24,10+9*np.sin(a)) for a in np.linspace(0,2*pi,16)],1.3,'Black',5); m.tube([(32,y*24,10),(30,y*24,50),(-22,y*24,50)],1.5,'Iron',6); m.tube([(-20,y*24,48),(-27,y*24,104),(-40,y*24,107)],1.5,'Iron',6); m.box((4,y*25,72),(38,6,3),'Red'); m.tube([(20,y*25,50),(20,y*25,72)],1.3,'Iron',6); m.box((44,y*12,12),(16,18,2),'Iron',20,1)
    m.box((4,0,51),(46,46,5),'Red'); m.box((-23,0,80),(4,46,48),'Red',-7,1); return m
def crib():
    m=M(); [m.box((x*34,y*60,58),(6,6,116),'Beam') for x in(-1,1) for y in(-1,1)]; [m.box((x*34,0,z),(4,118,6),'Beam') for x in(-1,1) for z in(38,100)]; [m.box((0,y*60,z),(66,4,6),'Beam') for y in(-1,1) for z in(38,108)]
    [m.cyl((x*34,q,69),1.5,60,'White',7) for x in(-1,1) for q in np.linspace(-51,51,13)]; [m.cyl((q,y*60,73),1.5,68,'White',7) for y in(-1,1) for q in np.linspace(-24,24,6)]; m.box((0,0,42),(62,114,9),'Cloth'); m.box((-4,-34,49),(38,26,8),'White',8); m.lathe((4,-34,56),[(0,-8),(7,-4),(8,1),(5,6),(0,8)],'White',14); m.box((6,10,49),(52,56,7),'Red',-6); return m
def mirror():
    m=M(); A=np.linspace(0,2*pi,41); m.tube([(0,34*np.cos(a),108+72*np.sin(a)) for a in A],4,'Gold',8); m.add(np.r_[[[1,34*np.cos(a),108+72*np.sin(a)] for a in A],[[1,0,108]]],[[j,j+1,41] for j in range(40)],'Mirror'); m.add(np.r_[[[-1,34*np.cos(a),108+72*np.sin(a)] for a in A],[[-1,0,108]]],[[j+1,j,41] for j in range(40)],'Wood')
    for y in(-1,1): m.tube([(0,y*42,0),(0,y*42,120)],3,'Beam',8); m.box((0,y*42,4),(64,7,7),'Beam'); m.lathe((0,y*42,120),[(3,0),(5,4),(0,9)],'Gold',10); m.cyl((0,y*38,108),2,8,'Gold',8,ax=1)
    m.box((0,0,14),(6,84,6),'Beam'); [m.tube([(2,0+a*8,130+a*5),(2,8*a+14*np.sin(a*2.1),130+a*5+24*np.cos(a*2.1))],.35,'Black',4) for a in range(-3,4)]; return m
def coffin():
    m=M(); P=np.array([(-22,-72),(22,-72),(33,-34),(20,74),(-20,74),(-33,-34)],float)
    def prism(P,z0,z1,mat,sc=1,off=(0,0),rot=0):
        a=np.radians(rot); Q=(P*sc)@np.array([[np.cos(a),np.sin(a)],[-np.sin(a),np.cos(a)]])+off; n=len(Q); b=np.c_[Q,np.full(n,z0)]; t=np.c_[Q,np.full(n,z1)]
        for i in range(n): j=(i+1)%n; m.add([b[i],b[j],t[j],t[i]],[[0,1,2,3]],mat)
        m.add(np.r_[t,[[*Q.mean(0),z1]]],[[i,(i+1)%n,n] for i in range(n)],mat); m.add(np.r_[b,[[*Q.mean(0),z0]]],[[(i+1)%n,i,n] for i in range(n)],mat)
    [m.box((0,y,14),(62,9,28),'Beam') for y in(-40,46)]; prism(P,28,62,'Wood'); prism(P,62.2,62.8,'Black',.9); prism(P,64,70,'Wood',1.05,(12,6),14); m.box((14,-22,71),(4,46,2),'Gold',14); m.box((12,-32,71),(26,4,2),'Gold',14); return m
def barrels(): m=M(); B=barrel(); m.merge(B,(-6,-40,0),20); m.merge(B,(-8,40,0),70); m.merge(B,(-10,0,88),130); return m
def washer():
    m=M(); m.box((0,0,45),(66,66,90),'White'); m.box((0,0,93),(68,68,6),'Iron'); m.cyl((34,0,42),23,4,'Iron',30,ax=0); m.cyl((36.5,0,42),18,3,'Black',30,ax=0); m.box((34,0,80),(2,60,12),'Iron'); [m.cyl((36,y,80),3.6,4,'Black',12,ax=0) for y in(-22,-10,18)]; m.lathe((0,0,96),[(26,0),(30,22),(28,22),(25,3),(0,3)],'Wood',20); m.box((2,4,112),(34,30,16),'Cloth',25); m.box((14,-8,116),(26,16,8),'Red',-20); m.box((36,16,12),(3,18,14),'Rust'); return m
def wardrobe():
    m=M(); m.box((-6,0,100),(52,112,190),'Wood'); m.box((-4,0,198),(60,122,9),'Beam'); m.box((-4,0,6),(58,118,12),'Beam'); m.box((20.6,0,102),(1,104,170),'Black'); m.box((22,-27,102),(4,50,168),'Wood'); m.box((36,49,102),(4,50,168),'Wood',52); m.box((24.4,-27,142),(1.4,34,64),'Beam'); m.box((24.4,-27,62),(1.4,34,64),'Beam'); m.lathe((26,-6,100),[(0,-3),(3,0),(0,3)],'Gold',10); m.box((15,22,112),(9,24,96),'Cloth',4,0); return m
def cage():
    m=M(); m.lathe((0,0,0),[(0,0),(26,0),(24,5),(5,9),(4,70),(8,76),(0,76)],'Iron',16); m.lathe((0,0,78),[(0,0),(32,0),(32,5),(30,5),(30,2),(0,2)],'Gold',28)
    for a in np.arange(20)*2*pi/20: m.tube([(30*np.cos(a),30*np.sin(a),80),(30*np.cos(a),30*np.sin(a),140)]+[(30*np.cos(t)*np.cos(a),30*np.cos(t)*np.sin(a),140+30*np.sin(t)) for t in np.linspace(.3,1.5,5)],.7,'Gold',5)
    [m.tube([(30*np.cos(a),30*np.sin(a),z) for a in np.linspace(0,2*pi,28)],1,'Gold',5) for z in(108,140)]; m.tube([(5*np.cos(a),0,175+5*np.sin(a)) for a in np.linspace(0,2*pi,14)],1,'Gold',6); m.cyl((0,0,112),1,56,'Beam',6,ax=1); m.lathe((3,4,81),[(0,0),(7,2),(6,7),(0,9)],'Black',10); m.box((12,-6,82),(9,2,1),'Black',30); return m
def fridge():
    m=M(); m.box((-4,0,88),(62,74,168),'White'); m.box((29,0,132),(7,72,74),'White'); m.box((33,24,60),(7,70,76),'White',-24); m.box((27.2,0,58),(.8,64,66),'Black'); m.box((34,-28,128),(5,3,30),'Iron'); m.box((-4,0,3),(56,68,6),'Black'); m.box((33,8,150),(1,20,6),'Iron'); m.box((28,0,40),(1.6,60,2),'Iron'); m.box((29,-8,25),(3,40,1.2),'Blood',3); return m
def gramophone():
    m=M(); m.box((0,0,56),(56,60,6),'Wood'); [m.box((x*22,y*24,27),(5,5,54),'Beam') for x in(-1,1) for y in(-1,1)]; m.box((0,0,68),(42,42,18),'Wood'); m.box((0,0,60.5),(47,47,3),'Beam'); m.cyl((0,0,78.4),18,1.6,'Black',28); m.cyl((0,0,79.4),6,.6,'Red',20); m.tube([(-22,-20,80),(-26,-20,100),(-22,-12,122),(-8,0,132)],[2.4,2.8,3.8,5],'Gold',10)
    v=M(); v.lathe((0,0,0),[(4,0),(6,14),(11,28),(21,40),(33,47)],'Gold',18); v.lathe((0,0,0),[(32,46.5),(20,39),(10,27),(4,10)],'Bottle2',18)
    a=np.radians(62); Q=np.array([[np.cos(a),0,-np.sin(a)],[0,1,0],[np.sin(a),0,np.cos(a)]]); v.v=[q@Q for q in v.v]; m.merge(v,(-10,0,130)); m.tube([(0,22,68),(0,32,68),(0,32,76),(0,40,76)],1.2,'Iron',6); return m
def boiler():
    m=M(); m.lathe((-6,0,0),[(0,14),(38,14),(41,18),(41,138),(38,146),(22,160),(0,164)],'Rust',26); [m.lathe((-6,0,0),[(41,z-3),(43,z-3),(43,z+3),(41,z+3)],'Iron',26) for z in(30,84,132)]; [m.box((-6+x*24,y*24,8),(9,9,16),'Iron') for x in(-1,1) for y in(-1,1)]; m.box((36,0,50),(8,34,30),'Iron'); [m.box((40.6,0,z),(1,24,3.4),'Glow') for z in(43,50,57)]; m.cyl((35,0,108),10,5,'Gold',20,ax=0); m.cyl((38,0,108),8,1.4,'White',20,ax=0); m.box((39,2,110),(.6,1.2,9),'Red',-40,0); m.tube([(-6,0,160),(-6,0,215),(-30,0,232),(-60,0,232)],7,'Rust',10); m.tube([(-6,41,70),(-6,58,70),(-6,60,120),(-6,60,250)],3.4,'Iron',8); m.lathe((-6,58,96),[(9,-1),(10,0),(9,1)],'Red',14); return m
def candles():
    m=M(); r=np.random.default_rng(12); A=np.linspace(0,2*pi,49)
    m.tube([(58*np.cos(a),58*np.sin(a),.6) for a in A],1.6,'Blood',4); S=[(56*np.cos(pi/2+i*4*pi/5),56*np.sin(pi/2+i*4*pi/5),.6) for i in range(6)]; [m.tube([S[i],S[i+1]],1.4,'Blood',4) for i in range(5)]
    for i in range(14):
        a=i*2*pi/14; R_=58+r.uniform(-5,5); h=r.uniform(8,30); c=(R_*np.cos(a),R_*np.sin(a),0); q=r.uniform(3,4.6); m.lathe(c,[(q*1.9,0),(q*1.2,2),(q,h),(q*.6,h-1),(0,h-1)],'White',10); m.lathe((c[0],c[1],h),[(0,0),(1.3,2),(.8,5),(0,8)],'Glow',7)
    m.lathe((0,0,0),[(0,0),(10,1),(12,8),(11,15),(6,20),(0,21)],'White',16); [m.lathe((10.2,y*4.4,11),[(0,-3),(2.8,0),(0,3)],'Black',8) for y in(-1,1)]; m.box((9.6,0,3.4),(4,10,4),'White'); return m
def dummy():
    m=M(); m.lathe((0,0,0),[(0,0),(24,0),(22,4),(4,8),(3,88),(0,88)],'Beam',14); m.lathe((0,0,86),[(0,0),(15,2),(18,10),(14,26),(18,44),(19,52),(12,60),(5.5,64),(5,70),(0,70)],'Cloth',22); m.lathe((0,0,158),[(0,-6),(6,-3),(9,5),(8.6,14),(5,20),(0,22)],'Cloth',18); [m.tube([(0,y*18,140),(4,y*30,122),(18,y*31,104),(34,y*24,112)],[5,4.4,3.8,3],'Cloth',9) for y in(-1,1)]; [m.tube([(8.4,y*3.6-2,164+2),(8.8,y*3.6+2,164-2)],.5,'Black',4) for y in(-1,1)]; [m.tube([(8.4,y*3.6+2,164+2),(8.8,y*3.6-2,164-2)],.5,'Black',4) for y in(-1,1)]; m.tube([(8.2,-5,156),(9,0,154),(8.2,5,156)],.5,'Red',4); m.lathe((0,0,176),[(15,0),(15.6,1.5),(9,2),(8.4,13),(0,14)],'Black',18); return m
def tv():
    m=M(); m.box((0,0,24),(50,86,6),'Wood'); [m.box((x*20,y*36,11),(5,5,22),'Beam') for x in(-1,1) for y in(-1,1)]; m.box((-4,0,58),(46,78,62),'Wood'); m.box((20,-9,58),(3,54,46),'Black'); m.box((21.6,-9,58),(1.4,47,39),'GlowScreen'); [m.cyl((20,29,z),4,4,'Gold',12,ax=0) for z in(74,60)]; [m.box((20,29,z),(1.4,12,1.4),'Black') for z in(46,42,38,34)]; m.cyl((-4,0,91),5,4,'Black',12); [m.tube([(-4,0,92),(-4,y*34,138)],.7,'Iron',5) for y in(-1,1)]; return m
def well():
    m=M(); 
    for z in range(5):
        for i in range(12): a=(i+.5*(z%2))*2*pi/12; m.box((52*np.cos(a),52*np.sin(a),7+13*z),(18,25.5,12.4),'Stone',np.degrees(a))
    m.cyl((0,0,34),46,2,'Black',24); [m.box((0,y*56,95),(8,8,190),'Beam') for y in(-1,1)]; m.cyl((0,0,150),5,112,'Wood',12,ax=1); m.box((0,0,190),(12,128,8),'Beam'); m.tube([(5,0,150),(5,0,92)],.9,'Cloth',6); m.lathe((5,0,72),[(0,0),(9,0),(11,18),(10,18),(8,2),(0,2)],'Iron',14); m.tube([(5,11*np.cos(a),90+10*np.sin(a)) for a in np.linspace(0,pi,10)],.6,'Iron',5); return m
def bed():
    m=M(); [m.tube([(-38,y,0),(-38,y,96)],2.2,'Iron',8) for y in(-70,70)]; [m.tube([(38,y,0),(38,y,h)],2.2,'Iron',8) for y,h in((-70,96),(70,66))]; [m.tube([(-38,y,h-30),(-38,y,h),(38,y,h),(38,y,h-30)],1.8,'Iron',7) for y,h in((-70,96),(70,66))]; [m.cyl((x,-70,68),1,56,'Iron',6) for x in(-24,-12,0,12,24)]; [m.cyl((x,70,52),1,30,'Iron',6) for x in(-19,0,19)]; m.box((0,0,36),(78,140,5),'Iron'); m.box((0,0,46),(74,136,15),'Cloth'); m.box((0,-50,57),(52,26,10),'White',4); m.lathe((6,14,53.6),[(18,0),(9,.4),(0,.5)],'Blood',16)
    for x in(-30,30):
        for y in(-26,40): m.box((x,y,55),(16,7,2),'Beam')
    return m
CEL=dict(Clock=clock,Piano=piano,Bathtub=bathtub,Wheelchair=wheelchair,Crib=crib,Mirror=mirror,Coffin=coffin,Barrels=barrels,Washer=washer,Wardrobe=wardrobe,Cage=cage,Fridge=fridge,Gramophone=gramophone,Boiler=boiler,Candles=candles,Dummy=dummy,TV=tv,Well=well,Bed=bed,Wall=wall,Arch=arch,Post=post,Floor=floor,Ceiling=ceiling,Gate=gate,Lamp=lamp_,Lever=lever,Handle=handle)
NEW=dict(Rust=((.13,.05,.025),.7,.4),Blood=((.10,.004,.004),.25,0),Cloth=((.30,.27,.22),.95,0),Mirror=((.55,.57,.58),.04,1),Stone=((.11,.105,.095),.85,0),GlowScreen=((.25,.40,.55),.3,0),GlowRed=((1,.03,.02),.5,0),GlowGreen=((.05,1,.15),.5,0),GlowBlue=((.05,.35,1),.5,0)); COL.update(NEW)
