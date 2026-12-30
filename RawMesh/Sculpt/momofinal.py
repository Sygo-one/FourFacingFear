import bpy,sys; from r import *; from momo import O,D,U,V,SH; from mathutils import Matrix
from props_out import bmat; clean()
def imp(n):
    b=set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=f'out/SM_{n}.fbx'); return [o for o in bpy.data.objects if o not in b][0]
for n,p in(('MomoHead',(8,0,157)),('MomoBody',(0,0,0)),('MomoArms',SH)):
    o=imp(n); o.matrix_world=Matrix.Translation([a/100 for a in p])@o.matrix_world
    for i,m in enumerate(o.data.materials):
        if 'Hair' in m.name: o.data.materials[i]=mat('w',.5,(.75,.72,.66)); continue
        q=bpy.data.materials.new(n); q.use_nodes=True; t=q.node_tree; b=next(x for x in t.nodes if x.type=='BSDF_PRINCIPLED'); c=t.nodes.new('ShaderNodeTexImage'); c.image=bpy.data.images.load(f'/root/m/out/T_{n}_Color.png'); c.image.alpha_mode='CHANNEL_PACKED'; t.links.new(c.outputs[0],b.inputs['Base Color']); t.links.new(c.outputs[1],b.inputs['Roughness'])
        k=t.nodes.new('ShaderNodeTexImage'); k.image=bpy.data.images.load(f'/root/m/out/T_{n}_Normal.png'); k.image.colorspace_settings.name='Non-Color'; s=t.nodes.new('ShaderNodeSeparateColor'); iv=t.nodes.new('ShaderNodeInvert'); cb=t.nodes.new('ShaderNodeCombineColor'); t.links.new(k.outputs[0],s.inputs[0]); t.links.new(s.outputs[1],iv.inputs[1]); t.links.new(s.outputs[0],cb.inputs[0]); t.links.new(iv.outputs[0],cb.inputs[1]); t.links.new(s.outputs[2],cb.inputs[2]); m2=t.nodes.new('ShaderNodeNormalMap'); t.links.new(cb.outputs[0],m2.inputs[1]); t.links.new(m2.outputs[0],b.inputs['Normal']); o.data.materials[i]=q
o=imp('Chainsaw'); p=(np.array(SH)+O)/100
for i,m in enumerate(o.data.materials): o.data.materials[i]=bmat(m.name.split('.')[0]+'_') if False else m
from momosaw import P_COL
for i,m in enumerate(o.data.materials): c,ro,me=P_COL[m.name.split('.')[0]]; q=mat('s'+m.name,ro,c); next(x for x in q.node_tree.nodes if x.type=='BSDF_PRINCIPLED').inputs['Metallic'].default_value=me; o.data.materials[i]=q
R=Matrix([[D[0],V[0],U[0],p[0]],[D[1],V[1],U[1],p[1]],[D[2],V[2],U[2],p[2]],[0,0,0,1]]); o.matrix_world=R@o.matrix_world
import math
if 'lunge' in sys.argv:
    S=Matrix.Translation(Vector(SH)/100); A=S@Matrix.Rotation(math.radians(-42),4,'Y')@S.inverted()
    for o in bpy.data.objects:
        if 'Arms' in o.name or 'Chainsaw' in o.name: o.matrix_world=A@o.matrix_world
    shot('/tmp/a/momo_lunge.png',(.18+.72,0,1.58),(0,0,1.58),(1280,720),18,16,48,.02,(.05,-.30,-.12))
else:
    obj('floor',[(-400,-400,0),(400,-400,0),(400,400,0),(-400,400,0)],[(0,1,2,3)],mat('fl',.9,(.08,.07,.065)))
    shot('/tmp/a/momo_full.png',(3.4,-.9,1.35),(0,0.05,.98),(900,1100),50,420,64,.05,(.3,-.9,.5)); shot('/tmp/a/momo_face.png',(1.75,-.25,1.62),(.05,0,1.56),(900,900),50,75,64,.05,(.3,-.5,.3))
