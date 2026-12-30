from cellar import *
from studio import ball
import numpy as np
# giant living room of Momo: the players are as big as mice. Everything here is in game size (cm)
HX,HY,HZ=3200,2800,2560
def sq(m,c,d,mat,p=.35,n=14,rot=0):
    """soft box"""
    u=np.linspace(-np.pi/2,np.pi/2,n+1); w=np.linspace(-np.pi,np.pi,2*n+1); f=lambda t: np.sign(t)*np.abs(t)**p; U,W=np.meshgrid(u,w,indexing='ij'); v=np.c_[(f(np.cos(U))*f(np.cos(W))).ravel(),(f(np.cos(U))*f(np.sin(W))).ravel(),f(np.sin(U)).ravel()]*np.array(d)/2
    a=np.radians(rot); v=v@np.array([[np.cos(a),np.sin(a),0],[-np.sin(a),np.cos(a),0],[0,0,1]])+np.array(c); N=2*n+1; m.add(v,[[i*N+j,i*N+j+1,(i+1)*N+j+1,(i+1)*N+j] for i in range(n) for j in range(2*n)],mat)
def sroom():
    m=M(); r=np.random.default_rng(2); b=m.box
    y=-HY
    while y<HY-1:                                   # boards with gaps
        w=350; x=-HX-r.uniform(0,900)
        while x<HX:
            l=r.uniform(1100,2100); x0,x1=max(x,-HX),min(x+l,HX)
            if x1-x0>6: b(((x0+x1)/2,y+w/2,-15),(x1-x0-7,w-7,30),'Wood')
            x+=l
        y+=w
    b((0,0,-32),(2*HX,2*HY,30),'Black')
    F=150; FH=330                                   # hole of the cat flap in the wall at -X
    def wall(c,d,z0,z1,mat): b((c[0],c[1],(z0+z1)/2),(d[0],d[1],z1-z0),mat)
    for s in(-1,1): wall((0,s*(HY+40)),(2*HX+160,80),820,HZ,'Wallpaper'); wall((0,s*(HY+38)),(2*HX,84),-30,820,'Wood'); wall((0,s*(HY-8)),(2*HX,40),0,130,'Beam'); wall((0,s*(HY-10)),(2*HX,50),800,850,'Beam')
    wall((HX+40,0),(80,2*HY),820,HZ,'Wallpaper'); wall((HX+38,0),(84,2*HY),-30,820,'Wood'); wall((HX-10,0),(50,2*HY),800,850,'Beam')
    wall((-HX-40,0),(80,2*HY),820,HZ,'Wallpaper'); wall((-HX+10,0),(50,2*HY),800,850,'Beam')
    for s in(-1,1): wall((-HX-38,s*(HY+F)/2),(84,HY-F),-30,820,'Wood'); wall((-HX+8,s*(HY+F+60)/2),(40,HY-F-60),0,130,'Beam')
    wall((-HX-38,0),(84,2*F),FH,820,'Wood')
    for s in(-1,1): b((-HX+4,s*(F+28),FH/2),(60,56,FH+56),'White')
    b((-HX+4,0,FH+28),(60,2*F+112,56),'White')
    b((-HX-330,0,-16),(580,2*F+40,30),'Beam'); b((-HX-330,F+30,FH/2),(580,20,FH+40),'Black'); b((-HX-330,-F-30,FH/2),(580,20,FH+40),'Black'); b((-HX-330,0,FH+20),(580,2*F+80,20),'Black'); b((-HX-600,0,FH/2),(20,2*F+80,FH+40),'GlowGreen')
    for x in np.arange(-HX+320,HX,640):
        for s in(-1,1): b((x,s*(HY-6),450),(46,34,640),'Beam')
    b((0,0,HZ+20),(2*HX+160,2*HY+160,40),'Wood'); [b((x,0,HZ-80),(170,2*HY,170),'Beam') for x in(-1900,0,1900)]
    # window at night
    b((-1500,HY-6,1550),(1100,20,1000),'Night'); [b((-1500+x,HY-16,1550),(50,50,1040),'White') for x in(-560,0,560)]; [b((-1500,HY-16,1550+z),(1170,50,50),'White') for z in(-510,0,510)]
    for s in(-1,1): X=np.linspace(-190,190,30); Y=HY-90+30*np.sin(np.arange(30)*1.4); v=np.concatenate([np.c_[X-1500+s*760,Y,X*0+140],np.c_[X-1500+s*700,Y,X*0+2240]]); q=[[i,i+1,i+31,i+30] for i in range(29)]; m.add(v,q,'Red'); m.add(v,[a[::-1] for a in q],'Red')
    m.cyl((-1500,HY-90,2250),22,2200,'Gold',12,ax=0); return m
