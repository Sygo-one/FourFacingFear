from sdf import *
W=np.array([.78,.74,.66]); VEST=np.array([.16,.025,.03]); TROU=np.array([.035,.033,.04]); FUR=np.array([.20,.135,.085])
def g_(s,h,v): q=((v-s.lo)/h).T; return lambda a: ndi.map_coordinates(np.broadcast_to(a,s.n).astype(F),q,order=1)
def front(s,y,z):
    """x of the front surface"""
    i=np.array([(y-s.lo[1])/s.h,(z-s.lo[2])/s.h]).round().astype(int); c=s.d[:,i[0],i[1]]; k=np.where(c<0)[0]; return s.lo[0]+s.h*(k.max()+.5)
def fur(v,seed,down=(0,0,1)):
    """streaks along the given direction"""
    p=v.copy(); d=np.array(down,float); p=p-(p@d)[:,None]*d*.86; return noise(p,1.1,seed,3)
def furcol(v,seed,f):
    c=np.tile(FUR,(len(v),1)); c=mix(c,[.33,.25,.17],ss(.2,1.5,f)*.8); c=mix(c,[.055,.036,.026],ss(-.1,-1.4,f)*.85); return mix(c,[.09,.06,.045],ss(.2,1.4,noise(v,14,seed+9))*.6)
def body(h,legs=True):
    s=S((-34,-60,0 if legs else 74),(40,60,204),h); A=s.add
    s.d=s.ell((0,0,100),(20,25,18)); A(s.ell((4,0,122),(24,28,25)),8); A(s.ell((1,0,152),(25,37,27)),10)
    for y in(-1,1):
        A(s.ell((15,y*14.5,157),(12,16,12)),4); s.path([(-6,y*6,190),(-4,y*20,181),(-2,y*36,172)],[10,10,9],8)
        A(s.ell((-1,y*41,166),(14,13,15)),7); A(s.ell((-14,y*17,150),(10,16,20)),6)
        if legs: s.path([(1,y*13,96),(5,y*16,72),(4,y*17,52),(-1,y*17.5,30),(-2,y*18,13)],[16.5,15,11.5,11,9.5],6)
    A(s.cap((-3,0,176),(2,0,200),18,16),9)
    skin=s.d.copy(); X,Y,Z=s.X,s.Y,s.Z
    # shirt
    A2=skin-.7; reg=np.maximum(np.maximum(98-Z,Z-185+np.clip(X,-20,20)*.25),-1e3); sh=np.maximum(A2,reg)
    col=np.abs(np.hypot((X+1)/1.02,Y)-19.3)-1.5; col=np.maximum(col,np.abs(Z-183+X*.25)-4.2); col=np.maximum(col,1.6-np.abs(Y)-np.where(X>0,0,9))   # collar
    # waistcoat
    arm=17.5-np.sqrt((Y-np.sign(Y)*43)**2+(Z-164)**2+(X*.35)**2); neck=np.where(X>-4,(Z-141)*.42-np.abs(Y),-9); hem=100-Z-np.where(X>6,np.maximum(0,7-np.abs(np.abs(Y)-9))*.8,0)
    ve=np.maximum.reduce([np.broadcast_to(a,s.n) for a in(skin-2.0,arm,neck,hem,Z-178)]).astype(F); ve=np.maximum(ve,np.where(X>0,.35-np.abs(Y),-1e3)).astype(F)
    tr=np.maximum(skin-1.3,np.maximum(Z-103,17-Z)).astype(F); belt=np.maximum(np.maximum(skin-2.4,np.abs(Z-101)-2.6),-(skin+.5)).astype(F)
    hoof=np.minimum(*[np.maximum(s.cap((1,y*18,-2),(3,y*18,7),11.5,9.0),-(np.abs(Y-y*18)-.7+np.where(X<2,5,0))) for y in(-1,1)]).astype(F)
    hoof=hoof if legs else np.full(s.n,1e3,F); s.d=np.minimum.reduce([skin,sh.astype(F),col.astype(F),ve,tr,belt,hoof]); det=np.full(s.n,1e3,F)
    for z in(108,117,126,135): det=np.minimum(det,s.ell((front(s,0,z)+.1,2.0,z),(1.5,)*3))
    buckle=np.maximum(np.maximum(np.abs(X-front(s,0,101))-1.0,np.abs(Y)-4.2),np.abs(Z-101)-3.2); det=np.minimum(det,np.maximum(buckle,-np.maximum(np.abs(Y)-2.9,np.abs(Z-101)-1.9))).astype(F)
    x=22.5; bow=np.full(s.n,1e3,F)
    for y in(-1,1): bow=smin(bow,s.ell((x-.6,y*6.3,176.5),(2.8,5.6,4.4)),1.0)
    bow=smin(bow,s.ell((x+.8,0,176.5),(2.7,2.3,2.5)),.6); s.d=np.minimum(np.minimum(s.d,det),bow)
    v,f=s.mesh(); g=g_(s,h,v); n=normals(v,f); D={k:g(a) for k,a in dict(sk=skin,sh=sh,co=col,ve=ve,tr=tr,be=belt,ho=hoof,de=det,bo=bow).items()}
    k=np.array(list(D)); idx=np.argmin(np.array([D[i]+(.05 if i=='sk' else 0) for i in k]),0); is_=lambda a: k[idx]==a
    fu=fur(v,3); x,y,z=v.T; cloth=noise(v,16,5,2); wr=np.sin(z*.55+cloth*3+np.abs(y)*.25)*.35*ss(130,105,z)+np.sin(z*.4+x*.2+cloth*4)*.45*(z<98)
    v=v+n*(np.where(is_('sk'),fu*.45,np.where(is_('ho')|is_('de'),0,wr+noise(v,3,8)*.08)))[:,None]
    c=furcol(v,3,fu); c[is_('sh')|is_('co')]=W; stripe=ss(.35,.8,np.sin(y*1.9)); c[is_('ve')]=mix(np.tile(VEST,(len(v),1)),[.30,.06,.05],stripe*.55)[is_('ve')]
    c[is_('tr')]=TROU; c[is_('be')]=[.045,.028,.018]; c[is_('ho')]=[.05,.042,.036]; c[is_('de')]=[.62,.42,.12]; c[is_('bo')]=[.012,.012,.014]
    c*=(1-.35*ss(.2,1.4,noise(v,9,11)))[:,None]; c*=(1+np.clip(wr,-.4,.2)*.5)[:,None]
    ro=np.where(is_('de'),.28,np.where(is_('ho'),.35,np.where(is_('bo'),.4,.8))); return v,f,np.clip(c,0,1),ro
