src=open('bake.py').read().split("bake('MonsterHead'")[0].replace("H,K,B,A=pickle.load(open('hi.pkl','rb'))","D=pickle.load(open('momo2.pkl','rb'))").replace("extrusion=.004","extrusion=.008").replace("max_ray_distance=.012","max_ray_distance=.025")
src=src.replace("    lo.select_set(True); bpy.context.view_layer.objects.active=lo\n    if extra: bpy.ops.object.join()","    fluff(lo,D['f'+name],SC.get(name,1))\n    lo.select_set(True); bpy.context.view_layer.objects.active=lo\n    bpy.ops.object.join()")
import bpy; from mathutils.bvhtree import BVHTree; from mathutils.interpolate import poly_3d_calc
SC=dict(MomoHead=1.2)
def fluff(lo,a,k):
    """strands with the color of the skin under them, and its normal so that the fur looks soft"""
    me=lo.data; me.calc_loop_triangles(); vs=[v.co for v in me.vertices]; uvl=me.uv_layers[0].data; tr=me.loop_triangles; b=BVHTree.FromPolygons(vs,[tuple(t.vertices) for t in tr]); P=a[0]*k*.01; n=len(P)//7; UV=np.zeros((n,2))
    for i in range(n):
        q=(P[i*7]+P[i*7+1])/2; c,_,j,_=b.find_nearest(Vector(q)); t=tr[j]; w=poly_3d_calc([vs[x] for x in t.vertices],c); UV[i]=sum((np.array(uvl[l].uv)*w[m] for m,l in enumerate(t.loops)),np.zeros(2))
    h=obj('fluff',a[0]*k,a[1],me.materials[0]); u=h.data.uv_layers.new(name=me.uv_layers[0].name); u.data.foreach_set('uv',UV[(np.asarray(a[1]).ravel()//7)].astype('f').ravel()); h.data.normals_split_custom_set_from_vertices(a[2].tolist()); h.select_set(True)
exec(src)
for n,t,r in(('MomoHead',34000,2048),('MomoBody',26000,2048),('MomoArms',22000,2048),('MomoLeg',9000,1024)):
    if len(sys.argv)>1 and n not in sys.argv[1:]: continue
    v,f,c,ro=D[n]; k=SC.get(n,1); e=D.get('h'+n); bake(n,v*k,f,c,ro,t,r,(e[0]*k,e[1]) if e else None); print('dim',n,[round(x*100) for x in bpy.data.objects['SM_'+n].dimensions])