def flap():                                        # pivot at the top, closed towards -Z
    m=M(); m.box((0,0,-160),(14,292,318),'White'); m.box((9,0,-160),(6,250,276),'Iron'); [ball(m,(13,x,z),r,'Black',10) for x,z,r in((0,-190,44),(-48,-128,22),(-17,-104,24),(17,-104,24),(48,-128,22))]; return m
def mat(): 
    m=M(); m.box((0,0,4),(560,760,8),'Straw'); [m.box((0,s*372,6),(560,20,12),'Beam') for s in(-1,1)]; [(m.cyl((60,y,9),78,8,'White',28),m.cyl((60,y,13),58,2,'Iron',28)) for y in(-270,-90,90,270)]; return m
def table():
    m=M(); m.box((0,0,340),(960,540,44),'White'); [m.box((x*440,y*230,160),(66,66,320),'White') for x in(-1,1) for y in(-1,1)]; return m
BK=['Red','Bottle','Bottle2','ChipBlue','Rust','Cloth','Mustard','Green']
def stairs():                                      # goes up towards +X, up to 362
    m=M(); r=np.random.default_rng(6); n=10
    for i in range(n):
        for j in range(i+1): x=i*62; m.box((x+r.uniform(-4,4),r.uniform(-14,14),j*36.2+18.1),(230,300,35.4),BK[(i*3+j*5)%8],r.uniform(-3,3)); m.box((x+6,0,j*36.2+18.1),(222,304,25),'White')
    return m
def sofa():                                        # front towards +X
    m=M(); [m.box((x*320,y*800,105),(80,80,210),'Beam') for x in(-1,1) for y in(-1,1)]; sq(m,(0,0,300),(780,1760,200),'Sofa',.16); [sq(m,(60,y*425,450),(620,830,190),'Sofa',.3) for y in(-1,1)]; [sq(m,(-260,y*425,720),(260,830,560),'Sofa',.32) for y in(-1,1)]
    [sq(m,(0,y*900,470),(780,230,540),'Sofa',.3) for y in(-1,1)]; [m.tube([(372,y0,392),(372,y1,392)],9,'Beam',8) for y0,y1 in((-820,-10),(10,820))]; sq(m,(-60,560,660),(170,420,400),'Mustard',.5,rot=12); return m
def chair():                                       # little straw chair of the children
    m=M(); [m.box((x*190,y*190,(300 if x>0 else 640)/2),(54,54,300 if x>0 else 640),'White') for x in(-1,1) for y in(-1,1)]; [m.box((0,y*190,z),(380,30,30),'White') for y in(-1,1) for z in(90,)]; [m.box((x*190,0,150),(30,380,30),'White') for x in(-1,1)]
    for i in range(12): m.cyl((-176+i*32,0,262),18,430-abs(i-5.5)*4,'Straw',8,ax=1)
    [m.box((-190,0,z),(34,380,90),'White') for z in(440,585)]; m.tube([(150,120,240),(165,125,150),(150,135,70),(175,140,10)],8,'Straw',6); return m
def block():
    m=M(); s=140; m.box((0,0,s/2),(s-8,s-8,s-8),'Straw')
    for a,(c,d) in enumerate((((s/2-3,0,s/2),(6,s,s)),((-s/2+3,0,s/2),(6,s,s)),((0,s/2-3,s/2),(s,6,s)),((0,-s/2+3,s/2),(s,6,s)),((0,0,s-3),(s,s,6)))):
        col=['ChipRed','ChipBlue','Mustard','Green','ChipRed'][a]; ax=int(np.argmin(d)); 
        for i in range(3):
            if i==ax: continue
            for q in(-1,1): e=list(d); e[i]=20; k=list(c); k[i]+=q*(s/2-10); m.box(k,e,col)
    m.box((s/2-2,0,s/2),(5,56,14),'ChipRed'); m.box((s/2-2,-26,s/2-4),(5,12,56),'ChipRed'); m.box((s/2-2,26,s/2-4),(5,12,56),'ChipRed'); m.box((0,s/2-2,s/2),(14,5,66),'Mustard'); return m
