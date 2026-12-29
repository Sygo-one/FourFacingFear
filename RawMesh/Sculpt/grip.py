from boar import *
SKIN=np.array([.46,.27,.19])
def grip(h,L,k,t,to,kind,seed):
    """right arm, elbow at the origin, hand at z=L. X towards the opponent, palm towards +Y. k: size, t: thickness of the hand, to: of the other hand"""
    s=S((-13*k,-(t+7*k),-10*k),(13*k,to+6*k,L+11*k),h); A=s.add; w=np.array([0,-t*.45,L-8.5*k]); fat=1.25 if kind=='boar' else 1.0
    s.d=s.ell((0,-1*k,0),(4.6*k*fat,4.4*k*fat,5*k)); s.path([(0,-1*k,0),(.3*k,-1.2*k,L*.22),(.2*k,-1.6*k,L*.5),w],[4.4*k*fat,5.0*k*fat,3.9*k*fat,2.75*k],3*k); A(s.ell((1.6*k,-1.6*k,L*.26),(4.4*k*fat,3.9*k*fat,L*.17)),2.5*k)
    A(s.ell((.6*k,-t*.55,L-1.5*k),(4.5*k,t*.55,5.6*k)),2.2*k); A(s.ell((-2.4*k,-t*.30,L-4*k),(2.6*k,t*.42,3.6*k)),1.8*k)
    N=np.full(s.n,1e3,F); n=4
    for i in range(n):
        z=L+(4.3-2.95*i)*k; r=[1.24,1.3,1.24,1.06][i]*k*(1.03 if kind=='boar' else 1); q=[.92,1,.95,.8][i]
        P=np.array([(3.2*k,-t*.62,z),(5.6*k,-t*.25,z+.3*k),(6.3*k,to*.42,z+.1*k),(5.2*k*q,to+.9*k,z-.5*k),(1.6*k*q,to+1.5*k,z-1.0*k)]); s.path(P,[r*1.1,r*1.06,r,r*.95,r*.82],.35*k,own=.3*k,sm=4)
        d=P[4]-P[3]; d/=np.linalg.norm(d); N=np.minimum(N,s.cap(P[4]+d*.35*k+[0,.45*k,0],P[4]+d*(1.5 if kind=='boar' else .9)*k+[0,.35*k,0],r*.72,r*.45))
    P=np.array([(-3.0*k,-t*.3,L-2.5*k),(-3.6*k,to*.1,L+2.6*k),(-2.0*k,to*.50,L+5.2*k),(.9*k,to*.85,L+5.0*k)]); s.path(P,[2.0*k,1.65*k,1.45*k,1.15*k],1.2*k,sm=4); d=P[3]-P[2]; d/=np.linalg.norm(d); N=np.minimum(N,s.cap(P[3]+d*.3*k+[0,0,.4*k],P[3]+d*1.4*k,1.0*k,.6*k))
    sk=np.minimum(s.d,N).astype(F); sl=np.maximum(s.d-1.1*k,s.Z-L*.36-np.sin(np.arctan2(s.Y,s.X)*3)*.8).astype(F) if kind=='man' else np.full(s.n,1e3,F); s.d=np.minimum(sk,sl).astype(F)
    v,f=s.mesh(); g=g_(s,h,v); nn=normals(v,f); nl=(g(N)<.12)&(g(N)<g(sl)); cl=g(sl)<g(sk); z=v[:,2]; cav=ndi.map_coordinates(ndi.gaussian_filter(s.d,1.0*k/h),((v-s.lo)/h).T,order=1); ao=np.clip(1.15-.55*cav/k,.35,1.1)
    if kind=='boar':
        fu=fur(v,seed); am=ss(L-2,L-12,z); v=v+nn*(np.where(nl,0,fu*(.08+.36*am)))[:,None]; c=furcol(v,seed,fu); c=mix(c,[.17,.105,.08],(1-am)*.75); c[nl]=[.045,.036,.03]
    else:
        w_=np.sin(z*1.1+noise(v,5,seed)*3)*.28; ve=np.abs(noise(v*[1,1,.35],2.2,seed+1,2)); v=v+nn*(np.where(cl,w_,ss(.12,0,ve)*.16*ss(L,L*.6,z)*(~nl)))[:,None]
        c=np.tile(SKIN,(len(v),1)); c=mix(c,[.52,.24,.18],ss(-.2,1.3,noise(v,4,seed+2))*.5); c=mix(c,[.30,.20,.20],ss(.12,0,ve)*.35); c[nl]=[.55,.36,.29]; c[cl]=np.array([.012,.018,.028])*(1+.4*noise(v,2,seed+3)[:,None])[cl]
    c=c*ao[:,None]; return v,f,np.clip(c,0,1),np.where(cl,.9,np.where(nl,.3,.55 if kind=='man' else .75))
def sleeve(h):
    """upper arm of the player: elbow at the origin, shoulder towards +Z"""
    s=S((-9,-9,-7),(9,9,66),h); s.d=s.ell((0,0,0),(6.0,5.8,6.0)); s.path([(0,0,0),(0,0,18),(0,0,38),(0,0,52)],[5.8,6.4,7.0,7.4],3); v,f=s.mesh(); n=normals(v,f); w=np.sin(v[:,2]*.8+noise(v,6,5)*4)*.38; v=v+n*w[:,None]; c=np.tile([.012,.018,.028],(len(v),1))*(1+.4*noise(v,2,9)[:,None]+w[:,None]*.6); return v,f,np.clip(c,.004,1),np.full(len(v),.9)
LP,LB=44.,54.
if __name__=='__main__':
    import pickle,sys; q=float(sys.argv[1]); pickle.dump(dict(PlayerGrip=grip(.36*q,LP,1.0,4.6,7.4,'man',91),BoarGrip=grip(.5*q,LB,1.5,7.4,4.6,'boar',71),PlayerSleeve=sleeve(.6*q)),open('grip.pkl','wb'))
