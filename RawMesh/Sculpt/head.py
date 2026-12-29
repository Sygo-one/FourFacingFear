import sys; from sdf import *
def head(h):
    s=S((-13,-9.5,-40),(12,9.5,16),h); A=s.add
    # skull
    A(s.ell((-2,0,5),(9.6,7.3,8.8))); A(s.ell((2.2,0,-3),(5.6,5.0,8)),3)
    for y in(-1,1):
        s.path([(7.6,0*y,2.6),(7.4,y*3,3.4),(3.6,y*5.9,2.2)],[1.0,1.0,.8],3.2)               # brow
        s.path([(6.6,y*3.1,-3.0),(4.2,y*5.3,-2.4),(-1,y*6.5,-.6)],[.8,1.0,.7],3.0)          # cheekbone
        s.sub(s.ell((2.5,y*6.9,-7.5),(4.5,2.3,4.2)),2.2)                                       # hollow cheek
        s.sub(s.ell((1,y*8.3,4.5),(4,1.8,3.5)),2)                                              # temple
        # mandible, unhinged
        s.path([(-1.2,y*5.9,-3),(-.6,y*5.6,-11),(2.2,y*4.2,-18),(6.0,y*1.6,-21.5),(6.4,0,-21.8)],[1.0,1.15,1.15,1.25,1.4],1.6)
        # skin stretched between the jaws
        s.path([(2.4,y*5.0,-4),(1.6,y*5.0,-11),(3.2,y*3.9,-17)],[1.0,.75,1.0],2.2)
        s.path([(-1,y*5.4,-5),(-1.2,y*5.2,-12),(.5,y*3.8,-18)],[1.6,1.4,1.4],2.0)
    A(s.cap((5.6,0,-5.4),(5.0,0,-6.6),3.3,2.9),2)                                              # upper jaw
    A(s.cap((-3,0,-6),(-2.4,0,-17),4.2,3.0),2.5)                                               # back of the throat
    A(s.cap((1.5,0,-20),(-2,0,-22),2.6,3),2)
    # neck: stretched tendons
    A(s.cap((-5,0,-6),(-5,0,-40),3.1,2.9),2.5)
    for y in(-1,1):
        s.path([(-3.5,y*5.8,-4),(-2.6,y*3.9,-20),(-.5,y*1.6,-40)],[1.1,.7,.85],.7)
        s.path([(-1.2,y*4.2,-14),(-1.8,y*3.6,-27),(-3,y*4.2,-40)],[.7,.5,.7],.7)
    for i in range(9): A(s.cap((-.9,-1.1,-22-2.1*i),(-.9,1.1,-22-2.1*i),1.05),.6)             # windpipe
    # mouth
    s.sub(s.ell((7.4,0,-12.6),(8.2,3.75,6.9)),1.0); s.sub(s.ell((2.4,0,-13),(4.4,3.3,5.6)),1.0)
    # sockets, nose
    for y in(-1,1):
        s.sub(s.ell((8.0,y*3.25,.2),(4.6,2.45,2.3)),1.5); s.sub(s.ell((8.3,y*.75,-3.4),(2.4,.55,1.35)),.5)
    s.path([(7.6,0,1.8),(8.3,0,-1.3)],[.75,.6],1.0)
    skin=s.d.copy()
    # torn strands across the mouth corners
    r=np.random.default_rng(3)
    for y in(-1,1):
        for i in range(4):
            x=5.2-1.25*i+r.uniform(-.3,.3); s.path([(x,y*(3.1+.25*i),-6.3),(x-.6,y*(3.35+.25*i),-12.5),(x-.2,y*(3.0+.2*i),-18.6)],[.42,r.uniform(.10,.2),.42],.7)
    flesh=s.d.copy()
    # teeth: long, thin, uneven
    T=np.full(s.n,1e3,F)
    for up in(0,1):
        n=15 if up else 13
        for i in range(n):
            a=(i/(n-1)-.5)*2.75+r.uniform(-.04,.04); R=(3.05,3.0)if up else(2.75,2.6)
            cx=5.0 if up else 3.9; x,y=cx+np.cos(a)*R[0]*1.05,np.sin(a)*R[1]; L=r.uniform(1.7,3.6)*(1.15 if abs(a)<.9 else .8)
            z0=-6.6 if up else -19.0; dz=-L if up else L*.95; w=r.uniform(.36,.5)
            T=np.minimum(T,s.cap((x-.3,y,z0),(x+r.uniform(-.1,.5),y*.93+r.uniform(-.25,.25),z0+dz),w,.07))
    gum=smin(flesh,s.d,0)
    s.add(T,.35)
    # eyes: too big, sunk in black sockets
    E=np.minimum(s.ell((5.0,-3.2,.15),(1.85,)*3),s.ell((5.0,3.2,.15),(1.85,)*3)); s.d=np.minimum(s.d,E)
    v,f=s.mesh(); q=((v-s.lo)/h).T
    g=lambda a: ndi.map_coordinates(a,q,order=1)
    return v,f,g(skin),g(T),g(E)
