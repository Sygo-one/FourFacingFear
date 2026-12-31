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
# ---- long hair. Rows of a curtain around the head: height, front and side radius, and the angle where it starts from the face
def drape(m,rows,n=30,wave=.35,k=9,mat='Hair'):
    V=[]
    for z,rx,ry,a0 in rows:
        a=np.linspace(np.radians(a0),np.radians(360-a0),n+1); w=1+wave*.09*np.cos(a*k)*(1 if z<24 else .3); V.append(np.c_[rx*np.cos(a)*w,ry*np.sin(a)*w,a*0+z])
    r=len(rows); O=np.concatenate(V); I=np.concatenate([v*[.9,.9,1] for v in V]); N=len(O); f=[]
    for i in range(r-1):
        for j in range(n): p,q=i*(n+1)+j,(i+1)*(n+1)+j; f+=[[p,q,q+1,p+1],[N+p,N+p+1,N+q+1,N+q]]
        for j in(0,n): p,q=i*(n+1)+j,(i+1)*(n+1)+j; f.append([p,N+p,N+q,q] if j==0 else [p,q,N+q,N+p])
    p=(r-1)*(n+1); f+=[[p+j,N+p+j,N+p+j+1,p+j+1] for j in range(n)]; m.add(np.r_[O,I],f,mat)
def top(m,z=26.0): m.lathe((0,0,2),[(12.9,z-3.5),(12.4,z),(9.6,30.6),(4.4,34.2),(0,34.8)],'Hair',26)
def crown(m): top(m,25.5); drape(m,[(29.5,12.7,12.9,50),(24,13.4,13.8,66),(17,14.2,14.8,74)],26,.1)
LONG=[(29.5,12.8,13.0,48),(24,13.6,14.2,62),(16,14.4,15.2,70),(6,14.8,15.6,74),(-3,16.6,15.8,86),(-12,18.6,15.6,98),(-22,19.2,14.6,104)]
def h_long(): m=M(); top(m,25.5); drape(m,LONG,34,.35,17); [m.tube([(9.6,s*2.2,31),(12.4,s*7.4,27.5),(11.0,s*12,21)],[1.6,2.0,.5],'Hair',7) for s in(-1,1)]; return m
def h_wavy():
    m=M(); top(m,25.5); drape(m,LONG[:5],30,.4,13); r=np.random.default_rng(2)
    for a in np.radians(np.linspace(68,292,15)):
        c,s=np.cos(a),np.sin(a); b=min(1,max(0,-c*1.4)); L=-16 if c<-.25 else -4; Z=np.linspace(28,L-r.uniform(0,5),9); R=np.interp(Z,[-24,-8,0,16,28],[20,18.6,16.4,14.8,12.4]); P=[(q*c+1.2*np.sin(z*.42+a*3)*-s,q*s+1.2*np.sin(z*.42+a*3)*c,z) for q,z in zip(R,Z)]; m.tube(P,[1.6,2.4,2.9,3.0,3.0,2.9,2.6,2.0,.4],'Hair',7)
    m.tube([(6,9,32.5),(12.4,4,29.6),(13.4,-4,27.4),(11.4,-11.4,23)],[2.4,3.0,2.6,.6],'Hair',8); return m
def plait(m,P,r=3.3,mat='ChipRed'):
    P=np.array(P,float); t=np.r_[0,np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))]; n=int(t[-1]/3.4); q=np.linspace(0,t[-1],n); X=np.c_[[np.interp(q,t,P[:,i]) for i in range(3)]].T
    for i,x in enumerate(X[:-1]): u=1-.35*i/n; ball(m,(x[0],x[1]+(1.1 if i%2 else -1.1)*u,x[2]),r*u,'Hair',9)
    e=X[-1]; m.lathe((e[0],e[1],e[2]+.4),[(2.2,-1.1),(2.6,0),(2.2,1.1)],mat,10); m.tube([tuple(e),(e[0],e[1],e[2]-6)],[2.0,.3],'Hair',7)
def h_braids(): m=M(); crown(m); [plait(m,[(1,s*14.6,17),(5,s*16.6,8),(11,s*15.4,-2),(17.5,s*12.0,-9),(18.6,s*11.0,-24)]) for s in(-1,1)]; return m
def h_ponytail(): m=h_short(); drape(m,[(29.5,12.7,12.9,64),(24,13.2,13.4,84),(17,13.4,13.6,96),(10,12.6,12.4,120)],22,.1); m.lathe((-10.6,0,33.5),[(4.0,-1.6),(4.6,0),(4.0,1.6)],'Mustard',14); m.tube([(-9.5,0,33),(-15,0,38.5),(-22,0,36),(-25,0,24),(-23.5,0,8),(-24.5,0,-8),(-21.5,0,-20)],[3.4,5.2,6.0,6.0,5.2,3.8,.5],'Hair',11); return m
def h_dreads():
    m=M(); top(m,25.5); r=np.random.default_rng(8)
    for ring,(z,k,a0) in enumerate(((31,11,60),(26.5,16,64))):
        for a in np.radians(np.linspace(a0,360-a0,k)):
            c,s=np.cos(a),np.sin(a); L=(-15 if c<-.2 else 1)+r.uniform(-4,4); R=[8.5+3*ring,13.6+ring*1.0,16.2+ring*.8,16.6+ring*.8,18.4+ring]; Z=[z+1.5,z-1.5,15,4,L]; j=r.uniform(-.06,.06,5); P=[(q*np.cos(a+t),q*np.sin(a+t),h) for q,h,t in zip(R,Z,j)]; m.tube(P,[1.5,1.9,1.9,1.8,1.2],'Hair',7); e=P[-1]
            if r.random()<.35: m.lathe((e[0],e[1],e[2]+3),[(2.1,-1),(2.4,0),(2.1,1)],r.choice(['Mustard','ChipRed','ChipBlue']),8)
    return m
