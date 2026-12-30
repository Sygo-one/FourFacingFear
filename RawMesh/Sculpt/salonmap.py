import sys; from salon import *; import props_out as P; from props_out import *; from salon_out import load; from mathutils import Matrix,Vector; from mathutils.bvhtree import BVHTree; import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
clean(); C={}; V_=[];F_=[]; S_=[];G_=[]
for n,x,y,z,yaw,s in LAY:
    if n in('SalonRoom','SalonRug','SalonPuddle','SalonMat','Chandelier'): continue
    if n not in C: C[n]=load(n)
    o=C[n]; M_=Matrix.Translation((x,-y,z))@Matrix.Rotation(-math.radians(yaw),4,'Z')@Matrix.Scale(s*100,4)@o.matrix_world; k=len(V_); V_+=[M_@v.co for v in o.data.vertices]; F_+=[[i+k for i in p.vertices] for p in o.data.polygons]
T=BVHTree.FromPolygons(V_,F_)
def clear(x,y,zs=(12,50,90)): return min([T.find_nearest(Vector((x,-y,z)))[3] for z in zs]+[HX-abs(x),HY-abs(y)-20])
def seen(e,x,y):
    for z in(170,110):
        p=Vector((x,-y,z)); q=Vector((e[0],-e[1],e[2])); d=q-p
        if T.ray_cast(p,d.normalized(),d.length-5)[0] is None: return True
    return False
if __name__=='__main__':
    xs=np.arange(-3150,3200,100); ys=np.arange(-2750,2800,100); C_=np.array([[clear(x,y) for x in xs] for y in ys]); posts=[(2050,0),(300,-1950),(-100,1750),(1500,-250)]
    fig,ax=plt.subplots(2,3,figsize=(20,12)); a=ax[0,0]; a.imshow(np.clip(C_,0,400),extent=(-3200,3200,-2800,2800),origin='lower'); a.contour(xs,ys,C_,[60,190],colors=['r','w']); a.set_title('clearance')
    for i,(px,py) in enumerate(posts):
        a=ax.ravel()[i+1]; f=math.atan2(-py,-2700-px); e=(px+144*math.cos(f),py+144*math.sin(f),1264); m=np.array([[seen(e,x,y) for x in xs] for y in ys]); fr=C_>60; a.imshow(np.where(fr,m,.5),extent=(-3200,3200,-2800,2800),origin='lower',cmap='RdYlGn_r'); a.plot(px,py,'bo'); a.set_title(f'{px,py} hidden {(~m&fr).sum()/fr.sum():.2f} clear {clear(px,py,(30,200,500)):.0f}')
    ax[1,2].axis('off')
    for a in ax.ravel()[:5]:
        for n,x,y,z,yaw,s in LAY: a.text(x,y,n.replace('Salon','')[:6],fontsize=7,color='k')
    plt.tight_layout(); plt.savefig('/tmp/a/map.png',dpi=70)