def seat(h):
    """hips and legs of the boar sitting on his chair, feet on the floor"""
    s=S((-26,-40,0),(66,40,74),h); s.d=s.ell((0,0,50),(20,25,18)); X,Y,Z=s.X,s.Y,s.Z
    for y in(-1,1): s.path([(2,y*13,50),(24,y*18,51),(44,y*21,50)],[16.5,14.5,11.8],6); s.path([(44,y*21,50),(43,y*21,34),(40,y*21,13)],[11.6,10.8,9.6],4)
    sk=s.d.copy(); tr=np.maximum(sk-1.3,16-Z).astype(F)
    ho=np.minimum(*[np.maximum(s.cap((43,y*21,-2),(45,y*21,7),11.5,9.2),-(np.abs(Y-y*21)-.7+np.where(X<44,5,0))) for y in(-1,1)]).astype(F); s.d=np.minimum(np.minimum(sk,tr),ho).astype(F)
    v,f=s.mesh(); g=g_(s,h,v); n=normals(v,f); a=np.argmin([g(sk)+.05,g(tr),g(ho)],0); fu=fur(v,3); cl=noise(v,14,5,2); wr=np.sin(v[:,2]*.45+v[:,0]*.35+cl*4)*.5
    v=v+n*np.where(a==0,fu*.4,np.where(a==1,wr,0))[:,None]; c=furcol(v,3,fu); c[a==1]=TROU; c[a==2]=[.05,.042,.036]; c*=(1-.35*ss(.2,1.4,noise(v,9,11)))[:,None]; return v,f,np.clip(c,0,1),np.where(a==2,.35,.8)
