# the boar without his clothes: bare chest, boxing shorts. Same skeleton as before
from boar import *
import boar as B0
SHORT=np.array([.33,.018,.016]); BAND=np.array([.70,.62,.46]); GOLD=np.array([.62,.36,.06])
def cavity(s,h,v,r): return ndi.map_coordinates(ndi.gaussian_filter(s.d,r/h),((v-s.lo)/h).T,order=1)
def body(h,legs=True):
    s=S((-36,-64,0 if legs else 74),(42,64,206),h); A=s.add; X,Y,Z=s.X,s.Y,s.Z
    s.d=s.ell((0,0,101),(18.5,23.5,17)); A(s.ell((2,0,122),(20.5,24,24)),7); A(s.ell((0,0,151),(24,37,26)),9)
    for y in(-1,1):
        A(s.ell((-5,y*30,146),(13,12.5,25)),7); s.path([(-7,y*7,192),(-5,y*21,184),(-2,y*37,174)],[11.5,12,10],7)          # lats, traps
        A(s.ell((-1,y*43,167),(14.5,14.5,15.5)),5); A(s.ell((-15,y*16,152),(10,16,22)),5)
        A(s.ell((9,y*18.5,117),(8,6.5,14)),4)                                                                                  # obliques
        for i in range(4): s.path([(13-1.6*i,y*(21+1.6*i),140-6*i),(5-1.2*i,y*(28.5+.4*i),145-6*i)],[2.6,2.2],2.2)          # ribs
        if legs: s.path([(1,y*13,96),(5,y*16.5,74),(4.5,y*17,52),(-1.5,y*17.5,33),(-2,y*18,13)],[18,17.5,12.8,12.6,9.6],5); A(s.ell((-6,y*17.5,36),(9,10.5,14)),4); A(s.ell((9,y*18,70),(11,11,17)),4)
    A(s.cap((-3,0,176),(2,0,200),19.5,16.5),8)
    for z,x,r in((137,17.8,5.6),(126.5,19.0,5.7),(115.5,18.2,5.7)):
        for y in(-1,1): A(s.ell((x,y*6.0,z),(5.0,6.6,5.0)),2.2)
    for y in(-1,1): A(s.ell((12.6,y*13.0,158.5),(12.6,13.5,11.5)),4); A(s.ell((10.5,y*22.5,159.5),(12.0,14,11.0)),4); A(s.ell((14.5,y*17,152.5),(10.8,14.5,6.4)),2.4)                                                          # chest
    s.sub(s.cap((29.5,0,168),(27.5,0,149),1.6,2.2),3); s.sub(s.ell((24.6,0,106.5),(2.2,1.2,1.7)),1.2)
    skin=s.d.copy(); hem=61+2.2*np.sin(np.arctan2(np.abs(Y)-17,X)*5); of=1.5+np.clip(98-Z,0,40)*.062+.7*np.sin(np.arctan2(np.abs(Y)-17,X)*7)*np.clip((92-Z)/30,0,1)
    tr=np.maximum(skin-of,np.maximum(Z-100,hem-Z)).astype(F); be=np.maximum(np.maximum(skin-3.0,np.abs(Z-100.5)-4.6),-(skin+.5)).astype(F)
    hoof=np.minimum(*[np.maximum(s.cap((1,y*18,-2),(3,y*18,7),11.8,9.4),-(np.abs(Y-y*18)-.7+np.where(X<2,5,0))) for y in(-1,1)]).astype(F) if legs else np.full(s.n,1e3,F)
    s.d=np.minimum.reduce([skin,tr,be,hoof]); v,f=s.mesh(); g=g_(s,h,v); n=normals(v,f); a=np.argmin([g(skin)+.05,g(tr),g(be),g(hoof)],0); x,y,z=v.T; ay=np.abs(y)
    fu=fur(v,3); bare=ss(-2,8,x)*ss(176,168,z)*ss(40,30,ay); w=noise(v,13,5,2); wr=np.sin(z*.42+x*.25+w*4)*.55*(a==1); cv=cavity(s,h,v,2.4)
    v=v+n*np.where(a==0,fu*(.44-.30*bare),np.where(a==1,wr,np.where(a==2,.12*np.sin(np.arctan2(y,x)*60),0)))[:,None]
    c=furcol(v,3,fu); c=mix(c,np.array([.36,.225,.155])*(1+.12*fu[:,None]),bare*.78); c=mix(c,[.10,.066,.046],ss(.2,1.2,noise(v*[1,1,.45],3.2,14)+ss(10,2,ay)*.9)*ss(146,153,z)*ss(171,164,z)*bare*.75)     # hair in the middle of the chest
    c=mix(c,[.12,.075,.055],ss(3.0,1.0,ay)*ss(112,108,z)*bare*.6); nip=np.hypot(ay-20,z-151.5); c=mix(c,[.17,.075,.06],ss(2.4,1.7,nip)*(x>12)); c=c*np.where(a==0,np.clip(1.14-.62*cv,.24,1.16),1)[:,None]
    st=ss(3.4,2.6,np.abs(x-1-.02*(100-z)))*(ay>14); cl=mix(np.tile(SHORT,(len(v),1)),BAND,st*.95); cl=mix(cl,GOLD,ss(1.4,.9,np.abs(np.abs(x-1)-4.6))*(ay>14)*.9); cl=mix(cl,BAND,ss(3.2,2.4,z-61-2.2*np.sin(np.arctan2(ay-17,x)*5))*.95); c[a==1]=(cl*(1+np.clip(wr,-.55,.3)*.55)[:,None])[a==1]
    c[a==2]=BAND; bk=(a==2)&(x>12); d=np.hypot(y,(z-100.5)*1.05); c=mix(c,GOLD,bk*ss(5.0,4.4,d)); c=mix(c,[.12,.05,.01],bk*ss(3.9,3.5,d)*ss(2.4,2.8,d)); c[a==3]=[.05,.042,.036]
    c*=(1-.28*ss(.2,1.4,noise(v,9,11)))[:,None]; return v,f,np.clip(c,0,1),np.where(a==3,.35,np.where(a==1,.55,.78-.22*bare*(a==0)))
