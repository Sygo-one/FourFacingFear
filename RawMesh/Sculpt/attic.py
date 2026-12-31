# attic of the den, its piano, and everything that falls through the ceiling. Same origin as the den: the doorstep
from studio import *; import props, cellar
COL.update(Straw=((.42,.26,.10),.85,0))
Z0=334.; HX0,HX1,HYH=770.,930.,100.       # top of the floor, then the hole above the boar
def den_room():
    """same room as before, with a hole in the ceiling"""
    m=props.room(); v=np.concatenate(m.v); K=[]; 
    for q,k in zip(m.f,m.m):
        P=v[q]; big=k=='Wood' and P[:,2].min()>=319.9 and np.ptp(P[:,0])>900 or (k=='Wood' and P[:,2].min()>=319.9 and np.ptp(P[:,1])>900)
        if not big: K.append((q,k))
    m.f=[q for q,_ in K]; m.m=[k for _,k in K]
    for c,d in(((HX0-10)/2,0),(HX0+10,920)),(((HX1+1010)/2,0),(1010-HX1,920)): m.box((c[0],c[1],325),(d[0],d[1],10),'Wood')
    for s in(-1,1): m.box(((HX0+HX1)/2,s*(HYH+460)/2,325),(HX1-HX0,460-HYH,10),'Wood')
    return m
def plankrow(m,x0,x1,y0,y1,z,t,mat,w,seed,gap=.7,ends=0):
    r=np.random.default_rng(seed); n=max(1,int(round((y1-y0)/w))); w=(y1-y0)/n
    for i in range(n): a,b=(r.uniform(-ends,ends) for _ in(0,1)); m.box(((x0+a+x1+b)/2,y0+w*(i+.5),z-t/2+r.uniform(-.15,.15)),(x1+b-x0-a,w-gap,t),mat)
ZONES=((330,400),(505,590),(680,745))      # boards that creak
def attic():
    m=M(); r=np.random.default_rng(5); T=3.4
    X=[0]+[a for z in ZONES for a in z]+[HX0]
    for i in range(len(X)-1):
        creak=i%2==1; plankrow(m,X[i]+.5,X[i+1]-.5,-450,450,Z0+(.5 if creak else 0),T+(.5 if creak else 0),'Straw' if creak else 'Wood',30 if not creak else 38,i+3,1.0 if creak else .7)
    plankrow(m,HX1,1000,-450,450,Z0,T,'Wood',30,31); [plankrow(m,HX0,HX1,s*HYH if s>0 else -450,450 if s>0 else -HYH,Z0,T,'Wood',29,40+s) for s in(-1,1)]
    for a,b in ZONES:      # nails and light between the bad boards
        for y in np.arange(-430,440,38): [m.lathe((x,y,Z0+.5),[(1.5,0),(1.2,.7),(0,.9)],'Iron',6) for x in(a+5,b-5)]
    for i in range(20): x=r.uniform(40,980); y=r.uniform(-300,300); (HX0-40<x<HX1+40 and abs(y)<HYH+20) or m.box((x,round(y/30)*30+.0,Z0+.12),(r.uniform(35,110),.8,.3),'Glow')
    for s in(-1,1): m.box((470,s*56,Z0+1.0),(600,5,2),'Iron'); m.box((770-2,s*56,Z0+4),(4,9,8),'Iron')     # rails
    # roof: planks, rafters, purlins
    H,E=330.,62.; 
    for s in(-1,1):
        a=np.arctan2(H-E,450); L=np.hypot(H-E,450); 
        for k in range(12):
            t0,t1=k/12,(k+1)/12; y0,y1=s*450*(1-t0),s*450*(1-t1); z0,z1=Z0+E+(H-E)*t0,Z0+E+(H-E)*t1; c=(1000/2,(y0+y1)/2,(z0+z1)/2); V=np.array([[x,y,z] for x in(-10,1010) for y,z in((y0,z0),(y1,z1),(y1,z1+6),(y0,z0+6))],float); m.add(V,[[0,1,5,4],[4,5,1,0]],'Wood')
        for x in(14,200,390,580,755,945,988): m.tube([(x,s*446,Z0+E-4),(x,s*8,Z0+H-10)],6.5,'Beam',4)
        m.box((500,s*446,Z0+E/2),(1020,8,E+4),'Wood'); m.box((500,s*300,Z0+E+(H-E)*(1-300/450)-14),(1020,11,13),'Beam')
    m.box((500,0,Z0+H-12),(1020,15,18),'Beam')
    for x in(390,755): m.box((x,0,Z0+232),(13,300,14),'Beam')      # tie beams, above the heads
    for x,s in((-6,1),(1006,-1)):                                   # gables
        for i in range(30): y=-450+30*(i+.5); h=E+(H-E)*(1-min(1,abs(y)/450))+14; m.box((x,y,Z0+h/2),(9,29.2,h),'Wood')
    m.box((-1,0,Z0+100),(3,112,200),'Beam'); [m.box((1.5,k*54,Z0+100),(4,8,200),'Iron') for k in(-1,1)]          # small door where the players come from
    m.lathe((999,0,Z0+215),[(0,0),(34,0),(34,-4),(27,-4)],'Beam',20,ax=0); m.cyl((1000.5,0,Z0+215),27,1,'Night',20,ax=0); m.box((998,0,Z0+215),(3,3,54),'Beam'); m.box((998,0,Z0+215),(3,54,3),'Beam')
    # old things near the walls: nothing on the way
    st=cellar.CEL
    for n,p,y in(('Crib',(150,-292,Z0),10),('Mirror',(300,292,Z0),-100),('Wheelchair',(560,-285,Z0),70),('Gramophone',(480,300,Z0),-90),('Clock',(985-20,-215,Z0),180),('Dummy',(900,220,Z0),200)): m.merge(st[n](),p,y)
    for x,y,k in((60,-280,48),(75,275,60),(640,315,52),(690,300,36),(260,-330,40)): m.box((x,y,Z0+k/2),(k*1.15,k,k),'Wood',r.uniform(-20,20))
    for x,y in((800,-300),(420,-330)): m.merge(props.barrel(26,66),(x,y,Z0),20)
    for x in(200,580): m.tube([(x,0,Z0+H-20),(x,0,Z0+H-62)],.8,'Iron',5); m.lathe((x,0,Z0+H-88),[(0,0),(4,2),(5.4,8),(3,16),(0,19)],'Glow',10)
    return m
