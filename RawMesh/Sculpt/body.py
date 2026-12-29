from sdf import *
def skin(v,f,seed,disp):
    n=-normals(v,f); c=np.tile([.47,.445,.40],(len(v),1)); d=noise(v,3,seed)*.16+noise(v,.8,seed+1,3)*.06
    v=v+n*(d*disp)[:,None]
    c=mix(c,[.31,.34,.33],ss(-.2,1.4,noise(v,6,seed+2))*.8); c=mix(c,[.34,.19,.18],ss(.2,1.3,noise(v,3.5,seed+3))*.5)
    c=mix(c,[.10,.085,.09],ss(.5,1.5,noise(v,2.4,seed+4))*.8); c=mix(c,[.14,.12,.17],ss(.1,0,np.abs(noise(v,4,seed+5)))*.55*ss(-.4,.8,noise(v,9,seed+6)))
    return v,n,c
def body(h):
    """feet at z=0, shoulders at 150, neck up to 168"""
    s=S((-22,-29,2),(24,29,172),h)
    def A(e,k=0): s.add(e,k)
    s.d=s.ell((-4,0,128),(8.0,12.0,23)); 
    A(s.cap((-6,0,112),(-6,0,92),5.0,6.5),6)
    for y in(-1,1):
        s.path([(1.5,y*1.2,149),(1,y*9,152),(-3,y*18,151)],[1.0,.95,1.3],1.2)                 # collar bone
        s.path([(-6,y*3,156),(-6,y*11,153),(-4,y*20,149)],[2.5,2.2,3.0],3.5)
        for i in range(9):                                                                        # ribs
            z=145-4.7*i; w=11.2+1.4*np.sin(i/8*np.pi)-(.35*i if i>5 else 0)
            s.path([(5.2-.15*i,y*1.6,z-1.5),(4.4-.1*i,y*w*.55,z-3.2-.2*i),(-.5,y*w*.98,z-1),(-8,y*w*.8,z+4)],[.75,.8,.85,.8],1.5,sm=4)
        s.path([(-4,y*9.5,97),(0,y*7,93)],[2,1.6],2)                                            # hips
    s.path([(5.6,0,148),(5.2,0,120)],[1.3,1.0],1)
    A(s.cap((-4.5,0,150),(-3,0,171),3.4,3.0),3)
    for y in(-1,1): s.path([(1.6,y*1.6,149),(-.6,y*2.4,171)],[.9,.8],.8)
    s.sub(s.ell((7,0,107),(9,8.5,10)),4)                                                           # empty belly
    b=s.d.copy()
    # ragged cloth around the hips
    a=np.arctan2(s.Y,s.X+5); t=np.clip((100-s.Z)/92,0,1); R0=10.5+9*t+(np.sin(a*9+1.3*np.sin(s.Z*.05))*1.0+np.sin(a*17+2)*.5)*(.35+1.3*t)
    cl=np.abs(np.hypot((s.X+5)*1.12,s.Y)-R0)-.55
    hem=16+9*np.sin(a*5+1)+7*np.sin(a*13)+4*np.sin(a*29); cl=np.maximum(cl,np.maximum(s.Z-101-1.5*np.sin(a*4),hem*.9-s.Z)*.7).astype(F)
    s.d=np.minimum(s.d,cl); v,f=s.mesh(); q=((v-s.lo)/h).T; g=lambda x: ndi.map_coordinates(x,q,order=1); cloth=ss(.35,.0,g(cl))
    b0=ndi.gaussian_filter(s.d,3/h*.4); cav=g(b0)-0
    v,n,c=skin(v,f,40,1-cloth); X,Y,Z=v.T
    c=c*np.clip(1-.55*cav,.25,1.1)[:,None]
    drip=ss(.2,1,noise(np.c_[X*.4,Y,Z*.07],1.2,61,2)+.45)*ss(9,2,np.abs(Y))*ss(2,5,X)*ss(112,146,Z); c=mix(c,[.02,.012,.014],drip*.92)
    cc=np.tile([.030,.027,.026],(len(v),1))*(1+.5*noise(v,3,70)[:,None]); c=c*(1-cloth[:,None])+cc*cloth[:,None]
    c=mix(c,[.02,.018,.02],ss(118,95,Z)*.8*(1-cloth))
    return v,f,np.clip(c,0,1),np.where(cloth>.5,.9,.6-.3*drip)
def arm(h):
    """right hand side arm. Shoulder at the origin, hand towards +X"""
    sh,el,wr=np.array([0,0,0.]),np.array([20,17,-23.]),np.array([52,3,-2.])
    s=S((-6,-15,-32),(82,25,24),h); s.d=s.ell((0,0,0),(4,3.6,3.8))
    s.path([sh,(9,9,-11),el,(32,12.5,-15),wr],[2.9,1.9,1.75,1.9,1.35],2,sm=5); s.add(s.ell(el+[-1.0,.8,-.6],(1.9,)*3),2.2)
    s.path([el+[0,1.4,.6],wr+[0,1,.5]],[.8,.8],.9)
    s.add(s.ell(wr,(1.7,1.9,1.5)),1.2); N=np.full(s.n,1e3,F)
    # hand open towards the face of the player, palm down and forward
    for i in range(5):
        if i<4:
            y=(i-1.5)*1.9; k0=wr+[1.5,y*.45,.2]; k1=wr+[10,y*1.25-.3,2.6]; sp=y*1.0
            k2=k1+[6.6-.35*abs(i-1.3),sp*.75,2.0]; k3=k2+[5.0,sp*.45,-2.4]; k4=k3+[2.4,sp*.1,-4.0]
        else:
            k0=wr+[1,-1.4,0]; k1=wr+[5,-5,-.6]; k2=k1+[4.6,-3.0,-1.0]; k3=k2+[3.4,-.4,-2.4]; k4=k3+[.6,.4,-2.2]
        s.path([k0,k1,k2,k3,k4],[1.0,.86,.70,.60,.46],1.0,sm=2)
        for k,r in((k1,1.05),(k2,.88),(k3,.74)): s.add(s.ell(k,(r,)*3),.9)
        d=(k4-k3)/np.linalg.norm(k4-k3); e=k4+d*3.6-np.array([.9,0,0]); N=np.minimum(N,s.cap(k4-d*.6+[.25,0,.2],e,.44,.05))
    s.d=np.minimum(s.d,N); v,f=s.mesh(); q=((v-s.lo)/h).T; nail=ss(.15,0,ndi.map_coordinates(N,q,order=1)); cav=ndi.map_coordinates(ndi.gaussian_filter(s.d,.9/h),q,order=1)
    v,n,c=skin(v,f,80,(1-nail)*.8); c=c*np.clip(1.12-.75*cav,.25,1.1)[:,None]
    c=mix(c,[.05,.04,.042],ss(wr[0]+5,wr[0]+19,v[:,0])*.85); c=mix(c,[.045,.035,.025],nail)
    return v,f,np.clip(c,0,1),.58-.28*nail