def truck():
    m=M(); sq(m,(190,0,170),(190,230,210),'ChipBlue',.35); m.box((288,0,200),(8,180,70),'Night'); m.box((0,0,84),(600,200,44),'ChipRed'); m.box((-110,0,120),(360,250,20),'ChipBlue'); [m.box((-110,s*120,180),(360,14,120),'ChipBlue') for s in(-1,1)]; m.box((85,0,190),(14,250,150),'ChipBlue')
    for x in(200,-60,-210):
        for s in(-1,1): m.cyl((x,s*112,58),58,44,'Black',22,ax=1); m.cyl((x,s*136,58),26,10,'Mustard',14,ax=1)
    [ball(m,(292,s*70,120),18,'Mustard',12) for s in(-1,1)]; return m
def yarn():
    m=M(); ball(m,(0,0,105),104,'Red',24); r=np.random.default_rng(1)
    for i in range(16):
        q=np.linalg.qr(r.normal(size=(3,3)))[0]; a=np.linspace(0,2*np.pi,30); o=r.uniform(-50,50); R=np.sqrt(105**2-o*o); m.tube((np.c_[R*np.cos(a),R*np.sin(a),a*0+o]@q)+[0,0,105],6,'ChipRed',6)
    m.tube([(60,80,20),(140,140,7),(230,110,7),(300,190,7),(420,160,7)],6,'ChipRed',6); return m
def slipper():                                     # open towards -X: a player can hide inside
    m=M(); A=np.linspace(0,2*np.pi,40); P=np.c_[310*np.cos(A)*np.where(np.cos(A)>0,1,.95),130*np.sin(A)*(1+.12*np.cos(A))]; v=np.concatenate([np.c_[P,A*0],np.c_[P,A*0+26]]); m.add(v,[[i,i+1,i+41,i+40] for i in range(39)],'Beam'); m.add(np.c_[P,A*0+26],[list(range(39))],'Straw')
    X=np.linspace(-60,285,14); T=np.linspace(0,np.pi,15)
    for k,(e,mt) in enumerate(((0,'Sofa'),(-14,'Mustard'))):
        V=[]
        for x in X: t=(x+60)/360; w=(150+e)*np.sqrt(max(.03,1-t**2.4)); h=(250+e)*(1-t*.55)*np.sqrt(max(.05,1-t**3)); V.append(np.c_[T*0+x,-w*np.cos(T),20+h*np.sin(T)])
        q=[[i*15+j,i*15+j+1,(i+1)*15+j+1,(i+1)*15+j] for i in range(13) for j in range(14)]; m.add(np.concatenate(V),q if k else [a[::-1] for a in q],mt)
    m.tube([(-60,-150*np.cos(t),20+250*np.sin(t)) for t in T],16,'White',8); return m
def paper():                                       # newspaper, folded like a tent
    m=M()
    for s in(-1,1):
        a=np.radians(56); v=np.array([(x,s*d*np.cos(a),d*np.sin(a)) for d in(0,360) for x in(-280,280)]); v[:,2]=360*np.sin(a)-v[:,2]; n=[[0,1,3,2]]; m.add(v,n,'White'); m.add(v,[n[0][::-1]],'White')
        for i in range(9):
            d=50+i*32; w=(500 if i%4==0 else 210); m.box((0 if i%4==0 else -135,s*(d*np.cos(a)+3),360*np.sin(a)-d*np.sin(a)+2),(w,3,18 if i%4==0 else 9),'Black',s*(90-56) if 0 else -s*34,0); i%4 and m.box((135,s*(d*np.cos(a)+3),360*np.sin(a)-d*np.sin(a)+2),(w,3,9),'Black',-s*34,0)
    return m
def bowl(): m=M(); m.lathe((0,0,0),[(150,0),(165,8),(140,78),(128,78),(118,20),(0,18)],'ChipBlue',36); m.lathe((0,0,0),[(126,58),(0,58)],'Water',36); return m
def puddle():
    m=M(); a=np.linspace(0,2*np.pi,49)[:-1]; R=165*(1+.16*np.sin(3*a+1)+.10*np.sin(5*a)); v=np.concatenate([[[0,0,3.2]],np.c_[R*np.cos(a),R*np.sin(a),a*0+3.2],np.c_[R*1.04*np.cos(a),R*1.04*np.sin(a),a*0+.4]]); m.add(v,[[0,1+i,1+(i+1)%48] for i in range(48)]+[[1+i,49+i,49+(i+1)%48,1+(i+1)%48] for i in range(48)],'Water'); return m