def panel():        # closes the hole. Pivot at its middle, on the top
    m=M(); plankrow(m,-79.5,79.5,-99.5,99.5,0,13.4,'Wood',28.4,9)
    for s in(-1,1): m.box((s*62,0,.8),(10,196,1.6),'Beam')
    K='White'; r=np.random.default_rng(1)      # drawn with chalk
    def ln(P,w=2.6): P=np.array(P,float); [m.box(((a[0]+b[0])/2,(a[1]+b[1])/2,1.75),(np.hypot(*(b-a))+w*.6,w,.3),K,np.degrees(np.arctan2(*(b-a)[::-1]))) for a,b in zip(P[:-1],P[1:])]
    c=lambda x,y,a,b,n=16,s=0,e=2*pi: [(x+a*np.cos(t),y+b*np.sin(t)) for t in np.linspace(s,e,n)]
    ln(c(0,0,40,36)); ln(c(-12,0,13,19)); [ln([(-14,q*7),(-10,q*7)],5) for q in(-1,1)]; [ln([(8+a,q*16+b),(16+a*-1+8-8,q*16+b+(1 if a else 0)*0+7)],2.4) for q in(-1,1) for a,b in((0,-4),)]; [ln([(12,q*22),(18,q*14)],2.4) for q in(-1,1)]; [ln([(30,q*22),(52,q*30),(37,q*8)]) for q in(-1,1)]; [ln([(-30,q*22),(-22,q*26),(-24,q*31)],3) for q in(-1,1)]
    for q in(-1,1): ln([(-56,-60*q),(56,60*q)],5.5)
    return m
def hole():         # what is left of it
    m=M(); r=np.random.default_rng(12)
    for s in(-1,1):
        for y in np.arange(-92,95,14): l=r.uniform(4,26); m.box((s*(80-l/2+2),y,-7+r.uniform(-1,1)),(l+4,13,3.4),'Wood',r.uniform(-7,7)); l=r.uniform(3,17); m.box((s*(80-l/2+2),y+3,-1.6),(l+4,12,3),'Wood',r.uniform(-9,9))
        for x in np.arange(-70,75,20): l=r.uniform(3,14); m.box((x,s*(100-l/2+1),-5),(17,l+3,6),'Wood',r.uniform(-8,8))
    return m
