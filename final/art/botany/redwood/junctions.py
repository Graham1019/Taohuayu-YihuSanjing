"""Transition from live bark to branch wood and the closing of a pruned stub.

The two branch sockets are concentric patches on the bole. Their outside edge
is made from existing stem vertices. Every ring of the shoulder, the hollow
and the cut face then uses the same edge as its neighbour. Only the living
shoot has a split seam, at the switch to the sweep's longitudinal UV.
"""
from math import atan2, sin, cos, pi, tau, floor
from atelier import V, Z, unit, orient, resample
from habit import stem_at, STEMS

def turn(a):
    return a%tau

def join(sheet,prior,after):
    """Zip two increasing (angle,vertex) loops, both starting at zero."""
    na,nb=len(prior),len(after)
    a=prior+[(tau,prior[0][1])]
    b=after+[(tau,after[0][1])]
    i=j=0
    while i<na or j<nb:
        x=a[i][0]+a[i+1][0] if i<na else 20.
        y=b[j][0]+b[j+1][0] if j<nb else 20.
        ab=a[i][1];ba=b[j][1]
        if abs(x-y)<.003:
            sheet.face(ab,a[i+1][1],b[j+1][1],ba)
            i+=1;j+=1
        elif x<y:
            sheet.face(ab,a[i+1][1],ba)
            i+=1
        else:
            sheet.face(ab,b[j+1][1],ba)
            j+=1

def live_axis(tree,line,radii):
    """Round the spring of the bough while retaining all later internodes."""
    origin=line[0]
    line[1]=origin+orient(1.874)*.337+Z*.043
    line[2]+=Z*.033
    tree.union=(line,radii)

def sweep(tree,count,first,delta):
    """Return the neck, where the two longitudinal bark directions meet."""
    points,sizes=tree.union
    lod=tree.lod
    # Put the first ring beyond the lower lip and follow the raised leader.
    control=[first]+points[1:]
    scale=[sizes[1]*1.164]+sizes[1:]
    line=resample(control,2 if lod<2 else 1)
    widths=resample(scale,2 if lod<2 else 1)
    sheet=tree.limbs
    side=Z.cross(orient(delta))
    arc=0.
    for i,(p,r) in enumerate(zip(line,widths)):
        before=max(i-1,0)
        after=min(i+1,len(line)-1)
        axis=unit(line[after]-line[before])
        side=unit(side-axis*side.dot(axis))
        up=axis.cross(side)
        arc+=(p-line[before]).length
        slope=(widths[before]-widths[after])/(line[after]-line[before]).length
        row=[]
        for j in range(count+1):
            a=tau*(j%count)/count
            base=side*cos(a)+up*sin(a)
            ripple=.039*sin(a*3.+arc*3.47)+.023*sin(a*5.-arc*1.86)+.016*cos(a*4.-2.72*arc)
            flare=max(0.,1.-arc/.185)
            rad=r*(1.+ripple+.081*flare*(max(0.,-sin(a))**2))
            n=unit(base+axis*(slope+flare*(.13-.102*sin(a))))
            color=tree.bark*(1.+1.32*ripple-.082*flare)
            row.append(sheet.v(p+base*rad,color,(arc,j*tau*widths[0]/count),
                               .5*(sizes[2]+sizes[3]),n))
            if i and j:sheet.face(old[j-1],old[j],row[j],row[j-1])
        if not i:rim=[(V(sheet.p[j]),V(sheet.normals[j])) for j in row[:-1]]
        old=row
    return rim