def vacuum():                                      # goes towards +X
    m=M(); m.lathe((0,0,12),[(0,0),(150,0),(160,14),(160,52),(148,68),(0,72)],'Black',44); m.lathe((0,0,84),[(60,0),(58,8),(0,10)],'Iron',30); m.cyl((0,0,95),16,5,'GlowRed',18); [ball(m,(148,s*48,52),15,'GlowRed',12) for s in(-1,1)]; m.box((132,0,14),(60,210,14),'Iron')
    for s in(-1,1): [m.box((118+34*np.cos(t),s*120+34*np.sin(t),7),(60,5,4),'Mustard',np.degrees(t)) for t in(0,2.09,4.19)]
    return m
def sausage(): m=M(); t=np.linspace(-1,1,17); m.tube([(0,62*x,18*(x*x)-6) for x in t],[2]+[13+3*np.sqrt(max(0,1-abs(x)**6)) for x in t[1:-1]]+[2],'Sausage',16); [m.box((4,y,18*(y/62)**2+7.5),(22,4,3.5),'Black',25) for y in(-38,-13,13,38)]; [m.tube([(0,s*62,12),(0,s*70,15)],3,'Sausage',6) for s in(-1,1)]; return m
def mouse():
    m=M(); sq(m,(0,0,26),(92,50,48),'Rust',.75); ball(m,(47,0,22),5,'Black',10); [m.cyl((18,s*20,50),13,4,'Gold',16,ax=0) for s in(-1,1)]; [ball(m,(37,s*13,32),4.5,'White',10) for s in(-1,1)]; [ball(m,(40.5,s*13.6,32.6),2.2,'Black',8) for s in(-1,1)]
    [m.cyl((x*24,s*25,10),10,6,'Gold',14,ax=1) for x in(-1,1) for s in(-1,1)]; m.tube([(-45,0,22),(-66,8,18),(-84,-6,14),(-104,6,16)],2.2,'Rust',6); return m
def windkey(): m=M(); m.cyl((0,0,9),3,18,'Gold',10); [m.tube([(0,s*10+9*np.cos(a),26+9*np.sin(a)) for a in np.linspace(0,2*np.pi,16)],3,'Gold',7) for s in(-1,1)]; return m
def alarm():                                       # face towards +X
    m=M(); m.cyl((0,0,44),35,30,'ChipRed',30,ax=0); m.lathe((0,0,44),[(35,15),(35,20),(30,20)],'Gold',30,ax=0); m.cyl((16,0,44),30.5,3,'White',30,ax=0); [m.box((18.3,27*np.sin(a)*.93,44+27*np.cos(a)*.93),(1.5,3,3),'Black') for a in np.arange(12)*np.pi/6]
    m.box((18.8,6,51),(1.5,3,20),'Black',-40,0); m.box((19,-5,47),(1.5,2.4,24),'Black',55,0); [m.lathe((0,s*20,76),[(17,0),(15,9),(8,15),(0,17)],'Gold',18) for s in(-1,1)]; [m.tube([(0,s*18,12),(0,s*30,0)],4,'Gold',8) for s in(-1,1)]; m.tube([(0,0,78),(0,0,98)],2.6,'Gold',8); ball(m,(0,0,99),5,'Gold',10); return m
