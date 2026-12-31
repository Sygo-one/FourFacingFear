# faces and hair of the players, in the space of the head of a figure. Same shapes as the dummies: balls, tubes and boxes
from studio import *
def ears(m): [ball(m,(0,s*12.6,18),2.8,'White',8) for s in(-1,1)]
def look_head(): m=M(); m.lathe((0,0,2),[(0,0),(6,1),(10,6),(12,13),(12.5,20),(10.5,27),(6,31),(0,32.5)],'White',24); ears(m); ball(m,(13.5,0,14.5),2.7,'ChipRed',12); return m
def brow(m,s,z,a,w=7): m.box((11.6,s*5.6,z),(2.5,w,1.7),'Black',s*14,0) if a==0 else m.tube([(12.2,s*2.0,z+a),(11.6,s*5.6,z),(9.8,s*9.4,z-a)],.95,'Black',6)
def e_googly():
    m=M(); 
    for s in(-1,1): ball(m,(10.5,s*5.4,21),5.2,'White',16); ball(m,(14.6,s*4.0+1.2,21+s*1.1),2.4,'Black',10); brow(m,s,28.4,0)
    return m
def e_dots(): m=M(); [(ball(m,(11.7,s*4.9,20.5),2.1,'Black',12),ball(m,(13.3,s*4.9-.7,21.5),.65,'White',8)) for s in(-1,1)]; return m
def e_sleepy():
    m=M()
    for s in(-1,1): ball(m,(10.3,s*5.4,20.5),5.0,'White',16); ball(m,(14.3,s*5.2,19.2),1.9,'Black',10); a=np.linspace(-pi/2,pi/2,9); m.lathe((10.3,s*5.4,20.7),[(5.35*np.cos(t),5.35*np.sin(t)) for t in np.linspace(-.05,pi/2,7)],'ChipBlue',16)
    return m
def e_angry():
    m=M()
    for s in(-1,1): ball(m,(10.5,s*5.3,20),4.7,'White',16); ball(m,(14.4,s*4.3,19.6),1.9,'ChipRed',10); m.tube([(14.6,s*1.2,22.4),(13.6,s*5.4,25.2),(11,s*9.6,28)],1.25,'Black',7)
    return m
def e_cross():
    m=M()
    for s in(-1,1): [m.tube([(12.6,s*5.2-k*2.9,17.9),(12.4,s*5.2,20.8),(12.0,s*5.2+k*2.9,23.7)],.85,'Black',6) for k in(-1,1)]
    return m
def flat(m,pts,x,c,t=1.4): n=len(pts); f=[(x,y,z) for y,z in pts]; b=[(x-t,y,z) for y,z in pts]; m.add(f,[list(range(n))],c); m.add(f+b,[[(i+1)%n,i,n+i,n+(i+1)%n] for i in range(n)],c)
def fan(m,pts,c0,x,c,t=1.6): n=len(pts); V=[(x+.6,*c0)]+[(x,y,z) for y,z in pts]+[(x-t,y,z) for y,z in pts]; m.add(V,[[0,1+i,1+(i+1)%n] for i in range(n)]+[[1+(i+1)%n,1+i,1+n+i,1+n+(i+1)%n] for i in range(n)],c)
def e_stars():
    m=M()
    for s in(-1,1): a=np.arange(10)*pi/5+pi/2; r=np.where(np.arange(10)%2,2.2,5.1); fan(m,[(s*5.6+q*np.cos(t),20.8+q*np.sin(t)) for q,t in zip(r,a)],(s*5.6,20.8),12.6,'Mustard',3)
    return m
def e_buttons():
    m=M()
    for s,c in((-1,'ChipBlue'),(1,'ChipRed')):
        m.cyl((11.6,s*5.3,20.8),4.1,2.0,c,18,ax=0); m.lathe((11.6,s*5.3,20.8),[(4.2,.6),(4.2,1.6),(3.3,1.6)],c,18,ax=0); [m.cyl((12.6,s*5.3+a*1.2,20.8+b*1.2),.55,.5,'Black',8,ax=0) for a in(-1,1) for b in(-1,1)]
    return m
