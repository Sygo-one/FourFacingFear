import numpy as np
from skimage import measure
from scipy import ndimage as ndi
F=np.float32
class S:
    """points X,Y,Z ; d distance ; tools for smooth sculpting (cm)"""
    def __init__(s,lo,hi,h):
        s.lo=np.array(lo,F); s.h=h; n=np.ceil((np.array(hi)-lo)/h).astype(int)+1
        ax=[lo[i]+h*np.arange(n[i]) for i in range(3)]
        s.X,s.Y,s.Z=[a.astype(F) for a in np.meshgrid(*ax,indexing='ij',sparse=True)]
        s.n=n; s.d=np.full(n,1e3,F)
    def ell(s,c,r):
        a,b,e=(s.X-c[0])/r[0],(s.Y-c[1])/r[1],(s.Z-c[2])/r[2]
        k=np.sqrt(a*a+b*b+e*e); return ((k-1)*min(r)).astype(F) if max(r)/min(r)<1.01 else (k*(k-1)/np.maximum(np.sqrt((a/r[0])**2+(b/r[1])**2+(e/r[2])**2),1e-6)).astype(F)
    def cap(s,p,q,r0,r1=None):
        r1=r0 if r1 is None else r1; p=np.array(p,F);v=np.array(q,F)-p
        x,y,z=s.X-p[0],s.Y-p[1],s.Z-p[2]; t=np.clip((x*v[0]+y*v[1]+z*v[2])/(v@v+1e-9),0,1)
        return (np.sqrt((x-t*v[0])**2+(y-t*v[1])**2+(z-t*v[2])**2)-(r0+(r1-r0)*t)).astype(F)
    def add(s,e,k=0): s.d=smin(s.d,e,k)
    def sub(s,e,k=0): s.d=-smin(-s.d,e,k)
    def path(s,pts,rs,k,own=.4,sm=3):
        """tube through points, merged in the body with softness k"""
        P=np.array(pts,float); r=np.array(rs,float); n=len(P)
        if n>2 and sm>1:
            Q=np.r_[[2*P[0]-P[1]],P,[2*P[-1]-P[-2]]]; o=[];ro=[]
            for i in range(n-1):
                a,b,c,d=Q[i:i+4]
                for t in np.arange(sm)/sm: o.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3)); ro.append(r[i]+(r[i+1]-r[i])*t)
            P=np.array(o+[P[-1]]); r=np.array(ro+[r[-1]])
        e=None
        for i in range(len(P)-1):
            c=s.cap(P[i],P[i+1],r[i],r[i+1]); e=c if e is None else smin(e,c,own)
        s.add(e,k); return e
    def mesh(s):
        v,f,_,_=measure.marching_cubes(s.d,0,spacing=(s.h,)*3); return v+s.lo,f[:,::-1]
def smin(a,b,k):
    if k<=0: return np.minimum(a,b)
    h=np.maximum(k-np.abs(a-b),0)/k; return (np.minimum(a,b)-h*h*k*.25).astype(F)
def noise(p,scale,seed,oct=3):
    rng=np.random.default_rng(seed); o=np.zeros(len(p)); a=1.;t=0
    for i in range(oct):
        g=rng.standard_normal((32,32,32)); g=ndi.gaussian_filter(g,.6,mode='wrap'); g/=g.std()
        o+=a*ndi.map_coordinates(g,(p*2**i/scale+rng.uniform(0,32,3)).T%32,order=1,mode='grid-wrap'); t+=a; a*=.5
    return o/t
def normals(v,f):
    n=np.zeros_like(v); t=np.cross(v[f[:,1]]-v[f[:,0]],v[f[:,2]]-v[f[:,0]])
    for i in range(3): np.add.at(n,f[:,i],t)
    return n/np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-9)
def ss(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
def mix(a,b,t): t=np.asarray(t)[:,None]; return a*(1-t)+np.asarray(b)*t