def fishglass(): m=M(); t=np.linspace(-1.15,.95,14); m.lathe((0,0,0),[(0,2)]+[(40*np.cos(a),38+38*np.sin(a)) for a in t]+[(27,72),(29,75)],'Glass',30); return m
def fishwater(): m=M(); t=np.linspace(-1.12,.55,11); m.lathe((0,0,0),[(0,5)]+[(37.5*np.cos(a),38+36*np.sin(a)) for a in t]+[(0,38+36*np.sin(.55))],'Aqua',28); return m   # squashed when it leaks
def fish(): m=M(); sq(m,(0,0,0),(30,11,17),'Fish',.8,10); m.add([(-13,0,0),(-27,0,11),(-23,0,0),(-27,0,-11)],[[0,1,2],[0,2,3],[2,1,0],[3,2,0]],'Fish'); m.add([(4,0,8),(-8,0,15),(-9,0,7)],[[0,1,2],[2,1,0]],'Fish'); [ball(m,(9,s*4.6,3),3,'White',8) for s in(-1,1)]; [ball(m,(10.5,s*6,3),1.5,'Black',6) for s in(-1,1)]; return m
COL.update(Sofa=((.085,.12,.135),.95,0),Straw=((.42,.26,.10),.85,0),Sausage=((.30,.065,.028),.28,0),Fish=((.75,.20,.02),.35,0),Glass=((.75,.85,.9),.05,0),Aqua=((.10,.35,.5),.05,0))
def srug():
    m=M(); z=0
    for d,h,c in(((2640,1840),4,'Gold'),((2540,1740),6,'Red'),((2160,1360),8,'Gold'),((2110,1310),10,'Black'),((1890,1090),12,'Red')): m.box((0,0,h/2),(*d,h),c)
    for x in(-576,0,576): m.box((x,0,6.9),(496,496,13.8),'Gold',45); m.box((x,0,7.7),(440,440,15.4),'Black',45); m.box((x,0,8.5),(180,180,17),'Red',45)
    [m.box((sx*1370,-880+i*80,2),(90,30,4),'Gold') for sx in(-1,1) for i in range(23)]; return m
SAL=dict(SalonRug=srug,SalonRoom=sroom,SalonFlap=flap,SalonMat=mat,SalonTable=table,SalonStairs=stairs,SalonSofa=sofa,SalonChair=chair,SalonBlock=block,SalonTruck=truck,SalonYarn=yarn,SalonSlipper=slipper,SalonPaper=paper,SalonBowl=bowl,SalonPuddle=puddle,SalonVacuum=vacuum,ItemSausage=sausage,ItemMouse=mouse,ItemMouseKey=windkey,ItemClock=alarm,ItemBowl=fishglass,ItemWater=fishwater,ItemFish=fish)
# mesh, x, y, z, yaw, scale
K=8
LAY=[('SalonRoom',0,0,0,0,1),('Fireplace',HX,0,0,180,K),('SalonRug',900,0,0,0,1),('Armchair',1750,-1600,0,135,K),('Bookcase',-500,-HY,0,90,K),('CellarClock',-2050,-HY+190,0,90,K),('CandleTable',2550,2150,0,0,K),('Chandelier',0,0,HZ,0,K),
 ('SalonMat',-2700,0,0,0,1),('SalonSofa',500,2330,0,-90,1),('SalonTable',-600,650,0,12,1),('SalonStairs',0,0,0,0,1),('SalonChair',-1850,1650,0,-40,1),('SalonTruck',350,-1250,0,25,1),
 ('SalonSlipper',-1700,-750,0,200,1),('SalonSlipper',-1350,-1250,0,150,1),('SalonPaper',1550,1050,0,25,1),('SalonYarn',2350,-2250,0,30,1),('SalonYarn',-2650,-1900,0,200,1),
 ('SalonBowl',1150,-2300,0,0,1),('SalonPuddle',-900,-650,0,0,1),('SalonPuddle',1900,600,0,70,1),
 ('SalonBlock',-1050,-60,0,20,1),('SalonBlock',-1100,110,0,-15,1),('SalonBlock',-1070,25,136,40,1),('SalonBlock',650,-450,0,30,1),('SalonBlock',850,-520,0,5,1),('SalonBlock',250,1350,0,12,1),('SalonBlock',-1150,-2050,0,35,1),('SalonBlock',-1120,-2220,0,10,1),('SalonBlock',2450,-900,0,50,1),('SalonBlock',2500,1100,0,18,1),('SalonBlock',-2400,900,0,33,1),('SalonBlock',-2250,-350,0,60,1),('SalonBlock',1050,480,0,70,1)]
import math
def fixstairs():      # against the end of the table
    a=math.radians(12); L=480+115+9*62-6; i=[k for k,l in enumerate(LAY) if l[0]=='SalonStairs'][0]; LAY[i]=('SalonStairs',round(-600-L*math.cos(a)),round(650-L*math.sin(a)),0,12,1)
fixstairs()
