# courses of the living room, and the box with a boxing glove. Everything is in the space of the room
import numpy as np
from salon import *
def book(m,x,y,z,h,w,d,c,yaw): m.box((x,y,z+h/2),(w,d,h),c,yaw); a=np.radians(yaw); m.box((x+7*np.cos(a),y+7*np.sin(a),z+h/2),(w-4,d+4,h-10),'White',yaw)
def pile(m,x,y,h,seed,w=170,d=140):
    r=np.random.default_rng(seed); n=max(2,round(h/36)); e=h/n; yaw=r.uniform(0,180)
    for i in range(n): book(m,x+r.uniform(-5,5),y+r.uniform(-5,5),i*e,e,w+r.uniform(-6,10),d+r.uniform(-6,10),BK[(seed+i*3)%8],yaw+r.uniform(-9,9))
def spool(m,x,y,h): m.cyl((x,y,7),68,14,'Wood',30); m.cyl((x,y,h-7),68,14,'Wood',30); m.cyl((x,y,h/2),50,h-26,'Red',30); [m.lathe((x,y,14+i*(h-28)/6),[(50,0),(54,(h-28)/12),(50,(h-28)/6)],'ChipRed',30) for i in range(6)]
def tin(m,x,y,z,h,c,r=64): m.cyl((x,y,z+h/2),r-3,h,'Iron',32); m.cyl((x,y,z+h/2),r-1,h*.72,c,32); m.cyl((x,y,z+h/2),r,h*.22,'White',32); [m.lathe((x,y,q),[(r-3,-4),(r+1,-4),(r+1,0),(r-8,0)],'Iron',32) for q in(z+h,z+6)]; m.cyl((x,y,z+h-3),r-6,4,'Iron',32)
def shelf(m,y,z,x0,w,c='Wood'):             # fixed to the wall at +X
    m.box(((x0+HX)/2,y,z-9),(HX-x0,w,18),c)
    for s in(-1,1): m.tube([(HX-8,y+s*w*.3,z-90),(HX-30,y+s*w*.3,z-60),(x0+40,y+s*w*.3,z-20)],6,'Iron',8)
def pencil(m,y,z,x0,r,c): m.cyl(((x0+HX)/2,y,z-r*.87),r,HX-x0,c,6,ax=0); m.cyl((x0-14,y,z-r*.87),r*.92,28,'Iron',16,ax=0); m.cyl((x0-44,y,z-r*.87),r*.9,34,'ChipRed',16,ax=0)
def hanging(m,x,y,z,c):                       # flower pot turned over, on a rope
    m.cyl((x,y,z-6),66,12,c,30); m.lathe((x,y,z-86),[(0,0),(38,0),(56,74),(62,74)],c,30)
def rope(m,x,y,z): [m.tube([(x+58*np.cos(a),y+58*np.sin(a),z-4),(x+20*np.cos(a),y+20*np.sin(a),z+330),(x,y,z+420)],3.5,'Straw',6) for a in(.5,2.6,4.7)]; m.tube([(x,y,z+420),(x,y,HZ)],5,'Straw',6)      # nobody bumps into it
R=1096/16.
STEPS=[(1520,-2600,58),(1745,-2480,60),(1970,-2620,68),(2195,-2480,60),(2430,-2620,68),(2690,-2500,60),(2965,-2590,90),(3105,-2290,65),(3070,-2050,36),(3110,-1800,55),(3105,-1430,30),(3070,-1130,36),(2870,-1190,62),(3105,-960,55),(2860,-875,62)]
def big():                                    # up to the mantel of the fireplace
    m=M(); H=lambda i:(i+1)*R; P=STEPS
    spool(m,*P[0][:2],H(0)); tin(m,*P[1][:2],0,H(1),'Mustard'); pile(m,*P[2][:2],H(2),3)
    x,y=P[3][:2]; h=H(3); m.lathe((x,y,0),[(0,0),(66,0),(68,10),(68,h-60),(56,h-34),(56,h-30)],'Bottle',32); m.cyl((x,y,h-16),64,32,'Gold',32); m.cyl((x,y,h*.45),69,90,'White',32); m.cyl((x,y,h*.45),70,20,'Red',32)
    pile(m,*P[4][:2],H(4),7,175,150); x,y=P[5][:2]; q=H(5)/3; [tin(m,x+a,y+b,i*q,q,c,66) for i,(a,b,c) in enumerate(((0,0,'ChipBlue'),(6,-5,'Red'),(-3,4,'Green')))]
    x,y=P[6][:2]; q=H(6)/3
    for i,(c,a) in enumerate((('Cloth',4),('Rust',-5),('Mustard',2))): m.box((x,y,q*(i+.5)),(190,190,q-3),c,a); m.box((x,y,q*(i+.5)),(193,34,q-2),'White',a); m.box((x,y,q*(i+1)-12),(198,198,24),c,a)
    shelf(m,P[7][1],H(7),3020,140); [pencil(m,P[8][1]+s*22,H(8),2950,25,c) for s,c in((-1,'Mustard'),(1,'Green'))]; shelf(m,P[9][1],H(9),3045,110,'Beam')
    y=P[10][1]; z=H(10); m.box((3105,y,z-6),(52,360,12),'Mustard'); [m.box((3105+(14 if i%5 else 8),y-170+i*17,z+.4),(18 if i%5 else 30,2.5,1),'Black') for i in range(21)]; [m.tube([(HX-8,y+s*140,z-50),(3105,y+s*140,z-14)],7,'Iron',8) for s in(-1,1)]
    [pencil(m,P[11][1]+s*22,H(11),2955,25,c) for s,c in((-1,'ChipBlue'),(1,'Red'))]; hanging(m,*P[12][:2],H(12),'Rust'); shelf(m,P[13][1],H(13),3040,110,'Beam'); hanging(m,*P[14][:2],H(14),'ChipBlue'); return m