def apiano():       # players push the keys: they face -X. Pivot on the floor
    q=cellar.piano(); v=np.concatenate(q.v); keep=[(f,k) for f,k in zip(q.f,q.m) if v[f][:,0].max()<33]; m=M(); U,I=np.unique(np.concatenate([f for f,_ in keep]),return_inverse=True); m.add(v[U]*[-1,-1,1]+[0,0,9],[[int(a) for a in I[sum(len(g) for g,_ in keep[:i]):][:len(f)]] for i,(f,_) in enumerate(keep)],'x'); m.m=[k for _,k in keep]
    for x in(-20,32): [m.cyl((x,y*56,4.6),4.6,5,'Iron',12,ax=1) for y in(-1,1)]; 
    m.merge(cellar.CEL['Candles']() if 0 else M() if 0 else candle(),(18,44,137)); m.merge(candle(),(22,-50,137)); return m
def candle(): m=M(); m.lathe((0,0,0),[(0,0),(6,0),(6.5,1.5),(2,2.2),(2,5),(3,6)],'Gold',12); m.cyl((0,0,11),2.1,11,'White',10); m.lathe((0,0,16.4),[(.3,0),(1.5,2),(1.0,4.2),(0,7)],'Glow',8); return m
def broom():        # pivot in the hand, the handle goes up to hit the ceiling
    m=M(); m.tube([(0,0,-70),(0,0,95)],2.1,'Wood',8); m.lathe((0,0,-70),[(0,-34),(15,-34),(11,-12),(5,0),(0,1)],'Straw',14); m.lathe((0,0,-78),[(9.8,0),(10.2,2)],'ChipRed',14); return m
def rope():         # hangs from its pivot
    m=M(); z=np.linspace(0,-572,90); m.tube(np.c_[1.6*np.sin(z*.021),1.2*np.cos(z*.027),z],2.3,'Straw',8)
    for k in np.arange(-150,-572,-52): ball(m,(1.6*np.sin(k*.021),1.2*np.cos(k*.027),k),5.6,'Straw',10)
    m.tube([(1,0,-572),(3,2,-580)],[3.4,5],'Straw',8); return m
def star():
    m=M(); a=np.arange(10)*pi/5+pi/2; q=np.where(np.arange(10)%2,3.6,8.6); P=np.c_[q*np.cos(a),q*np.sin(a)]; V=np.r_[[[2.6,0,0],[-2.6,0,0]],np.c_[P[:,0]*0,P]]; m.add(V,[[0,2+i,2+(i+1)%10] for i in range(10)]+[[1,2+(i+1)%10,2+i] for i in range(10)],'Glow'); return m
def plank(): m=M(); m.box((0,0,0),(46,13,3),'Wood'); m.box((25,2,0),(10,8,3),'Wood',12); return m
def openhatch():    # frame, open lid, top of a ladder that goes down in the dark
    m=M(); m.box((0,0,.5),(118,118,.6),'Black')
    for x in(-1,1): m.box((x*63,0,5),(9,136,11),'Beam')
    for y in(-1,1): m.box((0,y*63,5),(136,9,11),'Beam')
    a=np.radians(104); c=np.array([-64,0,10.]); U=np.array([np.cos(a),0,np.sin(a)]); N=np.array([np.sin(a),0,-np.cos(a)]); Yv=np.array([0,1,0])
    def slab_(u0,u1,y0,y1,n0,n1,mat): V=np.array([c+U*u+Yv*y+N*n for u in(u0,u1) for y in(y0,y1) for n in(n0,n1)]); f=[[0,1,3,2],[4,6,7,5],[0,4,5,1],[2,3,7,6],[0,2,6,4],[1,5,7,3]]; q=np.concatenate([V[t] for t in f]); m.add(q,[[i*4+j for j in range(4)] for i in range(6)],mat)
    for i in range(6): slab_(2,120,-59+19.7*i,-59+19.7*i+19,0,5,'Wood')
    for u in(24,96): slab_(u-5,u+5,-59,59,5,7,'Iron')
    for y in(-1,1): m.tube([(46,y*20,1),(52,y*20,62)],2.6,'Wood',6)
    for z in(14,34,54): m.tube([(47.3+z*.1,-22,z),(47.3+z*.1,22,z)],1.8,'Wood',6)
    m.box((0,0,1.2),(60,60,.2),'GlowRed') if 0 else None; return m
ATT=dict(DenRoom=den_room,AtticRoom=attic,AtticPanel=panel,AtticHole=hole,AtticPiano=apiano,AtticBroom=broom,AtticRope=rope,StunStar=star,AtticPlank=plank,RescueHatch=openhatch)
