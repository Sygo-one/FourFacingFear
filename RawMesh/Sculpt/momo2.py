from sdf import *
def mix(a,b,t): t=np.asarray(t,float); t=t[:,None] if t.ndim else t; return a*(1-t)+np.asarray(b)*t
TAB=np.array([.185,.130,.082]); DARK=np.array([.030,.025,.022]); WHI=np.array([.74,.70,.63]); OCH=np.array([.21,.118,.055]); PINK=np.array([.27,.115,.082]); BLOOD=np.array([.17,.004,.004])
SH=np.array([4.,0,124.]); O=np.array([43.,2.,-31.]); D=np.array([.42,.74,.52]); D/=np.linalg.norm(D); U=np.array([0,0,1.])-D[2]*D; U/=np.linalg.norm(U); V=np.cross(U,D)
def saw(x,y,z): return O+D*x+V*y+U*z
def g_(s,h,v): q=((v-s.lo)/h).T; return lambda a: ndi.map_coordinates(np.broadcast_to(a,s.n).astype(F),q,order=1)
def fur(v,seed,down,sc=1.0):
    p=v.copy(); d=np.asarray(down,float); d=d/np.linalg.norm(d) if d.ndim==1 else d/np.linalg.norm(d,axis=1,keepdims=True)
    p=p-(p*d).sum(1)[:,None]*d*.86 if d.ndim==1 else p; return np.clip(noise(p,sc,seed,3),-1.2,1.6)
