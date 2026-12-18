"""Fallen bloom, maple and lanceolate blade, laid out in metres.
The renderer takes out the three tray offsets and instantiates on tree-seeded trajectories.
"""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from workbench import *

def shape(k,rich,stock):
    skin=coat(('薄瓣','红枫','落叶')[k],(0xfff8fd,0xfbeccc,0xfff7db)[k],22,k,.86)
    rib=coat('纤维 '+str(k),(0xffdbc1,0xecaa78,0xf7e7ac)[k],22,10+k,.65)
    stem=coat('柄 '+str(k),0xaf8d5a,22,20+k,.6)
    unit=(.052,.112,.112)[k]
    # Petals open from the short basal neck, cup and turn up to a notched tip.
    def P(t,a):
        if k==0:
            w=.392*(sin(pi*t)**.76)*(.45+1.08*t)
            x=-.412+.896*t-.081*exp(-a*a*17)*t**18
            z=-.038+.098*a*a*sin(pi*t)**.65+.081*t+.043*a*t+.018*sin((3*a+2*t)*pi)*t*t
        else:
            w=.188*(sin(pi*t)**.78)*(.947+.151*cos(1.4*pi*t))
            x=-.374+.899*t
            z=-.036+.044*t+.066*t**5+(.050*a*a+.071*a*(t-.36))*sin(pi*t)**.711
        return V((x,a*w+.038*sin(pi*t)*(t-.39),z))*unit
    if k!=1:
        # Thin sheets with an actual fold across the midrib. Taper to a
        # finite edge instead of zero-area faces in the last triangle fan.
        n=16 if rich else 8
        sides=6 if rich else 2
        grid=[];uv=[]
        for i in range(n+1):
            t=.002+.995*i/n
            row=[P(t,-1+2*j/sides) for j in range(sides+1)]
            grid.append(row)
            uv.append([(q.x/unit+.5,q.y/unit+.5) for q in row])
        stock.patch(grid,skin,soft=True,flip=True,uv=uv)
        for i,q in enumerate(stock.vertices):
            t=q.x/unit+.5
            c=.81+.14*t+.07*cos(36*q.y/unit)*sin(16*t)
            stock.tints[i]=(c,c,.99*c)
        if k==2:
            stock.twig([unit*V((-.552,.021,-.025)),P(.004,0),P(.237,0)],
                       [unit*q for q in [.0085,.008,.004]],stem,count=5 if rich else 3)
        if rich:
            stock.twig([P(t,0)+unit*.002*Z for t in [.008,.23,.5,.74,.947]],
                       [unit*q for q in [.008,.006,.005,.0032,.0014]],rib,count=4)
    else:
        # Seven distinct lobes. Each lobe has its own midrib and its own
        # sloped, asymmetrical teeth. All facets meet at the same sinus.
        def M(x,y):
            return V((x,y,-.034+.19*(x+.25)**2+.185*y*y+.087*x*y+.018*sin(y*22)*sin((x+.25)*4)))*unit
        base=M(-.236,0)
        outline=[]
        for i,(angle,radius) in enumerate([(-1.97,.251),(-1.32,.453),(-.651,.622),(.014,.764),
                                           (.681,.632),(1.361,.441),(1.98,.286)]):
            direction=V((cos(angle),sin(angle),0));normal=Z.cross(direction)
            def local(d,y):
                p=direction*d*radius+normal*y*radius
                return M(-.236+p.x,p.y)
            cuts=[(-.34,.36),(-.231,.67),(-.122,.747),(0.,1.),(.129,.71),(.243,.677),(.333,.395)]
            if not rich:cuts=cuts[::3]
            for a,t in cuts:
                outline.append(local(t*cos(a),t*sin(a)))
            if rich:stock.twig([local(t,0)+Z*.00022 for t in [0,.31,.683,.912]],
                [unit*q for q in [.0057,.005,.003,.001]],rib,count=4)
        outline=[M(-.301,-.038)]+outline+[M(-.301,.038)]
        # Fill the small basal cleft using the petiole.
        ring=stock.ring(outline)
        middle=stock.ring([base])[0]
        for u,v in zip(ring,ring[1:]+ring[:1]):
            order=(middle,u,v)
            stock.face(order,[(stock.vertices[i].x/unit+.5,stock.vertices[i].y/unit+.5) for i in order],skin,True)
            c=.86+.121*sin(u*2.7)
            stock.tints[u]=(.9+.085*cos(u*3.7),c,.818)
        stock.twig([M(-.526,.058),M(-.362,.01),base],unit*.009,stem,count=5 if rich else 3)
def main(out):
    new_file('风中 · 离枝')
    for k,name in enumerate(('小桃','鸡爪槭','长叶')):
        col=group('0%d · '%(k+1)+name)
        parent=datum('实物尺寸 · '+name,col,((k-1)*.134,0,0),.016)
        parent['axis_m']=(-.134,0.,.134)[k]
        for lod in range(2):
            stock=Clay()
            shape(k,not lod,stock)
            obj=stock.make(name+(' 阴脉' if not lod else ' 林外'),f'lakeside/spin-{k}-{lod}',col,parent=parent,angle=74)
            hide_proxies(obj,lod)
    save_file(out/'FirstWind.blend',(.05,-.27,.525),(.012,0.,0.),45.)
if __name__=='__main__':main(workspace())