def finish(v,f,skin,T,E):
    n=-normals(v,f); X,Y,Z=v.T; tooth=ss(.12,-.02,T); eye=(E<.06)&(T>.2)
    soft=(1-tooth)*(~eye)
    mx,mz=np.maximum(np.abs(Y)/3.75,1e-3),(Z+12.6)/6.9; mr=np.hypot(Y/3.75,mz); inm=ss(1.06,.9,mr)*ss(-6.5,-5,X)*(np.abs(Y)<4.4)   # inside of the mouth
    er=np.min([np.hypot((Y-y*3.25)/2.25,(Z-.2)/2.15) for y in(-1,1)],0); front=ss(1,4.5,X)
    ang=np.arctan2(mz,Y/3.75); ae=np.arctan2(Z-.2,np.abs(Y)-3.25)
    warp=noise(v,3,1)
    wr=np.sin(ang*34+warp*2.2)*ss(1.75,1.12,mr)*ss(.9,1.1,mr)*front*.11                              # folds pulled by the mouth
    wr+=np.sin(er*13+warp*1.6)*ss(2.1,1.2,er)*ss(.85,1.05,er)*front*.075                              # rings around the eyes
    wr+=np.sin(Z*4.2+warp*2.5+Y*.4)*ss(4,6,Z)*front*.045; wr+=np.sin((np.abs(Y)*1.0+Z*.55)*5+warp*3)*ss(2,4,np.abs(Y))*ss(-1,-4,Z)*ss(-20,-12,Z)*.05                                              # forehead
    lump=noise(v,2.2,2)*.14+noise(v,.7,4,3)*.06; pits=-np.maximum(noise(v,.8,5,2)-.9,0)*.2
    ribs=np.sin(X*5+warp*1.5)*.10*inm
    v=v+n*((wr+lump+pits+ribs)*soft)[:,None]
    c=np.tile([.50,.475,.43],(len(v),1)); m=noise(v,4,6); 
    c=mix(c,[.33,.36,.35],ss(-.2,1.4,m)*.8); c=mix(c,[.36,.20,.19],ss(.2,1.3,noise(v,2.6,7))*.6); c=mix(c,[.10,.085,.09],ss(.55,1.5,noise(v,1.7,21))*.75)
    vein=np.abs(noise(v,3.4,8,3)); c=mix(c,[.15,.13,.18],ss(.10,.0,vein)*.6*ss(-.4,.8,noise(v,7,9)))
    c*=(1+np.clip((wr+pits)*3.2,-.6,.25))[:,None]
    c=mix(c,[.025,.018,.02],ss(1.7,1.0,er)*front*.97)                                                # black sockets
    c=mix(c,[.05,.02,.02],ss(1.32,.98,mr)*front*.85)
    drip=ss(.2,1.0,noise(np.c_[X*.4,Y,Z*.10],.9,11,2)+.5)*front
    c=mix(c,[.02,.012,.014],drip*ss(1.4,.4,np.abs(Y)/5)*ss(-17,-20,Z)*.9)                              # something black runs from the mouth
    tear=ss(1.0,.35,np.abs(np.abs(Y)-3.3-.25*np.sin(Z*.8)))*ss(-1.2,-2.2,Z)*ss(-13,-5,Z)*front; c=mix(c,[.02,.015,.018],tear*.85)
    c=mix(c,[.05,.012,.012],inm); c=mix(c,[.008,.004,.004],inm*ss(4.2,1.8,X))
    c=mix(c,[.05,.04,.04],ss(-24,-40,Z)*.55)
    tz=np.abs(Z+12.8)/6.2; tc=mix(np.tile([.60,.52,.34],(len(v),1)),[.10,.06,.035],ss(.62,1.02,tz)); c=mix(c,[0,0,0],tooth)+tc*tooth[:,None]*(1+.18*noise(v,.4,12)[:,None])
    for y in(-1,1):
        e=eye&(np.sign(Y)==y); r=np.hypot(Y-y*3.12,Z-.1)/1.85; w=np.tile([.66,.63,.56],(len(v),1))
        w=mix(w,[.45,.10,.07],ss(.03,.0,np.abs(noise(v,1.1,13,2)))*ss(.35,.8,r)*.7); w=mix(w,[.32,.34,.33],ss(.46,.38,r)*.75); w=mix(w,[0,0,0],ss(.19,.14,r)); w=mix(w,[.12,.07,.06],ss(.75,1.0,r)); w[X<3.8]*=.1; c[e]=w[e]
    rough=np.where(eye,.12,np.where(tooth>.5,.3,.62-.3*inm-.25*drip*ss(-17,-20,Z)))
    return v,np.clip(c,0,1),rough
