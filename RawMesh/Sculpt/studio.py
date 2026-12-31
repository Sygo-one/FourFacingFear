from manor import *
# ---- figure: every part hangs from its joint. Faces +X
def ball(m,c,r,mat,n=12,sx=1,sz=1): a=np.linspace(-pi/2,pi/2,8); m.lathe(c,[(max(0,r*np.cos(t)*sx),r*np.sin(t)*sz) for t in a],mat,n)
def torso():
    m=M(); z=np.array([-6,0,8,20,34,44,50,53]); rx=np.array([10,13,12,11,14,14.5,9,4]); ry=np.array([13,16,15,14,18,20,12,4]); A=np.linspace(0,2*pi,21)
    R=np.concatenate([np.c_[a*np.cos(A),b*np.sin(A),A*0+k] for a,b,k in zip(rx,ry,z)]); f=[[i*21+j,i*21+j+1,(i+1)*21+j+1,(i+1)*21+j] for i in range(7) for j in range(20)]
    m.add(R[:21*3],[q for q in f if max(q)<63],'Black'); m.add(R,[q for q in f if min(q)>=42],'Shirt'); m.add(np.r_[R[:21],[[0,0,-6]]],[[j+1,j,21] for j in range(20)],'Black')
    m.cyl((0,0,54),4,8,'White',12); [ball(m,(14.6-abs(k-26)*.05,0,k),1.4,'White',8) for k in(18,27,36)]; m.box((14.6,0,45),(2.5,5,4),'ChipRed'); [m.box((14.4,s*5,45),(2,7,7),'ChipRed',s*12,0) for s in(-1,1)]; return m
def head(player):
    m=M(); prof=[(0,0),(6,1),(10,6),(12,13),(12.5,20),(10.5,27),(6,31),(0,32.5)]; m.lathe((0,0,2),prof,'White',20)
    if player:
        for s in(-1,1): ball(m,(10.5,s*5.4,21),5.2,'White',14); ball(m,(14.6,s*4.0+1.2,21+s*1.1),2.4,'Black',10)
        ball(m,(13.5,0,14.5),2.7,'ChipRed',12); m.tube([(11.6,-6,11),(12.8,-3,8.6),(13,0,7.9),(12.8,3,8.6),(11.6,6,11)],.9,'Black',6); [m.box((11.2,s*5.6,28.4),(2.5,7,1.6),'Black',s*14,0) for s in(-1,1)]
        m.lathe((0,0,2),[(12.9,20),(12,25),(9,30),(4,33.6),(0,34)],'Beam',20,95,265); [ball(m,(0,s*12.6,18),2.8,'White',8) for s in(-1,1)]
    else:
        for s in(-1,1): m.cyl((11.4,s*4.8,20),2.0,1.6,'Black',12,ax=0); m.cyl((10.7,s*7.0,13.5),2.6,1.2,'ChipRed',12,ax=0)
        m.tube([(9.6,-7.6,13.8),(11.6,-4.4,10.4),(12.2,0,9.2),(11.6,4.4,10.4),(9.6,7.6,13.8)],.7,'Black',6); [m.box((12.0-abs(y)*.12,y,10+abs(y)*.28),(1.6,.5,3),'Black') for y in(-5,-2.5,0,2.5,5)]; m.box((11.2,3.2,26.5),(2.4,.5,9),'Black',14,0); m.box((11.5,1.6,24),(2.4,5,.5),'Black',10,0)
    return m
