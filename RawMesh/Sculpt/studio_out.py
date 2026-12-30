from studio import *; import props_out as P
from props_out import *; from manor_out import quad,export
P.TEX.update(Brick='Brick',Concrete='Concrete',Wallpaper='Wallpaper')
if __name__=='__main__':
    clean()
    for n,f in STU.items(): o=build(n,f()); export(n,o); print('OUT',n,len(o.data.polygons),[m.name for m in o.data.materials],[round(x*100) for x in o.dimensions])
    export('StudioCanvas',quad('StudioCanvas',636,284,(0,0,1,1),'Backdrop')); export('StudioPhoto',quad('StudioPhoto',90,60,(0,0,1,1),'Photo'))
    bpy.ops.wm.save_as_mainfile(filepath='/root/m/studio.blend')