def tabby(v,seed,f): c=np.tile(TAB,(len(v),1)); c=mix(c,[.37,.29,.20],ss(.1,1.3,f)*.85); c=mix(c,DARK*1.6,ss(0,-1.0,f)*.85); return mix(c,[.10,.075,.055],ss(.2,1.4,noise(v,12,seed+9))*.45)
def white(v,f): c=np.tile(WHI,(len(v),1)); return mix(c,[.40,.35,.29],ss(-.2,-1.6,f)*.7)
def head(h):
    s=S((-24,-30,-20),(28,30,40),h); A=s.add; X,Y,Z=s.X,s.Y,s.Z
    s.d=s.ell((-1,0,1),(16.5,20,15.5)); A(s.ell((-5,0,-9),(13,16,11)),8)
    for y in(-1,1):
        A(s.ell((3,y*14,-5.0),(11.5,10.5,9.5)),5); A(s.ell((10,y*7.5,7.6),(5,6.5,2.6)),3.5)           # jowl, brow
    for y in(-1,1): s.sub(s.ell((16,y*7.7,2.0),(3.4,4.2,3.0)),2)
    A(s.cap((13,0,5),(18.3,0,-2.6),4.0,2.7),3.5)
    for y in(-1,1): A(s.ell((14.4,y*4.0,-6.4),(5.9,5.7,4.1)),2.6)
    A(s.ell((12.4,0,-10.8),(5.2,5.6,3.3)),2.2)
    nose=np.minimum(s.ell((20.4,0,-2.7),(1.5,2.3,1.15)),s.cap((20.6,0,-3.2),(20.6,0,-4.7),1.1,.5))
    A(nose,.7)
    for y in(-1,1): s.sub(s.ell((21.4,y*1.3,-3.3),(.9,.42,.34)),.3)
    m=s.d; s.d=np.full(s.n,1e3,F); s.path([(21.0,0,-4.6),(20.2,0,-7.4)],[.35,.45],0)
    for y in(-1,1): s.path([(20.2,0,-7.4),(19.2,y*3.0,-9.0),(16.6,y*6.6,-10.6),(12.5,y*9.6,-12.4)],[.5,.5,.45,.3],0)
    lip=s.d; s.d=-smin(-m,lip,.5); skin=s.d.copy(); ear=np.full(s.n,1e3,F)
    for y,tip,wd in((-1,(1.5,-19.5,28.5),1.12),(1,(2.0,20.5,24.5),1.12)):
        a=np.array([-3,y*12,8.]); b=np.array(tip,float); e=None; C=None
        for t in np.linspace(0,1,13):
            p=a+(b-a)*t; w=((8.4*wd*(1-t)**.72+.35) if y<0 else 8.6*(1-t**2.0)**.62*1.0+.9); q=s.ell(p,(w*.34+.45,w*.92,w*.8)); e=q if e is None else smin(e,q,2)
            if .12<t<.95: cut=s.ell(p+[2.6+.1*w,y*w*.12,0],(w*.36+.25,w*.70,w*.66)); C=cut if C is None else smin(C,cut,1.5)
        e=-smin(-e,C,1.0); ear=np.minimum(ear,e)
    s.add(ear,2.2)
    eye=np.minimum(*[s.ell((13.6,y*7.6,1.9),(4.0,)*3) for y in(-1,1)]); lid=np.full(s.n,1e3,F)
    for y in(-1,1):
        q=s.ell((13.6,y*7.6,1.9),(4.75,)*3); u=(Y*y-7.6); lid=np.minimum(lid,np.maximum(q,-(Z-1.9-(.55+.34*u)))); lid=np.minimum(lid,np.maximum(q,(Z-1.9+2.25-.12*u)))
    s.add(lid.astype(F),.8); tee=np.full(s.n,1e3,F)
    for y in(-1,1): tee=np.minimum(tee,s.cap((18.9,y*3.0,-8.4),(19.2,y*2.9,-11.9),.8,.12))
    s.d=np.minimum(np.minimum(s.d,eye),tee).astype(F); s.d=np.maximum(s.d,-(Z+17)).astype(F)
    v,f=s.mesh(); g=g_(s,h,v); n=normals(v,f); E,T,N=g(eye)<.1,g(tee)<.12,ss(.55,.1,g(nose)); Q=g(ear); x,y,z=v.T; ay=np.abs(y); L=ss(.9,.2,g(lip))
    fu=fur(v,31,(.8,0,.45),.9); amp=.42*(1-N)*~(E|T)*(.35+.65*ss(19,10,x)); v=v+n*(fu*amp+noise(v,1.0,33)*.06*N)[:,None]
    w1=noise(v,5,41,2); w2=noise(v,2.2,42,2); t=tabby(v,31,fu); W=white(v,fu); fr=ss(3,8,x)
    st=np.sin(y*1.55+w1*1.1+.4); t=mix(t,DARK,ss(.15,.75,st)*ss(5.5,8.5,z)*.88*ss(20,16,z+.0*x)); t=t*(1-.45*ss(5,14,z)*ss(-6,4,x))[:,None]; t=mix(t,DARK*1.5,ss(.3,.8,np.sin(x*1.1+w1))*ss(6,-2,x)*ss(4,9,z)*.5)
    # dark line from the corner of the eyes to the neck, and another one lower
    for z0,k in((1.2,.10),(-4.4,.16)): t=mix(t,DARK*1.4,ss(1.1,.3,np.abs(z-(z0-(ay-11)*k*1.6)+w2*.35))*ss(10.8,12.5,ay)*ss(-6,-1,x)*.8)
    c=t
    b=np.interp(-z,[-3,-1,2,5,8,10.5],[4.2,5.4,8.4,11.2,13.8,40]); wm=ss(.8,-.8,ay-b+w1*.7+w2*.4)*ss(2.6,.6,z)*fr
    coll=ss(-3.5,-6.5,x+w1*1.2)*ss(6,2,z+w1)*ss(5,9,ay+0*x); coll=np.maximum(coll,ss(-10.5,-12.5,z+w1*.8)); wm=np.maximum(wm,coll); c=c*(1-wm[:,None])+W*wm[:,None]
    br=ss(.6,-.5,ay-np.interp(z,[-4,0,6],[3.2,3.0,3.8])+w2*.3)*ss(-4.6,-3.4,z)*ss(9,5,z)*fr; c=mix(c,OCH*(1+.0),br*.9); c=mix(c,[.31,.20,.11],br*ss(.3,1.3,fu)*.6)
    for y0,r,zz in((-4.0,1.7,-4.9),(4.6,2.5,-4.9)): c=mix(c,OCH*.95,ss(1.25,.7,np.hypot((y-y0)/r,(z-zz)/1.7)+w2*.2)*fr*.85)
    for y0,zz in((-5.6,-6.8),(-3.4,-7.3),(-7,-5.6),(5.8,-7.4),(3.4,-7.6),(7.6,-6.3)): c=mix(c,DARK*2,ss(.55,.25,np.hypot(y-y0,z-zz))*fr*.9)
    for y0,a,e_,wd,k in((.9,6.5,16.5,1.15,.95),(-1.5,6.2,11,.55,.75),(2.9,6.5,9.5,.45,.6)): c=mix(c,W,ss(wd,wd*.45,np.abs(y-y0-(z-10)*.05)+w2*.35)*ss(a-1,a+.6,z)*ss(e_,e_-2.5,z)*fr*k)  # white streak of Momo
    c=mix(c,W*.8,ss(1.4,.4,np.hypot((ay-6.6)/3.0,(z-7.2-.3*(ay-6.6))/.8))*fr*.45)
    c=mix(c,DARK*2.2,ss(2.2,.9,np.hypot(ay-3.6,(z-.2)*.8))*fr*.7*ss(10,13,x)); c=mix(c,PINK,N); c=mix(c,[.02,.008,.008],N*ss(1.15,.6,np.hypot((ay-1.35)/.8,(z+3.4)/.75))*(x>20.3)); c=mix(c,[.055,.02,.018],L*.85*ss(-3.9,-4.6,z))
    inn=ss(.7,-1.4,Q)*ss(.05,.5,n[:,0])*ss(11,13,z); c=mix(c,[.42,.27,.225],inn*.9); c=mix(c,W*.85,inn*ss(.4,1.2,noise(v*[1,1,.25],1.1,77))*.55*ss(26,16,z)); eg=(Q<.6)&(z>12)&(inn<.3)&(n[:,0]>-.2); c[eg]=mix(c[eg],[.20,.10,.04],.55); c=mix(c,DARK,ss(26.5,28,z)*.9)
    rd=np.sqrt((x-13.6)**2+(ay-7.6)**2+(z-1.9)**2); c=mix(c,DARK*.7,ss(4.95,4.45,rd)*(~E)*ss(11,14,x)*.9)
    c[T]=mix(np.tile([.74,.68,.52],(len(v),1)),[.30,.05,.03],ss(-9.2,-8.2,z)*.7)[T]
    for a in(-1,1):
        e=E&(np.sign(y)==a); o=(v-[13.6,a*7.6,1.9])/4.0; yy=o[:,1]-a*.02; zz=o[:,2]+.06; r=np.hypot(yy,zz); I=mix(np.tile([.40,.38,.09],(len(v),1)),[.17,.19,.035],ss(.25,.72,r)); I=mix(I,[.55,.50,.16],ss(.3,.9,noise(np.c_[np.arctan2(zz,yy)*6,r*2,r*0+a],1.2,88))*.35); I=mix(I,[.02,.018,.01],ss(.78,.86,r)); I=mix(I,[.0,.0,.0],ss(1.12,.94,np.hypot(yy/.17,zz/.62))); c[e]=I[e]
    c*=(1-.25*ss(.3,1.4,noise(v,8,11)))[:,None]; bl=noise(v,2.0,61,3); c=mix(c,BLOOD,ss(1.05,1.35,bl)*ss(-3,-7,z)*fr*(~T)*.9)
    ro=np.where(E,.06,np.where(T,.25,.85-.5*N)); return v,f,np.clip(c,0,1),ro
