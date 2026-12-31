import sys; from attic import *; import props_out as P; from props_out import *; from manor_out import export; import mathutils
P.TEX.update(Brick='Brick',Concrete='Concrete',Wallpaper='Wallpaper')
def cam(loc,tgt,fov,path,res=(1280,720),smp=20):
    s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.samples=smp; s.cycles.use_denoising=True; s.render.resolution_x,s.render.resolution_y=res; c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); s.collection.objects.link(c); c.data.angle=math.radians(fov); u=lambda a: mathutils.Vector((a[0]/100,-a[1]/100,a[2]/100)); c.location=u(loc); c.rotation_euler=(u(tgt)-c.location).to_track_quat('-Z','Y').to_euler(); s.camera=c; s.render.filepath=path; s.view_settings.view_transform='AgX'; bpy.ops.render.render(write_still=True)
def pl(p,e,c=(1,.7,.4),r=.1): l=bpy.data.objects.new('L',bpy.data.lights.new('L','POINT')); l.data.energy=e; l.data.color=c; l.data.shadow_soft_size=r; l.location=(p[0]/100,-p[1]/100,p[2]/100); bpy.context.collection.objects.link(l)
if __name__=='__main__':
    clean()
    if 'x' in sys.argv:
        for n,f in ATT.items(): o=build(n,f()); export(n,o); print('OUT',n,len(o.data.polygons),[m.name for m in o.data.materials],[round(x*100) for x in o.dimensions])
    else:
        g=M(); g.merge(attic()); g.merge(panel(),(850,0,334)); g.merge(apiano(),(330,0,334)); build('a',g); pl((200,0,570),60); pl((580,0,570),60); pl((330,40,500),15); cam((95,-60,498),(560,20,440),88,'/tmp/a/at1.png')
        for o in list(bpy.data.objects): bpy.data.objects.remove(o)
        g=M(); g.merge(den_room()); g.merge(props.boartable(),(760,0,0)); g.merge(hole(),(850,0,334)); g.merge(rope(),(806,58,470)); g.merge(apiano(),(846,0,0)); g.merge(openhatch(),(300,100,0)); build('b',g); pl((330,-230,212),50); pl((740,0,212),60); pl((430,300,212),50); cam((420,-40,160),(846,20,170),80,'/tmp/a/at2.png')
