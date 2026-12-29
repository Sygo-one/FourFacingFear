from props import *; import bpy,math,sys,json
from r import shot,clean
textures(); TEX=dict(Wood='Planks',Earth='Earth',Felt='Felt')
def bmat(n):
    m=bpy.data.materials.get(n) or bpy.data.materials.new(n); m.use_nodes=True; t=m.node_tree; b=next(x for x in t.nodes if x.type=='BSDF_PRINCIPLED')
    if len(t.nodes)>2: return m
    if n in TEX:
        c=t.nodes.new('ShaderNodeTexImage'); c.image=bpy.data.images.load(f'/root/m/out/T_{TEX[n]}_Color.png',check_existing=True); c.image.alpha_mode='CHANNEL_PACKED'; t.links.new(c.outputs[0],b.inputs['Base Color']); t.links.new(c.outputs[1],b.inputs['Roughness'])
        q=t.nodes.new('ShaderNodeTexImage'); q.image=bpy.data.images.load(f'/root/m/out/T_{TEX[n]}_Normal.png',check_existing=True); q.image.colorspace_settings.name='Non-Color'; k=t.nodes.new('ShaderNodeNormalMap'); t.links.new(q.outputs[0],k.inputs[1]); t.links.new(k.outputs[0],b.inputs['Normal'])
    else:
        c,ro,me=COL[n]; b.inputs['Base Color'].default_value=(*c,1); b.inputs['Roughness'].default_value=ro; b.inputs['Metallic'].default_value=me
        if n=='Glow': b.inputs['Emission Color'].default_value=(*c,1); b.inputs['Emission Strength'].default_value=6
    return m
def build(name,m):
    v=np.concatenate(m.v)*[1,-1,1]; F=[q[::-1] for q in m.f]; me=bpy.data.meshes.new('SM_'+name); me.from_pydata((v/100).tolist(),[],F); sl=sorted(set(m.m)); [me.materials.append(bmat(x)) for x in sl]
    me.polygons.foreach_set('material_index',[sl.index(x) for x in m.m]); u=me.uv_layers.new(name='UV'); P=np.array([x.co for x in me.vertices])*100/200
    uv=np.zeros((len(me.loops),2)); 
    for p in me.polygons:
        q=P[list(p.vertices)]; n=np.abs(np.cross(q[1]-q[0],q[2]-q[0])); a=int(np.argmax(n)); 
        t=q[:,[1,2]] if a==0 else(q[:,[0,2]] if a==1 else q[:,[0,1]])
        if sl[p.material_index] in('Wood',) and a!=2: t=t[:,::-1]      # vertical planks
        uv[p.loop_start:p.loop_start+p.loop_total]=t
    u.data.foreach_set('uv',uv.astype('f').ravel()); me.update(); o=bpy.data.objects.new('SM_'+name,me); bpy.context.collection.objects.link(o)
    bpy.context.view_layer.objects.active=o; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    if name.startswith('Burrow') or name in('Plate','RouletteWheel','Key','Chip10','Chip50'):
        bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.remove_doubles(threshold=.0002); bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(38)); return o
if __name__=='__main__':
    clean(); O={}
    for n,f in ALL.items():
        O[n]=build(n,f()); bpy.ops.object.select_all(action='DESELECT'); O[n].select_set(True); bpy.ops.export_scene.fbx(filepath=f'out/SM_{n}.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',bake_anim=False); O[n].hide_render=True; print(n,len(O[n].data.polygons),[m.name for m in O[n].data.materials])
    bpy.ops.wm.save_as_mainfile(filepath='/root/m/props.blend')
