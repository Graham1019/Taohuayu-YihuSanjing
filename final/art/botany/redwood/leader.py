"""Asymmetric extension of short laterals near the north-bank leader."""
from atelier import Z, V, unit
import internodes

# Lateral key, sidewards and upwards components of the new direction,
# extension in local metres. Keep the same attachment at every resolution.
# A higher fork reaches towards open sky. Its partner supports older growth
# at a lower angle, leaving a narrow window within the outer silhouette.
EXTENSIONS={
    # Below the final bud
    398823:(-.165,-.09,.032),398677:(.42,-.31,.047),
    390495:(.44,-.31,.061),
    390722:(.31,-.19,.043),390576:(.17,.56,.069),
    # Upper shoulder
    380801:(.52,-.39,.078),380655:(-.27,.17,.042),
    381028:(-.16,-.48,.078),380882:(-.24,.76,.095),
    382167:(-.26,.47,.054),382394:(.43,-.67,.075),
    # Left-hand bough
    371790:(-.162,.142,.047),371644:(-.205,-.162,.051),
    372017:(.58,-.31,.096),371871:(.386,-.031,.075),
    # The next pair starts from two neighbouring branches
    355134:(.26,.45,.077),354988:(-.238,-.36,.067),
    363462:(.77,.03,.086),363316:(-.48,-.275,.062),
    363689:(.53,.49,.085),
}

def extend(seed,ray,span):
    side,up,reach=EXTENSIONS[seed]
    return unit(ray+unit(Z.cross(ray))*side+Z*up),span+reach

# Wind and autumn shedding expose the last two short shoots. Keep the
# wood against the existing central fold all the way to the first pinna.
OUTER={389865:(.632,.00047),383355:(.76,.00061)}

def tip(tree):
    """A narrow extension above the final whorl. Local prototype metres."""
    base,_=tree.stem(17.646)
    first=base+V((.004,-.003,.032))
    last=base+V((-.009,.003,.078))
    final=last+V((.004,.011,.031))
    internodes.sweep(tree.twig,[base,first,last,final],
                     [unit(Z+V((.1,-.054,0.))),Z,unit(Z+V((-.07,.22,0.))),
                      unit(Z+V((.144,.331,0.)))],[.00204,.00183,.0012,.00051],
                     (2,3,2) if tree.lod==0 else (1,2,1),
                     (5,3,2)[tree.lod],tree.bark*V((1.117,1.039,.892)))
    if tree.lod<2:
        internodes.renewal(tree,first,Z,(.063,.037,.023),.009,.523,2)
        internodes.renewal(tree,last,Z,(-.043,-.009,.029),.004,.704,1)

def bare(tree,seed,root,collar):
    reach,end=OUTER[seed]
    p=root.lerp(collar,.382*reach)
    q=root.lerp(collar,.714*reach)
    d=unit(collar-root)
    tree.twig.strand([root,p,q,root.lerp(collar,reach)],
                     [.00218,.00161,.00106,end],3 if not tree.lod else 2,
                     tree.bark*.954)
    bud=unit(d.cross(Z)+Z*.478+d*.518)*.013
    tree.twig.strand([p,p+bud*.56+Z*.0015,p+bud],[.001,.00113,.00038],2,tree.bark)
