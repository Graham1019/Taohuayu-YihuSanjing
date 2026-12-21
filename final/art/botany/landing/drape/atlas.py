"""Copy the procedural willow atlas from the existing botanical master."""
import bpy,sys
from pathlib import Path
import numpy as np

def extract(dest):
    images=[x for x in bpy.data.images if tuple(x.size)==(1024,1024) and x.packed_files]
    if len(images)!=1:raise ValueError('Expected the single packed atlas from Grove.blend')
    atlas=images[0]
    if not atlas.colorspace_settings.is_data:raise ValueError('Expected a data texture')
    buf=np.empty(1024*1024*4,dtype='f')
    atlas.pixels.foreach_get(buf)
    if dest.exists():raise FileExistsError(dest)
    np.rint(np.clip(buf,0.,1.)*255.).astype('uint8').tofile(dest)
    print('Atlas',atlas.name,atlas.alpha_mode,atlas.colorspace_settings.name)
    for o in bpy.data.objects:
        if o.get('wl_asset')=='botany/salix-0':
            print('Source',o.name,len(o.data.vertices),len(o.data.polygons),o.dimensions[:])
if __name__=='__main__':extract(Path(sys.argv[-1]))
