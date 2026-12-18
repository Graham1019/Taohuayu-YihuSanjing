"""The same local records feed Blender wireframes and the in-engine walk surfaces."""
from woodshop import V,X,Z,Stock,PIER,OAK,ELM

START='    // BEGIN QY coverage from quyuan.py'
END='    // END QY coverage from quyuan.py'


def f(value):
    t=f"{value:.6f}".rstrip('0').rstrip('.')
    if t in ('0','-0'):return '0'
    if '.' not in t:return t
    return t+'f'


class Cover:
    def __init__(self,asset,frame,level):
        self.asset=asset
        self.frame=frame
        self.level=level
        self.lines=[]
        self.samples={'wall':Stock(),'floor':Stock(),'roof':Stock()}

    def point(self,p):
        return self.frame+'('+f(p[0])+','+f(-p[1])+')'

    def xy(self,p):
        return V((p[0],p[1],0.))

    def wall(self,a,b,r,low,high):
        a,b=self.xy(a),self.xy(b)
        self.lines.append(f'h.wall({self.point(a)},{self.point(b)},{f(r)},{f(low+self.level)},{f(high+self.level)});')
        stock=self.samples['wall']
        if (a-b).length<.001:
            stock.pipe(a+Z*low,b+Z*high,r,OAK,count=8)
        else:
            mid=Z*((low+high)*.5)
            stock.beam(a+mid,b+mid,2*r,high-low,OAK)

    def rectangle(self,kind,c,w,d,height,slope=0.,axis=X):
        c=self.xy(c)
        s=self.frame
        frame=f'{s}.move({f(c.x)},{f(-c.y)})'
        if axis.x<0:frame=f'Frame({self.point(c)},-{s}.u)'
        tail=','+f(slope) if slope else ''
        self.lines.append(f'h.{kind}({frame},{f(w)},{f(d)},{f(height+self.level)}{tail});')
        rise=slope*w*.5
        ctr=c+Z*height
        a=axis*(w*.5)+Z*rise
        self.samples[kind].beam(ctr-a,ctr+a,d,.016,ELM if kind=='roof' else PIER)

    def floor(self,*args,**kwargs):self.rectangle('floor',*args,**kwargs)
    def roof(self,*args,**kwargs):self.rectangle('roof',*args,**kwargs)

    def finish(self):
        for key,stock in self.samples.items():
            if not stock.vertices:continue
            ob=stock.build({'wall':'碰撞 | Walls','floor':'步面 | Walk','roof':'遮雨 | Roof'}[key],None,self.asset.proxy)
            self.asset.mount(ob)
            ob.display_type='WIRE'
            ob.hide_render=True
            ob['wl_role']=key
            ob['source']='quyuan.py'
        return self.lines


def output(path,entries):
    lines=[START]
    for label,rows in entries:
        lines.append('    // '+label)
        lines.extend('    '+v for v in rows)
    lines.append(END)
    path.write_text('\n'.join(lines)+'\n',encoding='utf-8')