def head(h):
    s=S((-22,-27,-20),(52,27,42),h); A=s.add; X,Y,Z=s.X,s.Y,s.Z
    s.d=s.ell((3,0,12),(17,15.5,15)); A(s.ell((-8,0,2),(15,17,17)),8)
    A(s.cap((13,0,10),(39,0,4.5),11.0,7.6),6); A(s.cap((9,0,-1),(33,0,-4.5),9,6),4)
    for y in(-1,1):
        A(s.ell((8,y*12.5,3),(10,6.5,9)),5); s.path([(20,y*2.5,18.6),(18.4,y*8,20.4),(12,y*13,20.4)],[2.8,2.9,2.4],2.2)          # jowl, brow
        s.sub(s.ell((19.5,y*8.6,16.2),(3.6,3.4,2.3)),1.5)
        for i in range(3): s.path([(27+4*i,y*1,14-1.0*i),(26+4*i,y*7,11-1.0*i)],[1.0,.6],1.4)                                # wrinkles on the snout
    s.add(s.cap((38,0,4.5),(42.5,0,4.6),7.9,8.1),1.2); s.d=np.maximum(s.d,(X-45.5)+ (Z-4)*.12).astype(F)
    for y in(-1,1): s.sub(s.ell((46,y*3.5,4.6),(4.6,1.7,2.7)),.8)
    lip=np.abs(Z-(-.9+.02*(X-20)**2*.5-np.maximum(0,16-X)*.35))-.55; s.d=np.maximum(s.d,-np.maximum(np.maximum(np.maximum(lip,9-X),X-37),4.0-np.abs(Y))).astype(F)
    skin=s.d.copy(); ear=np.full(s.n,1e3,F)
    for y in(-1,1):
        a=np.array([-3,y*11,21.]); b=np.array([-7,y*22,36.]); e=None
        for t in np.linspace(0,1,9):
            p=a+(b-a)*t; w=(6.4*max(0,np.sin(np.pi*(.22+.78*t)))**.7+.4); q=s.ell(p,(w*.36+.5,w*.8,w*.8)); e=q if e is None else smin(e,q,2)
            if t<.93: cut=s.ell(p+[2.6,0,0],(w*.33+.3,w*.55,w*.55)); C=cut if t==0 else smin(C,cut,1.5)
        e=-smin(-e,C,1.0)
        if y>0: e=np.maximum(e,2.0-np.sqrt((Y-23)**2+(Z-29)**2)).astype(F)      # a bite is missing
        ear=np.minimum(ear,e)
    s.add(ear,2.0); tus=np.full(s.n,1e3,F)
    for y in(-1,1):
        P=[(29,y*6.6,-3),(32,y*10.6,-.5),(33.5,y*13,5),(32.5,y*13.2,11.5),(30,y*12,16.5)]; R=[2.4,2.3,1.9,1.2,.25]
        keep=s.d; s.d=np.full(s.n,1e3,F); s.path(P,R,0,.3,3); tus=np.minimum(tus,s.d); s.d=keep; k=s.path([(27,y*6.5,-4),(31,y*10,-1.6)],[3.4,3.1],1.5)
    eye=np.minimum(s.ell((15.7,-8.3,15.8),(2.75,)*3),s.ell((15.7,8.3,15.8),(2.75,)*3)); a=np.array([-7,-22.5,27.]); ring=np.sqrt((np.sqrt((X-a[0]-3)**2+(Z-a[2]+2.8)**2)-2.7)**2+(Y-a[1])**2)-.5
    s.d=np.minimum(np.minimum(np.minimum(s.d,tus),eye),ring).astype(F)
    v,f=s.mesh(); g=g_(s,h,v); n=normals(v,f); T,E,G,Q=g(tus)<.12,g(eye)<.1,g(ring)<.12,g(ear); x,y,z=v.T
    nose=ss(38.5,41,x)*(~T); fu=fur(v,31,(.75,0,.66)); hard=T|E|G; amp=(1-nose)*.42*(~hard)
    v=v+n*(fu*amp+noise(v,1.3,33)*.10*nose)[:,None]; c=furcol(v,31,fu); c=mix(c,[.34,.27,.20],ss(20,36,x)*.55)
    c=mix(c,[.20,.085,.075],nose*.92); c=mix(c,[.02,.01,.01],nose*ss(46,43.4,x)*ss(1.9,1.1,np.hypot((np.abs(y)-3.5)/1.25,(z-4.6)/1.9)))
    c=mix(c,[.30,.15,.13],ss(.8,-1.2,Q)*ss(-.1,.55,n[:,0])*(z>17)*.8); c=mix(c,[.03,.02,.018],ss(6.0,3.0,np.sqrt((x-18.5)**2+(np.abs(y)-8.6)**2+(z-16)**2))*.8)
    li=np.abs(z-(-.9+.01*(x-20)**2-np.maximum(0,16-x)*.35)); c=mix(c,[.03,.012,.012],ss(1.3,.4,li)*(x>9)*(np.abs(y)>2)*(x<37))
    sc=np.abs((y+9.5)-(z-14)*.35); c=mix(c,[.42,.22,.20],ss(.9,.3,sc)*ss(5,8,z)*ss(27,24,z)*(x>8)*(y<0)*.85)                  # scar across the eye
    c[T]=mix(np.tile([.66,.58,.40],(len(v),1)),[.24,.15,.07],ss(6,-2,z))[T]; c[G]=[.70,.47,.13]
    for a in(-1,1):
        e=E&(np.sign(y)==a); d=np.array([1,a*.22,.0]); d/=np.linalg.norm(d); o=(v-[15.7,a*8.3,15.8])/2.75; t=o@d; w=np.tile([.55,.47,.36],(len(v),1)); w=mix(w,[.62,.30,.03],ss(.80,.85,t)); w=mix(w,[.10,.03,.0],ss(.80,.83,t)*ss(.87,.84,t)); w=mix(w,[0,0,0],ss(.955,.97,t)); c[e]=w[e]
    ro=np.where(E,.08,np.where(T,.3,np.where(G,.25,.78-.45*nose))); return v,f,np.clip(c,0,1),ro