def hair(n=640,seed=5):
    r=np.random.default_rng(seed); V=[];Fc=[];k=0
    for i in range(n):
        th=r.uniform(-np.pi,np.pi); ph=r.uniform(.05,1.28)
        d=np.array([np.cos(th)*np.sin(ph),np.sin(th)*np.sin(ph),np.cos(ph)])
        if d[0]>.62 and d[2]<.72: continue
        p=np.array([-2,0,5])+d*[9.75,7.45,8.95]; out=d*[1,1,.35]; face=d[0]>.3
        if face and (abs(d[1])<.52 and r.random()<.93): continue
        L=r.uniform(26,56)*(r.uniform(.35,.9) if face else 1); m=16; pts=[p]; v=out*1.0+[0,(np.sign(p[1]) or 1)*(.8 if face else .1),.0]
        wob=r.uniform(0,6,3); amp=r.uniform(.05,.22)
        for j in range(m):
            v=v*.60+np.array([0,0,-.62])+amp*np.sin(wob+j*r.uniform(.5,.9)); st=v/np.linalg.norm(v)*L/m; q=pts[-1]+st
            c=(q-[-2,0,1])/[10.1,7.9,13.5]; l=np.linalg.norm(c)
            if l<1 and q[2]>-14: q=np.array([-2,0,1])+c/l*[10.1,7.9,13.5]
            if q[2]<-12 and q[2]>-26 and abs(q[1])<5.6 and q[0]>-3: q[1]=np.sign(q[1])*5.6+ (q[1]-np.sign(q[1])*5.6)*.3
            pts.append(q)
        pts=np.array(pts)
        if ((pts[:,0]>3)&(np.abs(pts[:,1])<5.4)&(np.abs(pts[:,2])<4)).any() and r.random()<.9: continue
        w=r.uniform(.10,.34)*np.r_[np.linspace(.7,1,4),np.linspace(1,.08,m-3)]
        t=np.gradient(pts,axis=0); t/=np.linalg.norm(t,axis=1,keepdims=True); a=np.cross(t,out); a/=np.linalg.norm(a,axis=1,keepdims=True)+1e-9; b=np.cross(t,a)
        ring=np.stack([pts+(a*np.cos(g)*1.5+b*np.sin(g)*.7)*w[:,None] for g in np.arange(4)*np.pi/2],1).reshape(-1,3)
        for j in range(m):
            for g in range(4): A,B=k+j*4+g,k+j*4+(g+1)%4; Fc+=[[A,B,B+4],[A,B+4,A+4]]
        V.append(ring); k+=len(ring)
    return np.concatenate(V),np.array(Fc)