def ropes(): m=M(); [rope(m,*STEPS[i][:2],(i+1)*R) for i in(12,14)]; return m
SMALL=dict(Table=(362,[(-1865,455),(-1680,300),(-1490,445),(-1258,505)]),Arm=(384,[(1330,-2060),(1140,-1975),(1185,-1750),(1240,-1530),(1403,-1381)]),Chair=(281,[(-1720,2340),(-1545,2160),(-1630,1915)]))
PIV=dict(Table=(-1590,420),Arm=(1240,-1740),Chair=(-1640,2140))
def small(k):
    top,P=SMALL[k]; m=M(); n=len(P)+1; ox,oy=PIV[k]
    for i,(x,y) in enumerate(P): pile(m,x-ox,y-oy,top*(i+1)/n,dict(Table=1,Arm=4,Chair=9)[k]+i*5)
    return m
def star(m,x,y,z,r,c,ax,s):
    a=np.arange(10)*np.pi/5+np.pi/2; R_=np.where(np.arange(10)%2,r*.45,r); p=np.zeros((11,3)); u=(1,2) if ax==0 else (0,2); p[1:,u[0]]=R_*np.cos(a); p[1:,u[1]]=R_*np.sin(a); p+= [x,y,z]; t=[[0,1+i,1+(i+1)%10] for i in range(10)]; m.add(p,t if (s>0)==(ax==0) else [q[::-1] for q in t],c)
def jbox():
    m=M(); 
    for s in(-1,1): m.box((s*37,0,37),(6,80,74),'ChipRed'); m.box((0,s*37,37),(68,6,74),'ChipBlue'); star(m,s*40.6,0,37,25,'Mustard',0,s); star(m,0,s*40.6,37,25,'White',1,s)
    m.box((0,0,3),(74,74,6),'Beam'); [m.box((a*38,b*38,37),(8,8,76),'Gold') for a in(-1,1) for b in(-1,1)]; return m
def jlid(): m=M(); m.box((40,0,3),(84,84,6),'Mustard'); star(m,40,0,6.4,1,'Red',0,1); m.box((40,0,7),(40,40,2),'ChipRed',45); return m        # hinge at the origin
def jcrank(): m=M(); m.cyl((0,7,0),4,14,'Gold',12,ax=1); m.box((0,14,11),(7,5,28),'Gold'); m.cyl((0,24,23),5,18,'ChipRed',14,ax=1); return m    # turns around Y
def jspring(): m=M(); t=np.linspace(0,1,90); m.tube(np.c_[17*np.cos(t*38),17*np.sin(t*38),t*100],2.6,'Iron',7); return m                         # 100 high
def jglove():
    m=M(); m.cyl((0,0,8),17,20,'White',24); m.cyl((0,0,8),17.6,5,'ChipBlue',24); sq(m,(0,0,42),(56,50,58),'ChipRed',.75,14); sq(m,(14,0,56),(40,48,34),'ChipRed',.8,12); sq(m,(6,29,36),(24,20,40),'ChipRed',.85,12,15); return m
[SAL.pop(k) for k in('SalonStairs','SalonPuddle','ItemBowl','ItemWater','ItemFish')]
SAL.update(SalonClimb=big,SalonRopes=ropes,SalonPilesTable=lambda:small('Table'),SalonPilesArmchair=lambda:small('Arm'),SalonPilesChair=lambda:small('Chair'),ItemBox=jbox,ItemLid=jlid,ItemCrank=jcrank,ItemSpring=jspring,ItemGlove=jglove)
LAY[:]=[l for l in LAY if l[0] not in('SalonStairs','SalonPuddle')]+[('SalonClimb',0,0,0,0,1),('SalonRopes',0,0,0,0,1)]+[('SalonPiles'+n,*PIV[k],0,0,1) for k,n in(('Table','Table'),('Arm','Armchair'),('Chair','Chair'))]