def h_mullet(): m=h_short(); drape(m,[(29.5,12.7,12.9,84),(24,13.4,13.6,96),(14,14.0,14.2,106),(5,15.6,14.4,112),(-4,18.6,13.8,116),(-11,21.5,12.4,120)],26,.5,15); [m.tube([(9,y,33),(13.6,y*1.1,30),(14.2,y*1.1,26.6)],[2.2,1.9,.4],'Hair',7) for y in(-6,-2,2,6)]; return m
def h_ghost():       # over half of the face, like the girl of the well
    m=M(); top(m,25.5); drape(m,[(29.5,12.8,13.0,30),(24,13.6,14.2,38),(16,14.6,15.2,44),(6,15.2,15.6,48),(-3,17.6,15.8,56),(-12,19.4,15.6,62),(-26,19.8,14.6,66)],34,.4,19)
    for i,y in enumerate(np.linspace(1.2,11.5,6)): x=16.8-(y/12)**2*5.5; m.tube([(5,y*.6,34.3),(12.2-y*.12,y*.95,29.6),(x,y,20),(x+.3,y*1.02,9),(x+1.2,y,-3-(i%3)*3)],[1.8,2.2,2.2,1.9,.3],'Hair',7)
    return m
def h_tower():
    m=M(); crown(m)
    for i in range(7): m.lathe((-1-.5*i,.35*np.sin(i*2),31+i*4.4),[(0,-3),(11.2-i*1.05,-2.4),(12.4-i*1.1,0),(11.2-i*1.05,2.4),(0,3)],'Hair',20)
    m.lathe((-1.8,0,35),[(12.6,-1.2),(13.0,0),(12.6,1.2)],'ChipRed',20); [ball(m,(-4+3*np.cos(a),3*np.sin(a),61),2.2,'Hair',8) for a in(0,2.1,4.2)]; [m.tube([(6,s*12.4,24),(7.4,s*14.6,16),(5.6,s*14.4,9),(7.2,s*14.8,4)],[1.4,1.5,1.2,.3],'Hair',7) for s in(-1,1)]; return m
def neck(): m=M(); m.cyl((0,0,-1),4.35,8.6,'Skin',14); return m
EYES=[e_googly,e_dots,e_sleepy,e_angry,e_cross,e_stars,e_buttons,e_cyclops]; MOUTHS=[m_smile,m_teeth,m_oh,m_sad,m_tongue,m_stitch,m_kiss,m_fangs]; HAIRS=[h_short,h_mohawk,h_bowl,h_afro,h_pigtails,h_spikes,h_bun,h_strand,h_long,h_wavy,h_braids,h_ponytail,h_dreads,h_mullet,h_ghost,h_tower]
LOOK={'LookHead':look_head,'LookNeck':neck,**{f'LookEyes{i}':f for i,f in enumerate(EYES)},**{f'LookMouth{i}':f for i,f in enumerate(MOUTHS)},**{f'LookHair{i}':f for i,f in enumerate(HAIRS)}}
COL.update(Hair=((.045,.027,.015),.75,0),TeamRed=((.42,.018,.016),.7,0),TeamYellow=((.66,.38,.02),.7,0),TeamBlue=((.012,.085,.42),.7,0),TeamGreen=((.015,.25,.045),.7,0),HairBlack=((.012,.012,.013),.7,0),HairBlond=((.62,.40,.12),.75,0),HairOrange=((.50,.13,.018),.75,0),HairWhite=((.62,.60,.56),.75,0),HairPink=((.62,.11,.25),.75,0))
SKINS=dict(Porcelain=(.62,.58,.50),Peach=(.64,.36,.23),Tan=(.42,.215,.11),Brown=(.20,.088,.042),Dark=(.085,.038,.02),Green=(.24,.42,.13),Blue=(.20,.40,.60),Purple=(.33,.17,.50))
COL.update(TeamPink=((.78,.13,.36),.7,0),Skin=(SKINS['Porcelain'],.3,0),**{'Skin'+k:(c,.3,0) for k,c in SKINS.items()})
