from salon import *; import props_out as P, sys
from props_out import *; from manor_out import export
P.TEX.update(Brick='Brick',Concrete='Concrete',Wallpaper='Wallpaper')
def load(n):
    b=set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=f'out/SM_{n}.fbx'); return [o for o in bpy.data.objects if o not in b][0]
def bld(n,f):
    o=build(n,f()); o.name='SM_'+n
    if n=='SalonRoom':
        u=o.data.uv_layers[0].data; a=np.empty(len(u)*2,'f'); u.foreach_get('uv',a); u.foreach_set('uv',a*.28)
    return o
if __name__=='__main__':
    clean(); only=sys.argv[1:]
    for n,f in SAL.items():
        if only and n not in only: continue
        o=bld(n,f); export(n,o); print('OUT',n,len(o.data.polygons),[m.name for m in o.data.materials],[round(x*100) for x in o.dimensions])
