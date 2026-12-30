from studio import *
# the coin and the names are gone: there is room for the beers
_old=boartable
def boartable2():
    m=table(95,310,84); m.box((0,0,84.4),(70,284,1.2),'Felt')
    m.box((-8,108,91),(26,36,13),'Iron'); m.box((-8,108,98.4),(27.5,37.5,2),'Gold'); m.box((-8,108,99.8),(1.4,12,.8),'Black')
    for x,y in((-28,-36),(-28,-66)): m.lathe((x,y,0),[(12.5,85),(12.5,85.7),(11.2,85.7),(11.2,85.4),(0,85.4)],'Gold',40); m.lathe((x,y,0),[(11.2,85.5),(0,85.55)],'Mustard' if y<-50 else 'Black',40)
    m.box((2,-112,86),(52,62,2),'Wood'); [m.box((2+s*26,-112,88),(2.4,64,5),'Beam') for s in(-1,1)]; [m.box((2,-112+s*31,88),(54,2.4,5),'Beam') for s in(-1,1)]
    for y in(-1,1): m.box((7,y*42,85.6),(24,16,1.6),'Red'); m.box((7,y*42,85.2),(27,19,1.2),'Gold')
    m.merge(bottle(5,30,'Bottle'),(38,64,85)); return m
def mug():        # pivot in the middle of its handle side, 16 high. Handle on -Y
    m=M(); m.lathe((0,0,-8),[(0,0),(6.4,0),(6.8,1.6),(6.2,3),(6.2,16),(5.4,16),(5.4,1.4),(0,1.4)],'Wood',16); [m.lathe((0,0,-8),[(6.4,z),(6.7,z),(6.7,z+1.4),(6.4,z+1.4)],'Iron',16) for z in(3.4,12.6)]
    m.tube([(0,-6,4),(0,-10,4),(0,-11.4,0),(0,-10,-4),(0,-6,-4)],1.1,'Iron',7); return m
def beer(): m=M(); m.cyl((0,0,0),5.3,1,'Mustard',16); [ball(m,(3.4*np.cos(a)*(i%2*.6+.4),3.4*np.sin(a)*(i%2*.6+.4),1.0),2.2,'White',8,1,.7) for i,a in enumerate(np.linspace(0,5.6,8))]; return m
def bjtable():    # the player is on the -X side
    m=M(); n=24; A=np.linspace(pi/2,3*pi/2,n+1); R=lambda r,z,k=1.45: [(30+r*np.cos(a),r*k*np.sin(a),z) for a in A]
    def slab(r,z0,z1,mt):
        T_=R(r,z1); B=R(r,z0); m.add(T_+[(30,0,z1)],[[i+1,i,n+1] for i in range(n)],mt); m.add(B+[(30,0,z0)],[[i,i+1,n+1] for i in range(n)],mt); m.add(B+T_,[[i+1,i,n+1+i,n+2+i] for i in range(n)],mt); m.add([B[0],B[-1],T_[-1],T_[0]],[[1,0,3,2]],mt)
    slab(70,78,84,'Wood'); slab(66,83,84.8,'Felt'); m.tube([(x,y,84.6) for x,y,_ in R(68,0)],3.0,'Beam',8); m.box((30,0,84),(6,200,7),'Beam')
    m.lathe((0,0,0),[(0,0),(30,0),(27,6),(8,14),(7,60),(20,78),(0,78)],'Beam',16)
    m.lathe((-22,-42,0),[(12.5,84.8),(12.5,85.5),(11.2,85.5),(11.2,85.2),(0,85.2)],'Gold',40); m.lathe((-22,-42,0),[(11.2,85.3),(0,85.35)],'Black',40)
    [m.tube([(x+a*np.cos(t),b*np.sin(t),85) for t in np.linspace(pi*.62,pi*1.38,14)],.5,'Gold',5) for x,a,b in((40,50,78),)]
    m.box((16,66,91),(26,14,12),'Black',12,1); m.box((8,66,90),(6,11,7),'White',12,1); m.box((3,66,86.5),(6,12,3),'Gold'); return m
def spytv():      # against the wall, screen towards +X
    m=M(); m.box((0,0,34),(60,104,68),'Wood'); [m.box((31,0,z),(3,106,7),'Beam') for z in(6,62)]; [m.box((31,y*50,34),(3,7,66),'Beam') for y in(-1,1)]
    m.box((-4,0,106),(52,96,74),'Beam'); m.box((-32,0,106),(12,62,46),'Black'); m.box((23,-9,106),(4,72,62),'Black'); m.box((23.6,38,106),(4,14,62),'Iron')
    n=9; Y=np.linspace(-31,31,n); Z=np.linspace(-26,26,n); V=[(25.5+3.4*(1-(y/31)**2)*(1-(z/26)**2),y-9,106+z) for z in Z for y in Y]; m.add(V,[[i*n+j,i*n+j+1,(i+1)*n+j+1,(i+1)*n+j] for i in range(n-1) for j in range(n-1)],'GlowScreen')
    [m.cyl((27,38,z),4.6,4,'Gold',14,ax=0) for z in(124,110)]; m.lathe((26,38,92),[(0,0),(3.4,0),(3.4,3),(2.4,5),(0,5.4)],'GlowRed',14,ax=0); [m.box((26,38,z-14),(1,9,1),'Black') for z in(96,93,90)]
    [m.tube([(-6,0,142),(-10,s*42,196)],[1,.6],'Iron',6) for s in(-1,1)]; [ball(m,(-10,s*42,196),2,'Gold',8) for s in(-1,1)]; m.lathe((-6,0,143),[(9,0),(7,4),(0,5)],'Black',12)
    m.lathe((14,30,143),[(0,0),(9,1),(11,7),(10,14),(6,18),(0,19)],'White',14); [ball(m,(22.6,30+s*4,153),2.4,'Black',8) for s in(-1,1)]; m.tube([(-20,-44,70),(-24,-56,40),(-24,-54,2)],1.2,'Black',6); return m
DP=dict(BoarTable=boartable2,BeerMug=mug,Beer=beer,BlackjackTable=bjtable,SpyScreen=spytv)