def arm(h):
    s=S((-19,-18,-44),(20,19,17),h); s.d=s.ell((0,0,-1),(14,12.5,14.5)); s.path([(0,0,-2),(0,0,-20),(0,0,-37)],[12,10.5,9.0],6); s.add(s.ell((7.5,0,-19),(9,9.5,12)),4); s.add(s.ell((-7,0,-17),(8,9.5,13)),4)
    sk=s.d.copy(); sl=np.maximum(sk-1.0,-(s.Z+21)).astype(F); cu=np.maximum(np.maximum(sk-2.1,np.abs(s.Z+20.5)-3.2),-(sk+.4)).astype(F); ga=np.maximum(np.maximum(sk-1.9,np.abs(s.Z+9)-1.0),-(sk+.4)).astype(F)
    s.d=np.minimum.reduce([sk,sl,cu,ga]); return cloth(s,h,sk,sl,cu,ga,51)
def cloth(s,h,sk,sl,cu,ga,seed):
    v,f=s.mesh(); g=g_(s,h,v); n=normals(v,f); a=np.argmin([g(sk)+.05,g(sl),g(cu),g(ga)],0); fu=fur(v,seed); w=noise(v,5,seed+1,2)*.35
    v=v+n*np.where(a==0,fu*.45,w)[:,None]; c=furcol(v,seed,fu); c[(a==1)|(a==2)]=W; c[a==3]=[.02,.02,.022]; c*=(1-.35*ss(.2,1.4,noise(v,8,seed+3)))[:,None]; return v,f,np.clip(c,0,1),np.where(a==3,.4,.8)
