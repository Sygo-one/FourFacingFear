from salon import *; import props_out as P; from props_out import *; from salon_out import load; from mathutils import Matrix,Euler; from PIL import Image,ImageFilter
from mathutils import Vector; import math
from momosaw import P_COL
def sc():
    s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.samples=48; s.cycles.use_denoising=True; s.render.film_transparent=True; s.render.resolution_x=s.render.resolution_y=256; s.view_settings.view_transform='Standard'
    s.world=bpy.data.worlds.new('w'); s.world.use_nodes=True; [setattr(n.inputs[1],'default_value',.9) for n in s.world.node_tree.nodes if n.type=='BACKGROUND']; return s
R=dict(Sausage=(('ItemSausage',),(0,0,0),-35,20,1.16),Mouse=(('ItemMouse','ItemMouseKey'),(0,0,34),-38,18,1.18),Clock=(('ItemClock',),(0,0,52),-22,8,1.25),Fish=(('ItemBowl','ItemWater','ItemFish'),(0,0,38),-30,12,1.0))
for k,(ms,c,yaw,el,w) in R.items():
    clean(); s=sc()
    for m in ms:
        o=load(m); 
        for i,q in enumerate(o.data.materials):
            nm=q.name.split('.')[0]; cc,ro,me=COL[nm]; b=bpy.data.materials.new('x'); b.use_nodes=True; p=next(z for z in b.node_tree.nodes if z.type=='BSDF_PRINCIPLED'); p.inputs['Base Color'].default_value=(*[min(1,v*1.25) for v in cc],1); p.inputs['Roughness'].default_value=max(.25,ro); p.inputs['Metallic'].default_value=0; p.inputs['Alpha'].default_value={'Glass':.14,'Aqua':.2}.get(nm,1); o.data.materials[i]=b
        off={'ItemMouseKey':(-12,0,47),'ItemFish':(8,0,34)}.get(m,(0,0,0)); T=Matrix.Translation([a/100 for a in(off[0],-off[1],off[2])]); o.matrix_world=T@(Matrix.Rotation(math.radians(75),4,'Z') if m in('ItemFish','ItemMouseKey') else Matrix.Identity(4))@o.matrix_world
    a,e=math.radians(yaw),math.radians(el); D_=Vector((math.cos(a)*math.cos(e),math.sin(a)*math.cos(e),math.sin(e))); t=Vector(c)/100; cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); s.collection.objects.link(cam); cam.data.type='ORTHO'; cam.data.ortho_scale=w*1.12; cam.location=t+D_*6; cam.rotation_euler=(-D_).to_track_quat('-Z','Y').to_euler(); s.camera=cam
    l=bpy.data.objects.new('l',bpy.data.lights.new('l','SUN')); s.collection.objects.link(l); l.data.energy=3; l.rotation_euler=(-(D_+Vector((0,.6,.9)))).to_track_quat('-Z','Y').to_euler()
    s.render.filepath='/tmp/a/ic.png'; bpy.ops.render.render(write_still=True); im=Image.open('/tmp/a/ic.png').convert('RGBA').resize((222,222),Image.LANCZOS); b=Image.new('RGBA',(256,256),(0,0,0,0)); b.paste(im,(17,17)); al=b.getchannel('A').point(lambda v:min(255,int(v*2.2))); g=al.filter(ImageFilter.MaxFilter(11)).filter(ImageFilter.GaussianBlur(1)); o=Image.new('RGBA',(256,256),(22,14,12,0)); o.putalpha(g); o.alpha_composite(b); o.save(f'out/T_Find{k}.png')
