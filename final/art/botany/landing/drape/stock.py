"""Read the existing 16 limbs and all 144 terminal groups from arbor.Tree."""
from arbor import Tree, xyz

class Stock(Tree):
    def __init__(self):
        super().__init__('salix',0)
        self.boughs=[]
        self.willow()
        assert len(self.boughs)==16
        assert all(len(group)==9 and all(len(fan[2])==6 for fan in group)for _,group in self.boughs)
    def trunk(self,line,thick,seed):
        self.shaft=[xyz(*p) for p in line]
        self.base=(line,thick,seed)
    def member(self,line,radius,end,order=1):
        if order==1:
            self.boughs.append(((line,radius,end),[]))
        else:
            self.boughs[-1][1].append((line,[],[],[]))
    def cluster(self,tile,profile,start,axis,width,up,tone,part,aspect):
        entry=self.boughs[-1][1][-1]
        entry[1 if tile==1 else 2].append((tile,start,axis,width,up,tone,part,aspect))
    def simple_leaves(self,start,axis,width,leaf_color,seed):
        self.boughs[-1][1][-1][3].append((width,leaf_color,seed))