def e_cyclops(): m=M(); ball(m,(9.6,0,22),7.0,'White',20); ball(m,(15.4,.7,22.4),3.0,'ChipBlue',14); ball(m,(17.3,.8,22.6),1.7,'Black',10); m.tube([(12.6,-6.4,28.6),(14.0,0,30.6),(12.6,6.4,28.6)],1.1,'Black',7); return m
S_=[(11.6,-6,11),(12.8,-3,8.6),(13,0,7.9),(12.8,3,8.6),(11.6,6,11)]
def m_smile(): m=M(); m.tube(S_,.9,'Black',6); return m
def m_teeth():
    m=M(); a=np.linspace(pi,2*pi,11); P=[(6.0*np.cos(t),11.2+5.6*np.sin(t)) for t in a]; fan(m,P,(0,9),12.2,'Black',2.2); [m.box((12.9-abs(y)*.10,y,9.9),(1.0,2.0,2.4),'White') for y in(-4.2,-2.1,0,2.1,4.2)]; return m
def m_oh(): m=M(); m.lathe((12.0,0,8.6),[(3.3,-.6),(3.6,.6),(2.6,1.2)],'ChipRed',16,ax=0); m.cyl((12.2,0,8.6),2.7,1.0,'Black',14,ax=0); return m
def m_sad(): m=M(); m.tube([(11.2,-5.6,7.2),(12.4,-3,9.2),(12.8,0,9.9),(12.4,3,9.2),(11.2,5.6,7.2)],.9,'Black',6); return m
def m_tongue(): m=M(); m.tube(S_,.9,'Black',6); m.tube([(12.4,2.2,8.4),(14.0,2.5,6.4),(14.2,2.7,3.4)],[1.5,2.0,1.7],'ChipRed',9); m.box((15.6,2.6,4.8),(.5,.45,4),'Black'); return m
def m_stitch(): m=M(); Y=np.linspace(-6,6,9); m.tube([(12.6-abs(y)*.13,y,9.2+(.9 if i%2 else -.9)) for i,y in enumerate(Y)],.7,'Black',6); [m.box((12.9-abs(y)*.13,y,9.2),(.9,.55,3.6),'Black') for y in(-4.5,-1.5,1.5,4.5)]; return m
def m_kiss(): m=M(); [ball(m,(12.6,s*1.5,10.0),1.9,'ChipRed',10) for s in(-1,1)]; m.tube([(11.8,-3.2,9.4),(13.4,-1.2,8.3),(13.7,0,8.1),(13.4,1.2,8.3),(11.8,3.2,9.4)],[.5,1.3,1.5,1.3,.5],'ChipRed',8); return m
def m_fangs(): m=M(); m.tube([(11.8,-5.6,10.4),(12.9,-2.4,9.4),(13.1,0,9.2),(12.9,2.4,9.4),(11.8,5.6,10.4)],.9,'Black',6); [m.lathe((12.9,s*3.1,9.2),[(0,-4.4),(1.15,0),(0,.2)],'White',8) for s in(-1,1)]; return m
def cap(m,pr,a0=95,a1=265,n=20): m.lathe((0,0,2),pr,'Hair',n,a0,a1)
def h_short(): m=M(); cap(m,[(12.9,20),(12,25),(9,30),(4,33.6),(0,34)]); m.lathe((0,0,2),[(11.9,26.0),(9.0,30.4),(4,33.7),(0,34.1)],'Hair',22); return m
def h_mohawk():
    m=M(); n=9
    for i in range(n): t=np.radians(-22+i*22); c=np.array([-13.2*np.sin(t)*1.0+1,0,18+15.5*np.cos(t)]); d=np.array([-np.sin(t),0,np.cos(t)]); m.tube([c-d*3,c+d*4,c+d*(11 if i<6 else 7)],[3.0,2.6,.4],'Hair',7)
    return m
