from cellar import *; import props_out as P
from props_out import *; ctex(); P.TEX.update(Brick='Brick',Concrete='Concrete')
if __name__=='__main__':
    clean(); O={}
    for n,f in CEL.items():
        n='Cellar'+n; O[n]=build(n,f()); bpy.ops.object.select_all(action='DESELECT'); O[n].select_set(True); bpy.ops.export_scene.fbx(filepath=f'out/SM_{n}.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',bake_anim=False); O[n].hide_render=True; print('OUT',n,len(O[n].data.polygons),[m.name for m in O[n].data.materials],[round(x*100) for x in O[n].dimensions])
    for k in('GlowScreen','GlowRed','GlowGreen','GlowBlue'):
        if k in bpy.data.materials: b=next(x for x in bpy.data.materials[k].node_tree.nodes if x.type=='BSDF_PRINCIPLED'); b.inputs['Emission Color'].default_value=(*COL[k][0],1); b.inputs['Emission Strength'].default_value=1.5
    bpy.ops.wm.save_as_mainfile(filepath='/root/m/cellar.blend')
