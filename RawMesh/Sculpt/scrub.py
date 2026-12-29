from grip import *
def scrub(h,L=40.):
    """right arm of the player holding a sponge. Elbow at the origin, wrist towards +Z, back of the hand towards +X"""
    s=S((-14,-12,-9),(17,12,L+22),h); A=s.add; q=np.radians(38); u=np.array([np.sin(q),0,np.cos(q)]); n=np.array([np.cos(q),0,-np.sin(q)]); y=np.array([0,1.,0]); w=np.array([0,0,L-8.]); K=w+u*8.2
    s.d=s.ell((0,0,0),(4.6,4.4,5)); s.path([(0,0,0),(.2,0,L*.22),(.2,0,L*.5),w],[4.4,4.9,3.8,2.7],3); A(s.ell((1.2,0,L*.26),(4.2,4.1,L*.17)),2.5)
    s.path([w,w+u*4,K],[2.7,2.9,2.6],2); [A(s.cap(w+u*3+y*a*.6,K+y*a,1.9,1.75),1.6) for a in(-2.9,-1,1,2.9)]
    N=np.full(s.n,1e3,F)
    for i,a in enumerate((3.1,1.05,-1.05,-3.0)):
        l=[.95,1.05,1,.82][i]; r=[1.12,1.16,1.1,.98][i]; P=np.array([K+y*a+n*.2,K+y*a*1.12+u*3.6*l+n*.35,K+y*a*1.15+u*6.6*l-n*1.0,K+y*a*1.12+u*7.6*l-n*3.4]); s.path(P,[r*1.1,r*1.05,r,r*.85],.35,own=.3,sm=4); d=u*.35-n; d/=np.linalg.norm(d); N=np.minimum(N,s.cap(P[3]+u*.45-d*.3,P[3]+u*.35+d*.8,r*.7,r*.45))
    P=np.array([w+u*2.5+y*2.4,w+u*4.6+y*5.0-n*.6,w+u*7.6+y*5.9-n*2.2]); s.path(P,[1.9,1.5,1.15],1.0,sm=4)
    sk=np.minimum(s.d,N).astype(F); C=K+u*2.4-n*3.4; k=[(s.X-C[0])*e[0]+(s.Y-C[1])*e[1]+(s.Z-C[2])*e[2] for e in(u,y,n)]; box=[np.abs(k[0])-6.4,np.abs(k[1])-4.3,np.abs(k[2])-1.75]; sp=(np.sqrt(sum(np.maximum(b+.6,0)**2 for b in box))-.6).astype(F)
    sl=np.maximum(s.d-1.1,s.Z-L*.36-np.sin(np.arctan2(s.Y,s.X)*3)*.8).astype(F); s.d=np.minimum(np.minimum(sk,sl),sp).astype(F)
    v,f=s.mesh(); g=g_(s,h,v); nn=normals(v,f); D=np.array([g(sk),g(sl),g(sp)]); a=np.argmin(D,0); z=v[:,2]; nl=(g(N)<.12)&(a==0); dn=(v-C)@n; ve=np.abs(noise(v*[1,1,.35],2.2,92,2)); pore=ss(.9,1.5,noise(v,1.0,95,2)); w_=np.sin(z*1.1+noise(v,5,91)*3)*.28
    v=v+nn*np.where(a==1,w_,np.where(a==2,-pore*.4,ss(.12,0,ve)*.14*ss(L-6,L*.6,z)*(~nl)))[:,None]
    c=np.tile(SKIN,(len(v),1)); c=mix(c,[.52,.24,.18],ss(-.2,1.3,noise(v,4,93))*.5); c=mix(c,[.30,.20,.20],ss(.12,0,ve)*.35); c[nl]=[.55,.36,.29]; c[a==1]=np.array([.012,.018,.028])*(1+.4*noise(v,2,94)[:,None])[a==1]
    sc=mix(np.tile([.72,.46,.06],(len(v),1)),[.03,.17,.06],ss(-.55,-.75,dn)); sc=sc*(1-.45*pore)[:,None]; c[a==2]=sc[a==2]; v=v*[1,-1,1]; return v,f[:,::-1],np.clip(c,0,1),np.where(a==0,.5,.92)   # made as a left hand, and flipped
if __name__=='__main__':
    import pickle; D=pickle.load(open('new.pkl','rb')); D['PlayerScrub']=scrub(.24); pickle.dump(D,open('new.pkl','wb'))
