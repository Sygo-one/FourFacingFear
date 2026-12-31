# portraits, pictures of the map and textures of the interface
import bpy,math,numpy as np; from mathutils import Matrix,Vector; from PIL import Image,ImageDraw,ImageFilter,ImageFont
exec(open('scene.py').read().split("def boar(p,yaw)")[0])
def setup(res,spp=48):
    s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.samples=spp; s.cycles.use_denoising=True; s.cycles.max_bounces=4; s.render.resolution_x,s.render.resolution_y=res; s.render.film_transparent=True; s.render.image_settings.color_mode='RGBA'; s.view_settings.view_transform='Standard'; return s
def cam(p,t,lens,ortho=None):
    s=bpy.context.scene; c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); s.collection.objects.link(c); f=lambda p:Vector((p[0]/100,-p[1]/100,p[2]/100)); c.location=f(p); c.rotation_euler=(f(t)-f(p)).to_track_quat('-Z','Y').to_euler(); c.data.lens=lens
    if ortho: c.data.type='ORTHO'; c.data.ortho_scale=ortho/100
    s.camera=c
def sun(rot,e,c=(1,1,1)): l=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); bpy.context.collection.objects.link(l); l.data.energy=e; l.data.color=c; l.data.angle=.3; l.rotation_euler=[math.radians(a) for a in rot]; return l
def render(p): bpy.context.scene.render.filepath=p; bpy.ops.render.render(write_still=True); return Image.open(p).convert('RGBA')
for o in bpy.data.objects: o.hide_render=True
setup((640,848)); 
def monster():
    r=[]
    for n in('Head','Body','Arm'):
        bpy.ops.import_scene.fbx(filepath=f'out/SM_Monster{n}.fbx'); o=bpy.context.selected_objects[0]; r.append(o)
        for i,m in enumerate(o.data.materials):
            m=m.copy(); o.data.materials[i]=m; t=m.node_tree; b=next(x for x in t.nodes if x.type=='BSDF_PRINCIPLED')
            if 'Hair' in m.name: b.inputs['Base Color'].default_value=(.006,.005,.005,1); continue
            c=t.nodes.new('ShaderNodeTexImage'); c.image=bpy.data.images.load(f'/root/m/out/T_Monster{n}_Color.png'); c.image.alpha_mode='CHANNEL_PACKED'; t.links.new(c.outputs[0],b.inputs['Base Color']); t.links.new(c.outputs[1],b.inputs['Roughness'])
    h,b,a=r; h.matrix_world=T((7,0,186))@h.matrix_world; a2=a.copy(); bpy.context.collection.objects.link(a2); a.matrix_world=T((-4,-20.5,149),(-75,-4,0))@a.matrix_world; a2.matrix_world=T((-4,20.5,149),(-75,4,0),(1,-1,1))@a2.matrix_world
    bpy.ops.mesh.primitive_cone_add(vertices=40,radius1=.075,depth=.26); hat=bpy.context.object; hat.matrix_world=T((5,3,209),(8,0,14)); m=bpy.data.materials.new('hat'); m.use_nodes=True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(.5,.02,.02,1); hat.data.materials.append(m)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=.028); p=bpy.context.object; p.matrix_world=T((3.2,6.1,221.5)); m=bpy.data.materials.new('pom'); m.use_nodes=True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(.9,.88,.8,1); p.data.materials.append(m)
    return [h,b,a,a2,hat,p]
def paint(im,bg,name):
    a=np.asarray(im)/255.; h,w=a.shape[:2]; y,x=np.mgrid[0:h,0:w]; v=np.clip(1.15-1.05*np.hypot((x/w-.5)*1.5,(y/h-.42)*1.25),.12,1); r=np.random.default_rng(4); from scipy import ndimage as ndi; n=ndi.gaussian_filter(r.standard_normal((h,w)),(9,14)); n/=n.std(); B=np.array(bg)[None,None]*(v*(1+.16*n))[...,None]; c=a[...,:3]*a[...,3:]+B*(1-a[...,3:]); c*=np.clip(v*1.35,0,1)[...,None]
    I=Image.fromarray((np.clip(c,0,1)*255).astype('u1')); I=I.filter(ImageFilter.ModeFilter(7)).filter(ImageFilter.SMOOTH); c=np.asarray(I)/255.; cr=ndi.gaussian_filter(r.standard_normal((h,w)),1.6); cr/=cr.std(); c=c*(1-.5*(np.abs(cr)<.035))[...,None]*np.array([1.04,.97,.80]); Image.fromarray((np.clip(c,0,1)*255).astype('u1')).resize((512,680),Image.LANCZOS).save(f'out/T_{name}.png')
L_=[sun((55,-12,40),2.6,(1,.86,.66)),sun((60,20,-60),.7,(.6,.75,1))]
def frame(p,z,x):
    z=np.array(z,float); z/=np.linalg.norm(z); x=np.array(x,float); y=np.cross(z,x); y/=np.linalg.norm(y); x=np.cross(y,z); F=np.diag([1,-1,1]); R=F@np.c_[x,y,z]@F; M=Matrix.Identity(4)
    for i in range(3):
        for j in range(3): M[i][j]=R[i][j]
        M[i][3]=(F@np.array(p))[i]/100
    return M
R=T((0,0,0)); [o.__setattr__('hide_render',False) for o in(put('BoarBody',R),put('BoarHead',R@T((6,0,196),(-6,14,0))))]
for s_,first in((-1,True),(1,False)):              # shows his muscles
    S=np.array([-1,s_*44,167.]); e=np.array([.12,s_*.97,.16]); h=np.array([.22,-s_*.30,.93]); e/=np.linalg.norm(e); h/=np.linalg.norm(h); E=S+36*e; mir=Matrix.Diagonal((1,-s_,1,1))
    put('BoarUpperArm',frame(S,-e,(0,0,1))@mir,first).hide_render=False; put('BoarForearm',frame(E,-h,(0,s_,0))@Matrix.Rotation(math.pi,4,'Z')@mir,first).hide_render=False
cam((300,-30,184),(0,1,174),42); paint(render('/tmp/a/pb.png'),(.20,.22,.12),'PortraitBoar')