def uarm(): m=M(); ball(m,(0,0,0),6.4,'Shirt'); m.lathe((0,0,0),[(4.4,-27),(5.2,-14),(5.9,-2)],'Shirt',12); ball(m,(0,0,-28),4.6,'Gold',10); return m
def farm(): m=M(); m.lathe((0,0,0),[(0,-20),(3.2,-20),(4.2,-2)],'White',12); m.lathe((0,0,0),[(4.4,-20),(4.8,-16)],'Shirt',12); ball(m,(0,0,-25),5.2,'White',12); m.tube([(3,0,-23),(6.5,0,-26),(7,0,-29)],1.9,'White',7); [m.tube([(0,y,-28),(.8,y*1.2,-34)],1.5,'White',6) for y in(-3,0,3)]; return m
def thigh(): m=M(); ball(m,(0,0,0),8,'Black'); m.lathe((0,0,0),[(5.6,-43),(6.6,-22),(7.8,-3)],'Black',12); ball(m,(0,0,-44),5.6,'Gold',10); return m
def shin(): m=M(); m.lathe((0,0,0),[(4.4,-40),(5.6,-14),(5.4,-2)],'Black',12); m.lathe((5,0,-46),[(0,0),(6.5,0),(6,5),(3,8),(0,8)],'ChipRed',12); m.box((-1,0,-43),(12,9,6),'ChipRed'); m.box((4,0,-45.4),(20,11,1.6),'White'); return m
def hat(): m=M(); m.lathe((0,0,0),[(0,-1),(19,-1),(20,1),(12,1.5),(12,30),(0,30)],'Black',24); m.lathe((0,0,0),[(12.4,2),(12.4,8)],'ChipRed',24); m.box((0,0,30.4),(1,1,.5),'Black'); return m
def veil():
    m=M(); [ball(m,(10*np.cos(a),12*np.sin(a),1+2*np.cos(a*3)),3.4,k,8) for a,k in zip(np.linspace(-pi/1.7,pi/1.7,9),['White','ChipRed']*5)]
    A=np.linspace(pi*.42,pi*1.58,17); rows=[(12,14,2),(17,19,-14),(21,24,-34),(24,29,-58)]; V=np.concatenate([np.c_[(a+1.4*np.cos(A*14))*np.cos(A),(b+1.4*np.cos(A*14))*np.sin(A),A*0+k] for a,b,k in rows]); f=[[i*17+j,i*17+j+1,(i+1)*17+j+1,(i+1)*17+j] for i in range(3) for j in range(16)]; m.add(V,f,'White'); m.add(V,[q[::-1] for q in f],'White')
    m.lathe((0,0,0),[(14,1),(11,6),(6,9),(0,10)],'White',18); return m
def moustache():
    m=M(); [m.tube([(1,0,0),(1.6,s*4,1.6),(1,s*9,-1),(-1,s*13.5,1.5),(-2.5,s*15,6),(-2,s*12.5,8)],[2.6,3.2,2.6,1.9,1.3,.7],'Black',8) for s in(-1,1)]; return m
def duck():
    m=M(); ball(m,(-1,0,7),9,'Mustard',16,1.0,.78); ball(m,(6,0,19),6.4,'Mustard',14); m.lathe((12,0,18),[(3,-1),(0,4)],'ChipRed',10); m.box((14.5,0,18),(8,6.5,1.6),'Rust'); m.box((14,0,16.2),(6,5.5,1.2),'Rust'); [ball(m,(10.4,s*3.6,21.4),1.3,'Black',8) for s in(-1,1)]; m.tube([(-8,0,9),(-13,0,14),(-14,0,18)],[4,2.4,.6],'Mustard',8); [m.box((-2,s*8.6,8),(11,2,6),'Mustard',s*8,2) for s in(-1,1)]; return m
def glasses():
    m=M(); 
    for s in(-1,1): m.cyl((0,s*6.4,0),5.8,1.8,'ChipRed',18,ax=0); m.cyl((.8,s*6.4,0),4.6,1.4,'Black',18,ax=0); m.tube([(0,s*12,1),(-8,s*13.4,1),(-13,s*13,0)],.8,'ChipRed',5)
    m.box((0,0,1.5),(1.6,3,1.6),'ChipRed'); return m