def seat(h):
    s=S((-28,-42,0),(66,42,74),h); s.d=s.ell((0,0,50),(20,25,19)); X,Y,Z=s.X,s.Y,s.Z
    for y in(-1,1): s.path([(2,y*13,50),(24,y*18,52),(44,y*21,50)],[18,16.5,12.6],6); s.path([(44,y*21,50),(41,y*21,33),(40,y*21,13)],[12.4,12.4,9.8],4); s.add(s.ell((36,y*21,36),(8.5,10,12)),4)
    sk=s.d.copy(); q=np.arctan2(np.abs(Y)-19,Z-50); tr=np.maximum(sk-(1.6+np.clip(X,0,34)*.05+.7*np.sin(q*7)*np.clip(X/30,0,1)),np.maximum(X-31-2*np.sin(q*5),32-Z)).astype(F)
    ho=np.minimum(*[np.maximum(s.cap((43,y*21,-2),(45,y*21,7),11.8,9.4),-(np.abs(Y-y*21)-.7+np.where(X<44,5,0))) for y in(-1,1)]).astype(F); s.d=np.minimum(np.minimum(sk,tr),ho).astype(F)
    v,f=s.mesh(); g=g_(s,h,v); n=normals(v,f); a=np.argmin([g(sk)+.05,g(tr),g(ho)],0); x,y,z=v.T; fu=fur(v,3); w=noise(v,13,5,2); wr=np.sin(x*.42+z*.25+w*4)*.5*(a==1); cv=cavity(s,h,v,2.2)
    v=v+n*np.where(a==0,fu*.42,np.where(a==1,wr,0))[:,None]; c=furcol(v,3,fu)*np.clip(1.10-.4*cv,.3,1.15)[:,None]; q=np.arctan2(np.abs(y)-19,z-50); cl=mix(np.tile(SHORT,(len(v),1)),BAND,ss(3.4,2.6,np.abs(z-52))*(np.abs(y)>19)*.95); cl=mix(cl,BAND,ss(28,28.8,x-2*np.sin(q*5))*.95); c[a==1]=(cl*(1+np.clip(wr,-.5,.3)*.55)[:,None])[a==1]
    c[a==2]=[.05,.042,.036]; c*=(1-.28*ss(.2,1.4,noise(v,9,11)))[:,None]; return v,f,np.clip(c,0,1),np.where(a==2,.35,np.where(a==1,.55,.78))