def fore(h):
    """elbow at the origin, hand towards -Z, palm towards +X... thumb towards -Y"""
    s=S((-16,-18,-68),(19,16,12),h); s.d=s.ell((0,0,0),(8.8,8.8,9)); s.path([(0,0,0),(0,0,-12),(0,0,-26),(0,0,-37)],[8.6,9.6,7.6,6.0],5); s.add(s.ell((2,0,-10),(9,9.8,11)),4)
    s.add(s.ell((0,0,-44),(5.2,8.8,8.6)),4); N=np.full(s.n,1e3,F)
    for i in range(4):
        y=(i-1.5)*4.3; L=[.88,1,1,.85][i]; p=np.array([[0,y,-47],[.8,y*1.08,-53.5],[2.6,y*1.08,-53.5-5.0*L],[5.4,y*1.05,-54.5-8.0*L]]); s.path(p,[3.1,2.7,2.5,2.1],1.2)
        d=(p[3]-p[2])/np.linalg.norm(p[3]-p[2]); N=np.minimum(N,s.cap(p[3]-d*.3,p[3]+d*2.2,2.25,1.3))
    p=np.array([[1,-6,-40],[3.5,-11.5,-45],[6,-13.6,-50],[8,-13.2,-53.5]]); s.path(p,[3.4,3.1,2.7,2.2],2); d=(p[3]-p[2])/np.linalg.norm(p[3]-p[2]); N=np.minimum(N,s.cap(p[3]-d*.3,p[3]+d*2.0,2.3,1.35))
    s.d=np.minimum(s.d,N).astype(F); v,f=s.mesh(); g=g_(s,h,v); nl=g(N)<.1; n=normals(v,f); z=v[:,2]; fu=fur(v,71); am=ss(-52,-42,z)
    v=v+n*(np.where(nl,0,fu*(.10+.38*am)))[:,None]; c=furcol(v,71,fu); c=mix(c,[.27,.17,.13],ss(-42,-54,z)*.8); c[nl]=[.045,.036,.03]; return v,f,np.clip(c,0,1),np.where(nl,.3,.8)
def bristles(pts,nrm,L,seed,w=.22,back=(-.55,0,.1)):
    r=np.random.default_rng(seed); V=[];Fc=[];k=0;m=5
    for p,n in zip(pts,nrm):
        l=L*r.uniform(.55,1.15); v=n+r.normal(0,.16,3); P=[p-n*.4]
        for j in range(m): v=v+np.array(back)*.42; P.append(P[-1]+v/np.linalg.norm(v)*l/m)
        P=np.array(P); t=np.gradient(P,axis=0); t/=np.linalg.norm(t,axis=1,keepdims=True); a=np.cross(t,[.1,1,.2]); a/=np.linalg.norm(a,axis=1,keepdims=True); b=np.cross(t,a); ww=w*r.uniform(.7,1.4)*np.linspace(1,.08,m+1)[:,None]
        R=np.stack([P+(a*np.cos(q)+b*np.sin(q))*ww for q in np.arange(3)*2.0944],1).reshape(-1,3)
        for j in range(m):
            for q in range(3): A,B=k+j*3+q,k+j*3+(q+1)%3; Fc+=[[A,B,B+3],[A,B+3,A+3]]
        V.append(R); k+=len(R)
    return np.concatenate(V),np.array(Fc)
def mane(v,f,n,where,num,seed,**k):
    r=np.random.default_rng(seed); i=r.choice(np.where(where)[0],num); return bristles(v[i],n[i],k.pop('L'),seed,**k)
if __name__=='__main__':
    import pickle,sys,time; q=float(sys.argv[1]); t=time.time(); B=body(.75*q); H=head(.42*q); U=arm(.45*q); R=fore(.4*q); n=normals(H[0],H[1]); x,y,z=H[0].T
    m1=mane(H[0],H[1],n,(np.abs(y)<4.2)&(z>14)&(x<14)&(n[:,2]>-.1),900,1,L=9); m2=mane(H[0],H[1],n,(np.abs(y)>8)&(x<6)&(x>-16)&(z<8)&(z>-14),700,2,L=5,back=(-.6,0,-.5)); m3=mane(H[0],H[1],n,(z<-4)&(x>8)&(x<30),260,3,L=6,back=(-.2,0,-.9))
    n=normals(B[0],B[1]); x,y,z=B[0].T; m4=mane(B[0],B[1],n,(z>183)&(np.abs(y)<22)&(x<14),700,4,L=8,back=(-.7,0,.1))
    def j(*a): k=0;V=[];Fc=[]; [ (V.append(v),Fc.append(f+k),k:=k+len(v)) for v,f in a]; return np.concatenate(V),np.concatenate(Fc)
    pickle.dump(dict(Body=B,Head=H,UpperArm=U,Forearm=R,hHead=j(m1,m2,m3),hBody=m4),open('boar.pkl','wb')); print(time.time()-t,[len(a[0]) for a in(B,H,U,R)])
