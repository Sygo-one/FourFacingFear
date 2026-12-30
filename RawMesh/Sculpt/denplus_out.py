from denplus import *; import props_out as P
from props_out import *; from manor_out import quad,export
P.TEX.update(Brick='Brick',Concrete='Concrete',Wallpaper='Wallpaper')
if __name__=='__main__':
    clean()
    for n,f in DP.items(): o=build(n,f()); export(n,o); print('OUT',n,len(o.data.polygons),[m.name for m in o.data.materials],[round(x*100) for x in o.dimensions]); o.hide_render=False; o.location.x+=0
    export('Card',quad('Card',11,14.3,(0,0,1,1),'Card'))
    import mathutils
    pos=dict(BoarTable=(0,0),BlackjackTable=(0,3.2),SpyScreen=(0,5.2),BeerMug=(-1.2,-2.2),Beer=(-1.2,-2.5))
    for o in bpy.data.objects:
        k=o.name[3:]
        if k in pos: o.location=(pos[k][0],-pos[k][1],.9 if 'Beer' in k else 0); o.hide_render=False
        if k=='SpyScreen': o.rotation_euler=(0,0,math.pi)
    for k in('GlowScreen','GlowRed'):
        b=next(x for x in bpy.data.materials[k].node_tree.nodes if x.type=='BSDF_PRINCIPLED'); b.inputs['Emission Color'].default_value=(*COL[k][0],1); b.inputs['Emission Strength'].default_value=1.5
    for loc,e in(((-4,1,4),500),((-4,-7,4),400)): l=bpy.data.objects.new('L',bpy.data.lights.new('L','AREA')); l.data.energy=e; l.data.size=2; l.location=loc; l.rotation_euler=(mathutils.Vector((0,loc[1]*.6,.8))-l.location).to_track_quat('-Z','Y').to_euler(); bpy.context.collection.objects.link(l)
    s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.samples=24; s.cycles.use_denoising=True; s.render.resolution_x,s.render.resolution_y=1500,560; c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); s.collection.objects.link(c); c.data.lens=30; c.location=(-7,-1.6,3.6); c.rotation_euler=(mathutils.Vector((0,-1.6,.75))-c.location).to_track_quat('-Z','Y').to_euler(); s.camera=c; s.render.filepath='/tmp/a/dp.png'; bpy.ops.render.render(write_still=True)