def whisk(seed=4):
    r=np.random.default_rng(seed); V_=[];F_=[];k=0;m=8
    def strand(p,d,L,w,g):
        nonlocal k
        P=[np.array(p,float)]; d=np.array(d,float)
        for j in range(m): d=d+np.array(g)/m; P.append(P[-1]+d/np.linalg.norm(d)*L/m)
        P=np.array(P); t=np.gradient(P,axis=0); t/=np.linalg.norm(t,axis=1,keepdims=True); a=np.cross(t,[.1,.2,1]); a/=np.linalg.norm(a,axis=1,keepdims=True); b=np.cross(t,a); ww=w*np.linspace(1,.15,m+1)[:,None]
        V_.append(np.stack([P+(a*np.cos(q)+b*np.sin(q))*ww for q in np.arange(3)*2.0944],1).reshape(-1,3))
        for j in range(m):
            for q in range(3): A,B=k+j*3+q,k+j*3+(q+1)%3; F_.extend([[A,B,B+3],[A,B+3,A+3]])
        k+=(m+1)*3
    for y in(-1,1):
        for i in range(11): z=-5.2-2.6*(i%3)/2+r.uniform(-.3,.3); strand((16.6-.9*(i//3),y*(7.0+.5*(i//3)),z),(.35,y,r.uniform(-.25,.35)-(i%3)*.18),r.uniform(16,24),.095,(-.35,0,-.55))
        for i in range(4): strand((14.5,y*(6.5+i),8.6),(.5,y*(.25+.15*i),1),r.uniform(7,11),.07,(-.4,y*.3,-.3))
        for i in range(16): strand((-1+r.uniform(0,2.0),y*(10.5+r.uniform(0,5)),12+r.uniform(0,6)),(.55,-y*.1+y*r.uniform(-.1,.5),.8),r.uniform(5,8),.08,(0,y*.3,0))
    return np.concatenate(V_),np.array(F_)
def paw(s,p,ax,out,r=7.4,toes=True):
    """round paw closed on a handle: ax along the handle, out = away from the wrist"""
    p,ax,out=[np.array(a,float) for a in(p,ax,out)]; ax/=np.linalg.norm(ax); out-=ax*(out@ax); out/=np.linalg.norm(out); q=np.cross(ax,out); C=np.full(s.n,1e3,F)
    s.add(s.ell(p,(r,)*3),3)
    for i in range(4):
        a=p+ax*(i-1.5)*3.7; b0=a+out*5.6+q*1.5; b1=a+out*7.6-q*3.2; s.path([a+out*1,b0,b1],[3.0,3.0,2.7],1.0)
        C=np.minimum(C,s.cap(b1-q*1.0,b1-q*4.6-out*1.6,.95,.12))
    return C
def arms(h):
    s=S((-16,-60,-66),(62,56,16),h); RH=saw(-39,0,0); LH=saw(-8,0,14); s.d=np.full(s.n,1e3,F)
    R0,L0=np.array([0,-26.,-1]),np.array([0,26.,-1]); RE=np.array([5,-46.,-27]); LE=np.array([21,41.,-27])
    P=[]
    for a,e,b in((R0,RE,RH),(L0,LE,LH)): s.path([a,(a+e)/2+[0,0,0],e,(e+b)/2,b],[12.5,10.5,8.8,7.8,6.6],4,.4,3); P.append((a,e,b))
    C=np.minimum(paw(s,RH,U,RH-RE),paw(s,LH,V,LH-LE)); s.d=np.minimum(s.d,C).astype(F)
    v,f=s.mesh(); g=g_(s,h,v); n=normals(v,f); cl=g(C)<.12
    def par(a,e,b):
        o=np.full(len(v),1e9);T=np.zeros(len(v))
        for i,(p,q) in enumerate(((a,e),(e,b))): u=np.clip(((v-p)@(q-p))/((q-p)@(q-p)),0,1); dd=np.linalg.norm(v-p-u[:,None]*(q-p),axis=1); m=dd<o; o=np.where(m,dd,o); T=np.where(m,i+u,T)
        return o,T
    (d0,t0),(d1,t1)=par(*P[0]),par(*P[1]); right=d0<d1; t=np.where(right,t0,t1); dr=np.where((t<1)[:,None],np.where(right[:,None],RE-R0,LE-L0),np.where(right[:,None],RH-RE,LH-LE)); dr=dr/np.linalg.norm(dr,axis=1,keepdims=True)
    fu=fur(v,71,(.2,0,1),1.0); v=v+n*(np.where(cl,0,fu*.42*ss(2.0,1.6,t)+fu*.16))[:,None]; w=noise(v,5,72,2)*.12
    c=tabby(v,71,fu); W=white(v,fu)
    for a,wd in((.42,.10),(.86,.085),(1.18,.05),(1.42,.05)): c=mix(c,DARK,ss(wd,wd*.5,np.abs(t-a+w*.5))*.92)
    wm=ss(1.60,1.70,t+w*.8+np.where(right,0,.06)); wm=np.maximum(wm,ss(.35,.8,noise(v,9,75))*ss(.75,.6,t)*(~right)*.9); c=c*(1-wm[:,None])+W*wm[:,None]
    bl=noise(v,2.4,76,3); c=mix(c,BLOOD,ss(.75,1.1,bl)*ss(1.55,1.85,t)*.9); c[cl]=[.50,.40,.33]; c*=(1-.25*ss(.3,1.4,noise(v,9,78)))[:,None]; return v,f,np.clip(c,0,1),np.where(cl,.25,.85)
HIP=np.array([4.,20.,56.])
def body(h,leg=False):
    """without the legs, or only the left one, which turns around the hip"""
    s=S((-24,-2,0),(38,48,82),h) if leg else S((-70,-46,24),(42,68,150),h); A=s.add; X,Y,Z=s.X,s.Y,s.Z
    if leg: s.d=np.full(s.n,1e3,F)
    else: s.d=s.ell((3,0,78),(32,37,31)); A(s.ell((3,0,112),(23,29,25)),12); A(s.ell((2,0,134),(16.5,19,15)),9); A(s.ell((9,0,126),(14,17,15)),6)      # belly, chest, ruff
    for y in((1,) if leg else(-1,1)):
        if not leg: A(s.ell((3,y*22,121),(12.5,11,13)),6); A(s.ell((3,y*17,58),(17,15,17)),7); continue
        A(s.ell((4,y*20,54),(20,17,20))); s.path([(6,y*21,44),(5,y*21.5,28),(0,y*21.5,16),(3,y*21.5,8)],[14,11.5,9.4,9],5); A(s.ell((9,y*21.5,5.5),(14.5,10.2,6.4)),3)
    C=np.full(s.n,1e3,F)
    for y in((1,) if leg else()):
        for i in range(4):
            yy=y*21.5+(i-1.5)*4.7; xx=20-abs(i-1.5)*1.6; A(s.ell((xx,yy,4.6),(4.4,2.7,3.9)),.9); C=np.minimum(C,s.cap((xx+3.3,yy,4.6),(xx+7.4,yy,2.2),.95,.12))
    tail=[(-24,0,62),(-40,6,52),(-52,20,52),(-56,38,64),(-54,50,84),(-48,56,104)]; leg or s.path(tail,[8,8,8.2,8.4,8.2,6.4],6)
    s.d=np.minimum(s.d,C).astype(F); s.d=np.maximum(s.d,.3-Z).astype(F)
    v,f=s.mesh(); g=g_(s,h,v); n=normals(v,f); cl=g(C)<.12; fu=fur(v,3,(0,0,1),1.25); x,y,z=v.T; TP=np.array(tail,float); o=np.full(len(v),1e9); T=np.zeros(len(v))
    for i in range(len(TP)-1): p,q=TP[i],TP[i+1]; u=np.clip(((v-p)@(q-p))/((q-p)@(q-p)),0,1); dd=np.linalg.norm(v-p-u[:,None]*(q-p),axis=1); m=dd<o; o=np.where(m,dd,o); T=np.where(m,i+u,T)
    it=(o<11)&(T>.6)&(x<-22)&(not leg); ft=fur(v,5,(.3,.3,1),1.1); v=v+n*np.where(cl,0,np.where(it,ft,fu)*(.55*ss(6,18,z)+.18))[:,None]; w1=noise(v,14,6,2); w2=noise(v,5,7,2); ay=np.abs(y)
    c=tabby(v,3,fu); W=white(v,fu); c=mix(c,DARK*1.3,ss(.35,.85,np.sin(z*.36+w1*1.6+ay*.10))*.62*ss(8,-2,x+w1*3)); c=mix(c,DARK*1.4,ss(5,2,ay+w2)*ss(-8,-14,x)*.8); c=mix(c,[.42,.24,.12],ss(.4,1.3,noise(v,18,9))*.4)
    # the white bib, belly and feet
    bx=np.interp(z,[0,20,40,60,82,105,120,135,150],[-60,-60,14,16,15,10,-1,-10,-13]); wm=ss(-2,2,x-bx+w1*2.5+w2*1.2); wm=np.maximum(wm,ss(17,12,z+w2*2)*(~it)); wm=np.maximum(wm,ss(1.15,.8,np.hypot((x+2)/7,(z-108)/15)+w2*.12)*(ay>12))
    wm=np.maximum(wm,ss(.7,1.2,noise(v,10,19))*ss(66,50,z)*.8)
    pt=ss(1.12,.88,np.hypot((y-15)/10.5,(z-112)/11.5)+w2*.10)*(x>4); wm=wm*(1-pt); c=mix(c,DARK,pt*ss(.35,.8,np.sin((z+y*.5)*.75+w2))*.45); c=mix(c,DARK,pt*ss(106,102,z+w2)*.9)
    for z0 in(30,41): c=mix(c,DARK,ss(2.6,1.2,np.abs(z-z0+w2*1.2))*.85*(~it))
    c=c*(1-wm[:,None])+W*wm[:,None]
    tc=np.tile([.20,.18,.155],(len(v),1)); tc=mix(tc,[.33,.30,.26],ss(.2,1.4,ft)*.6); tc=mix(tc,DARK*.6,ss(-.25,.35,np.sin(T*2*np.pi*1.55+w2*.6))); tc=mix(tc,DARK*.5,ss(4.45,4.65,T)); tc=mix(tc,DARK*.6,ss(1.2,.6,T)*.4); c[it]=tc[it]
    bl=noise(v,2.6,21,3); c=mix(c,BLOOD,ss(.95,1.25,bl+.5*noise(v,14,22))*ss(4,12,x)*ss(62,80,z)*.92); c[cl]=[.50,.40,.33]; c*=(1-.28*ss(.3,1.4,noise(v,11,23)))[:,None]; return v,f,np.clip(c,0,1),np.where(cl,.25,.88)
def tufts(m,n_,L,seed,flow,keep=None,w=.30):
    v,f,c,ro=m; n=normals(v,f); r=np.random.default_rng(seed); ok=ro>.6
    if keep is not None: ok&=keep(v,n)
    i=r.choice(np.where(ok)[0],n_); p=v[i]; nn=n[i]; d=np.array([flow(q) for q in p]) if callable(flow) else np.tile(np.array(flow,float),(n_,1)); d=d-nn*(d*nn).sum(1)[:,None]; d/=np.maximum(np.linalg.norm(d,axis=1,keepdims=True),.2); d+=r.normal(0,.22,d.shape)
    l=(L(p) if callable(L) else L)*r.uniform(.6,1.25,n_); t0=nn*.75+d*.75; t1=nn*.15+d; P0=p-nn*.35; P1=P0+t0*(l*.5)[:,None]; P2=P1+t1*(l*.55)[:,None]; a=np.cross(nn,d); a/=np.linalg.norm(a,axis=1,keepdims=True); ww=w*r.uniform(.7,1.4,n_)[:,None]
    V_=np.stack([P0+a*ww,P0-a*ww,P0+nn*ww*.6,P1+a*ww*.7,P1-a*ww*.7,P1+nn*ww*.5,P2],1).reshape(-1,3); T=np.array([[0,2,5],[0,5,3],[2,1,4],[2,4,5],[1,0,3],[1,3,4],[3,5,6],[5,4,6],[4,3,6]]); F_=(T[None]+np.arange(n_)[:,None,None]*7).reshape(-1,3)
    return V_,F_,np.repeat(nn,7,0),np.repeat(np.clip(c[i]*r.uniform(.75,1.3,n_)[:,None],0,1),7,0),np.repeat(p,7,0)
def coat(D_):
    H,B,A=D_['MomoHead'],D_['MomoBody'],D_['MomoArms']; no=lambda p,s: np.linalg.norm
    hk=lambda v,n: ~((np.linalg.norm(np.c_[v[:,0]-13.6,np.abs(v[:,1])-7.6,v[:,2]-1.9],axis=1)<5.6)|((v[:,0]>17)&(np.abs(v[:,1])<4)&(v[:,2]>-9))|((v[:,2]>13)&(np.abs(v[:,1])>9)&(n[:,0]>.1)))
    hl=lambda p: .9+2.6*ss(12,-6,p[:,0])+1.8*ss(-7,-13,p[:,2])*ss(16,8,p[:,0])
    D_['fMomoHead']=tufts(H,15000,hl,1,lambda q:(-1.0,np.sign(q[1])*.35,-.55 if q[2]<4 else .15),hk,.17)
    D_['fMomoBody']=tufts(B,11500,lambda p: 2.6+2.6*ss(95,125,p[:,2])*ss(-5,10,p[:,0])-1.6*ss(30,10,p[:,2]),2,(.05,0,-1),lambda v,n:(v[:,2]>5)&(v[:,2]<146),.36)
    D_['fMomoLeg']=tufts(D_['MomoLeg'],3600,lambda p: 1.0+1.6*ss(10,30,p[:,2]),5,(.05,0,-1),lambda v,n:v[:,2]>5,.36)
    D_['fMomoArms']=tufts(A,6500,2.2,3,lambda q:(.25,np.sign(q[1])*.2,-1),lambda v,n: v[:,0]<27,.30)
if __name__=='__main__':
    import pickle,sys,time; q=float(sys.argv[1]); t=time.time(); D_=dict(MomoHead=head(.34*q),MomoArms=arms(.40*q),MomoBody=body(.62*q),MomoLeg=body(.5*q,True),hMomoHead=whisk()); coat(D_); L=D_['MomoLeg']; D_['MomoLeg']=(L[0]-HIP,*L[1:]); L=D_['fMomoLeg']; D_['fMomoLeg']=(L[0]-HIP,*L[1:]); pickle.dump(D_,open('momo2.pkl','wb')); print(time.time()-t,{k:len(a[1]) for k,a in D_.items()})
