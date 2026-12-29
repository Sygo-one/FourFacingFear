import pickle,sys,time; from r import *; from PIL import Image
H,K,B,A=pickle.load(open('hi.pkl','rb'))
def bake(name,v,f,c,ro,tris,res,extra=None):
    t=time.time(); clean(); s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.samples=4
    hi=obj('hi',v,f,mat('hi'),c,ro); lo=obj(name,v,f,mat('x',.5,(1,1,1)))
    bpy.context.view_layer.objects.active=lo; hi.select_set(False); lo.select_set(True)
    d=lo.modifiers.new('d','DECIMATE'); d.ratio=tris/len(f); bpy.ops.object.modifier_apply(modifier='d')
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.delete_loose(); bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(62),island_margin=.004); bpy.ops.object.mode_set(mode='OBJECT')
    m=bpy.data.materials.new('Skin'); m.use_nodes=True; lo.data.materials.clear(); lo.data.materials.append(m); im={}
    n=m.node_tree.nodes.new('ShaderNodeTexImage'); m.node_tree.nodes.active=n
    b=s.render.bake; b.use_selected_to_active=True; b.cage_extrusion=.004; b.max_ray_distance=.012; b.margin=8; b.use_pass_direct=b.use_pass_indirect=False; b.use_pass_color=True; b.normal_g='NEG_Y'
    hi.select_set(True); lo.select_set(True)
    for typ in('DIFFUSE','ROUGHNESS','NORMAL'):
        i=bpy.data.images.new(typ,res,res); i.colorspace_settings.name='sRGB' if typ=='DIFFUSE' else 'Non-Color'; n.image=i; bpy.ops.object.bake(type=typ)
        i.filepath_raw=f'/tmp/a/{typ}.png'; i.file_format='PNG'; i.save(); im[typ]=Image.open(f'/tmp/a/{typ}.png').convert('RGB')
    im['NORMAL'].save(f'out/T_{name}_Normal.png'); o=im['DIFFUSE'].copy(); o.putalpha(im['ROUGHNESS'].convert('L')); o.save(f'out/T_{name}_Color.png')
    bpy.data.objects.remove(hi); bpy.ops.object.select_all(action='DESELECT')
    if extra:
        h=obj('hair',*extra,bpy.data.materials.new('Hair')); u=h.data.uv_layers.new(name=lo.data.uv_layers[0].name); u.data.foreach_set('uv',np.tile([.01,.01,.02,.01,.02,.02],len(extra[1])).astype('f')); h.select_set(True)
    lo.select_set(True); bpy.context.view_layer.objects.active=lo
    if extra: bpy.ops.object.join()
    lo.name=lo.data.name='SM_'+name
    bpy.ops.export_scene.fbx(filepath=f'out/SM_{name}.fbx',use_selection=True,object_types={'MESH'},mesh_smooth_type='FACE',use_tspace=False,bake_anim=False,apply_unit_scale=True)
    print(name,len(lo.data.polygons),[x.name for x in lo.data.materials],round(time.time()-t))
bake('MonsterHead',H[0],H[1],H[2],H[3],55000,2048,K); bake('MonsterBody',B[0],B[1],B[2],B[3],22000,2048); bake('MonsterArm',A[0],A[1],A[2],A[3],12000,1024)
