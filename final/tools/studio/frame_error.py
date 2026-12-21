"""Measure differences in same-camera GL frames. Use alongside visual review.

The input is sRGB from the actual program, unedited 8-bit RGB. We report
pixels on which ANY channel changed and the distribution of max(|dR|,|dG|,|dB|).
Pixel equality by itself does not validate an asset or a reference pose.
"""
from pathlib import Path
import argparse
import numpy as np
from PIL import Image
from pair import audit,save

def difference(left,right):
    with Image.open(left) as im:
        a=np.asarray(im.convert("RGB"),dtype=np.int16)
    with Image.open(right) as im:
        b=np.asarray(im.convert("RGB"),dtype=np.int16)
    if a.shape!=b.shape:raise ValueError(f'{left.name} image dimensions differ')
    err=np.abs(a-b)
    high=err.max(axis=2)
    y,x=np.unravel_index(high.argmax(),high.shape)
    h=np.bincount(high.ravel(),minlength=256).cumsum()
    return dict(pixels=high.size,modified=high.size-h[0],above2=high.size-h[2],
                above8=high.size-h[8],above32=high.size-h[32],
                rmse=round(float(np.sqrt(np.square(err,dtype=np.float64).mean())),6),
                mae=round(float(err.mean()),6),p99=int(np.searchsorted(h,.99*high.size)),
                p999=int(np.searchsorted(h,.999*high.size)),maximum=int(high[y,x]),peak_x=x,peak_y=y)

def compare(before,after,out):
    records=audit(before,after,contents=True)
    for r in records:
        name=r['frame']+'.png'
        r.update(difference(before/name,after/name))
    out.parent.mkdir(exist_ok=True,parents=True)
    save(out,records)
    count=lambda key:sum(int(row[key]) for row in records)
    print(len(records),'registered pairs, altered pixels',count('modified'),'/',count('pixels'),
          'above eight',count('above8'),'maximum per-frame RMSE',max(r['rmse'] for r in records))
    for row in sorted(records,key=lambda r:-r['rmse'])[:4]:
        print(row['frame'],*[row[k] for k in ('rmse','mae','p99','p999','maximum','above32')])
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    for arg in ('before','after','out'):ap.add_argument(arg,type=Path)
    p=ap.parse_args()
    compare(p.before,p.after,p.out)
