"""Reproject narrow, recurved facets on their own turning planes."""
def corners(stock,first=0):
    cursor=len(stock.uv)
    for face in reversed(stock.polygons):
        if face[0]<first:break
        cursor-=2*len(face)
        if len(face)!=4:continue
        a,b,c,d=[stock.vertices[i] for i in face]
        normal=((c-a).cross(d-b)).normalized()
        s=((b-a)+(c-d)).normalized()
        t=normal.cross(s).normalized()
        u0,v0=stock.uv[cursor:cursor+2]
        for k,p in enumerate((a,b,c,d)):
            stock.uv[cursor+2*k]=u0+(p-a).dot(s)
            stock.uv[cursor+2*k+1]=v0+(p-a).dot(t)
