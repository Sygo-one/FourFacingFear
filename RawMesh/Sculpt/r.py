import bpy,numpy as np,math
from mathutils import Vector
def clean(): bpy.ops.wm.read_factory_settings(use_empty=True)
def mat(name,rough=None,color=None):
    m=bpy.data.materials.new(name); m.use_nodes=True; t=m.node_tree; b=next(n for n in t.nodes if n.type=='BSDF_PRINCIPLED')
    if color is None:
        a=t.nodes.new('ShaderNodeVertexColor'); a.layer_name='Col'; t.links.new(a.outputs[0],b.inputs['Base Color']); t.links.new(a.outputs[1],b.inputs['Roughness'])
    else: b.inputs['Base Color'].default_value=(*color,1); b.inputs['Roughness'].default_value=rough
    return m
def obj(name,v,f,m,c=None,rough=None,scale=.01):
    me=bpy.data.meshes.new(name); me.from_pydata((np.asarray(v)*scale).tolist(),[],np.asarray(f).tolist()); me.update()
    if c is not None:
        a=me.color_attributes.new('Col','FLOAT_COLOR','POINT'); a.data.foreach_set('color',np.c_[c,rough].astype('f').ravel())
    me.shade_smooth(); o=bpy.data.objects.new(name,me); bpy.context.collection.objects.link(o); me.materials.append(m); return o
def shot(path,cam,tgt,res=(700,700),lens=50,light=30,spp=40,fill=.02,off=(.08,-.12,-.1)):
    s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.samples=spp; s.cycles.use_denoising=True; s.cycles.max_bounces=3; s.render.resolution_x,s.render.resolution_y=res
    for o in [o for o in s.objects if o.type in('CAMERA','LIGHT')]: bpy.data.objects.remove(o)
    c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); s.collection.objects.link(c); c.data.lens=lens; c.location=cam; q=(Vector(tgt)-Vector(cam)).to_track_quat('-Z','Y'); c.rotation_euler=q.to_euler(); s.camera=c
    l=bpy.data.objects.new('l',bpy.data.lights.new('l','SPOT')); s.collection.objects.link(l); l.data.energy=light; l.data.spot_size=math.radians(50); l.data.spot_blend=.7; l.data.shadow_soft_size=.02; l.location=Vector(cam)+Vector(off); l.rotation_euler=(Vector(tgt)-l.location).to_track_quat('-Z','Y').to_euler()
    if not s.world: s.world=bpy.data.worlds.new('w')
    s.world.use_nodes=True; 
    for n in s.world.node_tree.nodes:
        if n.type=='BACKGROUND': n.inputs[0].default_value=(.5,.6,.8,1); n.inputs[1].default_value=fill
    s.view_settings.view_transform='AgX'; s.render.filepath=path; bpy.ops.render.render(write_still=True)