class Patch:
    def __init__(self,bole,frames,levels,angle,z,width,drop):
        self.sheet=bole
        self.frames=frames
        self.z=z
        self.angle=angle
        self.step=tau/(len(frames)-1)
        self.levels=levels
        self.core,self.radius=stem_at(z,STEMS['qy-dawn'])
        self.out=orient(angle)
        self.side=Z.cross(self.out)
        # These two unions are both away from the cylindrical seam. The
        # opening is two stem intervals high, with its middle row retained
        # on the two sides of the opening.
        k=min(range(len(levels)),key=lambda i:abs(z-levels[i]))
        a=floor((angle-width/self.radius)/self.step)
        b=1+floor((angle+width/self.radius)/self.step)
        assert 0<a<b<len(frames)-1 and 0<k<len(levels)-1
        grid={frames[j][i] for j in range(a,b+1) for i in range(k-1,k+2)}
        n=len(bole.faces)
        bole.faces=[f for f in bole.faces if not all(i in grid for i in f)]
        assert n-len(bole.faces)==2*(b-a)
        # Keep the perimeter untouched. Add rows immediately above and below
        # the collar, including the true fluting of the adjacent bark.
        border=[];inner=[]
        for j in range(a,b+1):
            x=2.*(j-a)/(b-a)-1.
            sampled=angle+width*x*.937/self.radius
            for sign in (-1,1):
                phase=turn(atan2(sign,x))
                border.append((phase,frames[j][k+sign]))
                inner.append((phase,self.skin(sampled,z+sign*drop)))
            if j==a or j==b:
                phase=0. if j==b else pi
                border.append((phase,frames[j][k]))
                inner.append((phase,self.skin(sampled,z)))
        self.prev=sorted(inner)
        join(bole,sorted(border),self.prev)

    def sample(self,a,h):
        j=int(a/self.step)
        k=next(i for i in range(1,len(self.levels)) if h<=self.levels[i])
        t=(h-self.levels[k-1])/(self.levels[k]-self.levels[k-1])
        x=a/self.step-j
        def value(values):
            def pair(m):
                f=self.frames[m]
                return V(values[f[k-1]]).lerp(V(values[f[k]]),t)
            return pair(j).lerp(pair(j+1),x)
        return value(self.sheet.p),value(self.sheet.uv),value(self.sheet.colors).xyz

    def skin(self,a,h):
        p,uv,color=self.sample(a,h)
        return self.sheet.v(p,color,uv,2.221)

    def layer(self,count,form):
        row=[]
        for j in range(count):
            a=tau*j/count
            p,uv,hue=form(a,j)
            idx=self.sheet.v(p,hue,uv,2.221)
            row.append((a,idx))
        join(self.sheet,self.prev,row)
        self.prev=row

    def rise(self,n,w,lo,hi,dz,lift,fold):
        # The lower lip extends farther vertically. The upper ridge turns
        # toward the opening at a tighter radius and catches less sky.
        def ring(a,j):
            t=sin(a)
            reach=1.+.058*cos(3.*a+.78)+.034*sin(2.*a-1.24)
            u=w*reach*cos(a)
            v=(lo if t<0 else hi)*t*reach+dz
            theta=self.angle+u/self.radius
            p,uv,paint=self.sample(theta,self.z+v)
            relief=lift+fold*(.54+.46*sin(2.*a-.036))+.0018*sin(5.*a+.36)
            p+=self.out*relief
            paint*=1.+.063*cos(3.*a+.3)-.132*max(t,0.)**4
            return p,uv,paint
        self.layer(n,ring)

    def living(self,tree):
        n=(10,8,5)[tree.lod]
        self.rise(n,.089,.153,.135,.023,.004,.005)
        if tree.lod<2:self.rise(n,.071,.097,.095,.036,.022,.008)
        # Hand over one exact loop to the sleeve along the bough.
        throat=self.core+self.out*(self.radius+.077)+Z*.041
        seam=sweep(tree,n,throat,self.angle)
        def surface(a,j):
            p,_=seam[j]
            _,uv,paint=self.sample(self.angle+.305*cos(a),self.z+.041+.046*sin(a))
            return p,uv,paint*.94
        self.layer(n,surface)
        return {i:seam[j][1] for j,(_,i) in enumerate(self.prev)}

    def scar(self,lod):
        """Asymmetric overgrowth and the depressed remnant of the old cut."""
        n=(16,11,7)[lod]
        self.rise(n,.083,.137,.106,-.004,.003,.003)
        if lod<2:self.rise(n,.067,.093,.074,-.002,.015,.008)
        self.rise(n,.052,.063,.056,-.005,.038,.009)
        face=self.core+self.out*(self.radius+.073)-Z*.008
        # A crescent of older growth has advanced farther from the upper
        # right. The opening lies slightly below and to one side of centre.
        def course(r,d,w,light,tone):
            def rim(a,j):
                u,v=cos(a),sin(a)
                bump=.052*sin(3.*a-1.12)+.032*cos(5.*a+.425)
                crescent=max(0.,.801*v+.593*u)
                lip=1.+bump-.16*crescent*w
                x=u*r*lip-.007*w
                y=v*r*lip*1.047-.006*w
                depth=d-.162*x-.116*y+.007*crescent+.003*sin(4.*a+.3)*r/.044
                pos=face+self.side*x+Z*y+self.out*depth
                theta=self.angle+x/self.radius
                _,uv,paint=self.sample(theta,pos.z)
                wood=paint.lerp(V((.487,.354,.229)),tone)
                color=wood*(light+.071*sin(3.*a-.41)+.04*cos(7.*a))
                return pos,uv,color
            self.layer(n,rim)
        course(.044,-.007,0.,.96,0.)
        if lod==0:course(.039,.003,.37,1.13,.17)
        course(.032,.002,.83,1.02,.28)
        course(.026,-.008,1.,.659,.46)
        if lod==0:course(.021,-.0065,1.,1.04,.91)
        _,uv,paint=self.sample(self.angle-.007/self.radius,face.z-.006)
        core=self.sheet.v(face-self.out*.011-self.side*.007-Z*.006,paint*.789,uv,2.221)
        for i,(_,j) in enumerate(self.prev):
            self.sheet.face(j,self.prev[(i+1)%n][1],core)

def stitch(tree,bole,frames,rows):
    levels=[r[2] for r in rows]
    scab=Patch(bole,frames,levels,2.416,2.592,.108,.184)
    scab.scar(tree.lod)
    branch=Patch(bole,frames,levels,1.816,4.96,.122,.201)
    return branch.living(tree)
