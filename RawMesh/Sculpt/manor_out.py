from manor import *; import props_out as P
from props_out import *; mtex(); P.TEX.update(Brick='Brick',Concrete='Concrete',Wallpaper='Wallpaper')
def quad(name,w,h,uv,mat,x=0):      # faces +X, seen from the front the picture is not mirrored
    me=bpy.data.meshes.new('SM_'+name); V=[(x,w/2,-h/2),(x,-w/2,-h/2),(x,-w/2,h/2),(x,w/2,h/2)]; me.from_pydata([(a/100,-b/100,c/100) for a,b,c in V],[],[(0,1,2,3)]); me.materials.append(bpy.data.materials.get(mat) or bpy.data.materials.new(mat)); u=me.uv_layers.new(name='UV'); u0,v0,u1,v1=uv
    for l,c in zip(u.data,((u0,v0),(u1,v0),(u1,v1),(u0,v1))): l.uv=c
    me.update(); o=bpy.data.objects.new('SM_'+name,me); bpy.context.collection.objects.link(o); 
    if me.polygons[0].normal.x<0: me.flip_normals()
    return o
def export(n,o): bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.export_scene.fbx(filepath=f'out/SM_{n}.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',bake_anim=False); o.hide_render=True
if __name__=='__main__':
    clean()
    for n,f in MAN.items(): o=build(n,f()); export(n,o); print('OUT',n,len(o.data.polygons),[m.name for m in o.data.materials],[round(x*100) for x in o.dimensions])
    for k in('GlowGreen',): b=next(x for x in bpy.data.materials[k].node_tree.nodes if x.type=='BSDF_PRINCIPLED'); b.inputs['Emission Color'].default_value=(*COL[k][0],1); b.inputs['Emission Strength'].default_value=1
    bpy.ops.wm.save_as_mainfile(filepath='/root/m/manor.blend')