def flesh(s,h,seed,bare):
    v,f=s.mesh(); n=normals(v,f); fu=fur(v,seed); cv=cavity(s,h,v,1.8); b=bare(v); v=v+n*(fu*(.42-.16*b))[:,None]; c=furcol(v,seed,fu); c=mix(c,[.31,.195,.135],b*.55); c=c*np.clip(1.14-.6*cv,.26,1.16)[:,None]; c*=(1-.28*ss(.2,1.4,noise(v,8,seed+3)))[:,None]; return v,f,np.clip(c,0,1),.78-.15*b
def arm(h):
    s=S((-21,-20,-47),(22,21,18),h); s.d=s.ell((0,0,-1),(14.5,14,15)); s.path([(0,0,-2),(0,0,-20),(0,0,-37)],[11.5,9.8,9.2],5); s.add(s.ell((6.6,.5,-20),(9.6,10.4,13.5)),4); s.add(s.ell((-7.0,-1,-18),(8.8,10.6,14.5)),4); s.add(s.ell((0,0,-37),(9.6,9.6,8)),3)
    return flesh(s,h,51,lambda v: ss(0,9,v[:,0])*ss(-39,-20,v[:,2]))
def fore(h):
    s=S((-18,-20,-68),(20,18,13),h); s.d=s.ell((0,0,0),(9.8,9.8,9.6)); s.path([(0,0,0),(0,0,-12),(0,0,-26),(0,0,-37)],[9.6,11.6,9.2,6.6],4); s.add(s.ell((4,1.5,-12),(9,10.2,12.5)),2.5); s.add(s.ell((-4.5,-2,-14),(7.6,9.4,13)),2.5)
    s.add(s.ell((0,0,-44),(5.4,9.0,8.6)),4); N=np.full(s.n,1e3,F)
    for i in range(4):
        y=(i-1.5)*4.3; L=[.88,1,1,.85][i]; p=np.array([[0,y,-47],[.8,y*1.08,-53.5],[2.6,y*1.08,-53.5-5.0*L],[5.4,y*1.05,-54.5-8.0*L]]); s.path(p,[3.2,2.8,2.6,2.2],1.2); d=(p[3]-p[2])/np.linalg.norm(p[3]-p[2]); N=np.minimum(N,s.cap(p[3]-d*.3,p[3]+d*2.2,2.3,1.3))
    p=np.array([[1,-6,-40],[3.5,-11.5,-45],[6,-13.6,-50],[8,-13.2,-53.5]]); s.path(p,[3.4,3.1,2.7,2.2],2); d=(p[3]-p[2])/np.linalg.norm(p[3]-p[2]); N=np.minimum(N,s.cap(p[3]-d*.3,p[3]+d*2.0,2.3,1.35))
    s.d=np.minimum(s.d,N).astype(F); v,f=s.mesh(); g=g_(s,h,v); nl=g(N)<.1; n=normals(v,f); z=v[:,2]; fu=fur(v,71); am=ss(-52,-42,z); cv=cavity(s,h,v,1.6)
    v=v+n*(np.where(nl,0,fu*(.10+.36*am)))[:,None]; c=furcol(v,71,fu); c=mix(c,[.27,.17,.13],ss(-42,-54,z)*.8)*np.clip(1.10-.4*cv,.35,1.12)[:,None]; c[nl]=[.045,.036,.03]; return v,f,np.clip(c,0,1),np.where(nl,.3,.8)
if __name__=='__main__':
    import pickle,sys,time; q=float(sys.argv[1]); t=time.time(); B=body(.75*q); T=body(.75*q,False); n=normals(B[0],B[1]); x,y,z=B[0].T; m=mane(B[0],B[1],n,(z>183)&(np.abs(y)<22)&(x<14),700,4,L=8,back=(-.7,0,.1)); n=normals(T[0],T[1]); x,y,z=T[0].T; m2=mane(T[0],T[1],n,(z>183)&(np.abs(y)<22)&(x<14),700,4,L=8,back=(-.7,0,.1))
    pickle.dump(dict(BoarBody=B,BoarTorso=T,BoarLegs=seat(.6*q),BoarUpperArm=arm(.45*q),BoarForearm=fore(.4*q),hBoarBody=m,hBoarTorso=m2),open('boar2.pkl','wb')); print(time.time()-t)