def buoy():
    m=M(); n=24; k=10; a=np.arange(n+1)*2*pi/n; b=np.arange(k+1)*2*pi/k; V=np.array([[(23+7*np.cos(q))*np.cos(p),(25+7*np.cos(q))*np.sin(p),7*np.sin(q)] for p in a for q in b]); 
    for i in range(n): m.add(V[[i*(k+1)+j for j in range(k+1)]+[(i+1)*(k+1)+j for j in range(k+1)]],[[j,k+1+j,k+2+j,j+1] for j in range(k)],'White' if (i//3)%2 else 'ChipRed')
    m.tube([(28,0,4),(34,0,14),(36,0,24)],[5,4,3.4],'White',10); ball(m,(37,0,28),5,'White',12); m.box((43,0,27),(6,4,2.2),'Rust'); [ball(m,(40.6,s*3,30),1,'Black',6) for s in(-1,1)]; return m
def camera():        # lens at the pivot, looks +X, floor at -150
    m=M(); m.box((-26,0,0),(26,34,34),'Wood'); m.box((-12,0,0),(3,38,38),'Beam'); [m.box((-39-i*0,0,0),(3,38,38),'Beam') for i in(0,)]
    m.cyl((-7,0,0),9,9,'Gold',20,ax=0); m.cyl((-1.8,0,0),10.5,3,'Gold',20,ax=0); m.cyl((-.4,0,0),8,1.6,'Black',20,ax=0)
    for a in(0,2.1,4.2): m.tube([(-26+4*np.cos(a),4*np.sin(a),-18),(-26+42*np.cos(a),42*np.sin(a),-149)],2.2,'Beam',7)
    m.cyl((-26,0,-20),9,5,'Gold',14); X=np.linspace(-1,1,13); T=[(-40,19),(-54,24),(-64,25)]
    V=[]; 
    for x,z0,w in((-14,19.6,19),(-40,20.4,20),(-56,14,24),(-66,-14,25),(-68,-44,27)): V+= [(x+1.5*np.cos(q*17),w*q,z0) for q in X]
    f=[[i*13+j,i*13+j+1,(i+1)*13+j+1,(i+1)*13+j] for i in range(4) for j in range(12)]; m.add(V,f,'Black'); m.add(V,[q[::-1] for q in f],'Black')
    for s in(-1,1): W=[(-14,s*19.4,20),(-40,s*20.4,20.6),(-56,s*24,14),(-66,s*25,-14),(-68,s*27,-44),(-42,s*22,-40),(-15,s*20,-22)]; m.add(W,[[0,1,5,6],[1,2,3,5],[3,4,5,5][:3]],'Black'); m.add(W,[[6,5,1,0],[5,3,2,1],[5,4,3]],'Black')
    m.tube([(-20,17,20),(-20,24,40),(-20,24,58)],1.2,'Gold',6); m.lathe((-18,24,62),[(0,-3),(5,-2),(15,3),(16,5),(12,5),(0,1)],'Iron',18,ax=0); ball(m,(-13,24,62),3.6,'White',10); return m
def backdrop():
    m=M(); m.cyl((0,0,292),5,650,'Gold',14,ax=1); [ball(m,(0,s*328,292),9,'Gold') for s in(-1,1)]; [m.tube([(4,s*318,0),(4,s*318,300)],3.4,'Iron',8) for s in(-1,1)]; [m.tube([(-26,s*318,1),(30,s*318,1)],3,'Iron',7) for s in(-1,1)]; m.cyl((-2,0,6),3,640,'Beam',10,ax=1); return m
def curtain():         # between the backdrop and the wall: nobody goes behind
    m=M(); n=70; y=np.linspace(-82,82,n); x=5.5*np.sin(np.arange(n)*.95)+2*np.sin(np.arange(n)*.37); v=np.concatenate([np.c_[x,y,y*0+1],np.c_[x*.8,y,y*0+296]]); q=[[i,i+1,i+n+1,i+n] for i in range(n-1)]; m.add(v,q,'Red'); m.add(v,[a[::-1] for a in q],'Red'); m.cyl((0,0,298),3.4,166,'Gold',12,ax=1); [m.lathe((0,k,293),[(0,-3),(5,0),(0,3)],'Gold',8) for k in range(-75,80,25)]; return m
def mark(): m=M(); [m.box((0,0,.4),(46,7,.8),'ChipRed',a) for a in(45,-45)]; return m
def spot():          # studio lamp, lights towards +X
    m=M(); [m.tube([(0,0,60),(34*np.cos(a),34*np.sin(a),1)],1.6,'Iron',6) for a in(0,2.1,4.2)]; m.tube([(0,0,50),(0,0,205)],1.8,'Iron',7); m.box((-6,0,212),(20,22,22),'Black'); m.lathe((4,0,212),[(9,0),(26,16)],'Black',20,ax=0); m.lathe((4,0,212),[(25,16),(8,1)],'White',20,ax=0); m.lathe((6,0,212),[(6,0),(6.5,5),(0,9)],'Glow',12,ax=0); [m.box((23,s*27,212),(1.5,14,34),'Black',s*20,2) for s in(-1,1)]; return m
def rack():
    m=M(); m.box((0,0,84),(46,330,5),'Wood'); [m.box((x*18,y*156,41),(6,6,82),'Beam') for x in(-1,1) for y in(-1,1)]; m.box((0,0,24),(40,318,4),'Wood'); m.box((-24,0,150),(4,330,5),'Beam'); [m.box((-24,y*160,118),(5,5,66),'Beam') for y in(-1,1)]; m.box((-22,0,113),(1,318,54),'Red')
    r=np.random.default_rng(4); [m.box((r.uniform(-8,8),y,34),(24,30,17),r.choice(['Red','Rust','Cloth','Beam']),r.uniform(-9,9)) for y in np.linspace(-130,130,7)]; [ball(m,(-20,y,154),3.2,'Glow',10) for y in np.linspace(-150,150,9)]; return m
def box_(): m=M(); m.box((0,0,8),(120,330,16),'Wood'); [m.box((x*58,0,20),(5,334,40),'Beam') for x in(-1,)]; [m.box((0,y*165,16),(122,6,32),'Beam') for y in(-1,1)]; return m
def pframe(): m=M(); [m.box((1.5,s*49,0),(5,6,72),'Gold') for s in(-1,1)]; [m.box((1.5,0,s*34),(5,104,6),'Gold') for s in(-1,1)]; m.box((0,0,0),(2,96,66),'Beam'); return m
STU=dict(FigureTorso=torso,FigureHead=lambda:head(1),FigureDummyHead=lambda:head(0),FigureUpperArm=uarm,FigureForearm=farm,FigureThigh=thigh,FigureShin=shin,PropHat=hat,PropVeil=veil,PropMoustache=moustache,PropDuck=duck,PropGlasses=glasses,PropBuoy=buoy,StudioCamera=camera,StudioBackdrop=backdrop,StudioMark=mark,StudioCurtain=curtain,StudioLamp=spot,StudioRack=rack,StudioCrate=box_,StudioFrame=pframe)
COL.update(Mustard=((.55,.30,.02),.45,0),Shirt=((.25,.02,.02),.8,0))
# joints: offset of each part from its parent
J=dict(Torso=('Pelvis',(0,0,0)),Head=('Torso',(0,0,55)),UpperArmL=('Torso',(0,-20,43)),UpperArmR=('Torso',(0,20,43)),ForearmL=('UpperArmL',(0,0,-28)),ForearmR=('UpperArmR',(0,0,-28)),ThighL=('Pelvis',(0,-9,-2)),ThighR=('Pelvis',(0,9,-2)),ShinL=('ThighL',(0,0,-44)),ShinR=('ThighR',(0,0,-44)))
# pelvis height, then rotations (pitch, yaw, roll) of Pelvis Torso Head UpperArmL ForearmL UpperArmR ForearmR ThighL ShinL ThighR ShinR
o=(0,0,0)
POSES=dict(
 Stand=(92,o,o,o,(0,0,7),o,(0,0,-7),o,o,o,o,o),
 ArmsUp=(92,o,(-4,0,0),(10,0,0),(0,0,158),(0,0,6),(0,0,-158),(0,0,-6),(0,0,6),o,(0,0,-6),o),
 Disco=(91,(0,0,0),(0,0,8),(0,0,-6),(0,0,52),(0,0,-128),(0,0,-140),o,(0,0,14),(0,0,0),(0,0,-10),(0,0,4)),
 Sit=(12,(0,0,0),(-6,0,0),(8,0,0),(-28,0,10),(0,0,0),(-28,0,-10),(0,0,0),(88,0,10),(2,0,0),(88,0,-10),(2,0,0)),
 UpsideDown=(102,(0,0,180),o,(0,0,0),(0,0,150),(0,0,20),(0,0,-150),(0,0,-20),(0,0,24),o,(0,0,-24),o),
 Flamingo=(92,o,(0,0,0),o,(0,0,92),(0,0,60),(0,0,-92),(0,0,-60),o,o,(62,0,-4),(-112,0,0)))