def h_bowl(): m=M(); cap(m,[(13.6,10),(14.6,14),(14.8,21),(12.6,28),(8,33),(0,35.4)],62,298,30); m.lathe((0,0,2),[(13.6,25.2),(12.6,28),(8,33),(0,35.4)],'Hair',30); [m.box((12.4,y,27.4),(2.4,3.1,4.2),'Hair',-y*3.2,0) for y in np.linspace(-9,9,7)]; return m
def h_afro():
    m=M(); r=np.random.default_rng(3); ball(m,(-3,0,28),16,'Hair',22,1,.92)
    for i in range(46):
        d=r.normal(size=3); d/=np.linalg.norm(d); p=np.array([-3,0,28])+d*[14.5,15,13.2]
        if p[0]>7 and p[2]<30: continue
        if p[2]<14: continue
        ball(m,tuple(p),r.uniform(3.6,5.2),'Hair',8)
    return m
def h_pigtails():
    m=h_short()
    for s in(-1,1): m.lathe((-1,s*13.6,27),[(2.6,-1),(3.1,0),(2.6,1)],'ChipRed',10,ax=1); m.tube([(-1,s*14.5,27),(-2,s*20,26),(-3,s*22.5,18),(-2,s*21,9)],[2.4,4.4,3.8,.6],'Hair',9)
    return m
def h_spikes():
    m=h_short(); r=np.random.default_rng(6)
    for t in range(3):
        for a in np.linspace(0,2*pi,(5,8,9)[t],endpoint=False):
            e=(1.25,.78,.36)[t]; d=np.array([np.cos(a)*np.cos(e),np.sin(a)*np.cos(e),np.sin(e)]); 
            if d[0]>.55 and t==2: continue
            c=np.array([-1,0,19])+d*[11.5,11.8,14.5]; m.tube([c-d*2,c+d*(9+r.uniform(-1,2))],[3.1,.25],'Hair',6)
    return m
def h_bun(): m=h_short(); ball(m,(-3,0,40),7.0,'Hair',16); m.lathe((-3,0,34.6),[(5.6,-1),(6.2,.3),(5.4,1.6)],'Mustard',16); [m.tube([(6,s*10.5,30),(9.5,s*12.8,24),(8.8,s*13.6,15)],[1.8,1.6,.3],'Hair',7) for s in(-1,1)]; return m
def h_strand(): m=M(); m.tube([(0,0,33.6),(.5,.6,38),(-1.5,1.8,42),(-5,1,43.6),(-7.4,-1.5,41.6)],[.9,.8,.7,.5,.2],'Hair',6); [m.tube([(-3,s*12.2,24),(-4,s*15,24.5),(-5,s*17.6,27)],[2.2,1.6,.2],'Hair',6) for s in(-1,1)]; return m
EYES=[e_googly,e_dots,e_sleepy,e_angry,e_cross,e_stars,e_buttons,e_cyclops]; MOUTHS=[m_smile,m_teeth,m_oh,m_sad,m_tongue,m_stitch,m_kiss,m_fangs]; HAIRS=[h_short,h_mohawk,h_bowl,h_afro,h_pigtails,h_spikes,h_bun,h_strand]
LOOK={'LookHead':look_head,**{f'LookEyes{i}':f for i,f in enumerate(EYES)},**{f'LookMouth{i}':f for i,f in enumerate(MOUTHS)},**{f'LookHair{i}':f for i,f in enumerate(HAIRS)}}
COL.update(Hair=((.045,.027,.015),.75,0),TeamRed=((.42,.018,.016),.7,0),TeamYellow=((.66,.38,.02),.7,0),TeamBlue=((.012,.085,.42),.7,0),TeamGreen=((.015,.25,.045),.7,0),HairBlack=((.012,.012,.013),.7,0),HairBlond=((.62,.40,.12),.75,0),HairOrange=((.50,.13,.018),.75,0),HairWhite=((.62,.60,.56),.75,0),HairPink=((.62,.11,.25),.75,0))
