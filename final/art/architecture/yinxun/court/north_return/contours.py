"""Validate exposed caps, deliberate sheet edges and buried firing returns."""
import numpy as np
if __package__:
    from .sections import M, ROLL, PAN, PLATE, FACE, BEAD, FRAME, group, ring, require, extents
else:
    from sections import M, ROLL, PAN, PLATE, FACE, BEAD, FRAME, group, ring, require, extents


def boundary(q, loop_counts, tag):
    """Weld by position. A sheet is allowed exactly one external contour."""
    vertices, lookup = np.unique(q[:, :, :3].reshape(-1, 3), axis=0, return_inverse=True)
    faces = lookup.reshape(-1, 3)
    edges = np.vstack([faces[:, [0, 1]], faces[:, [1, 2]], faces[:, [2, 0]]])
    index, count = np.unique(np.sort(edges, axis=1), axis=0, return_counts=True)
    require(count.max() <= 2 and np.all(index[:, 0] != index[:, 1]), tag+' nonmanifold edge')
    require(len(np.unique(edges, axis=0)) == len(edges), tag+' inconsistent winding')
    require(len(vertices) - len(index) + len(faces) == 2-len(loop_counts), tag+' sheet Euler')
    mask = count == 1
    ends = index[mask]
    # Each boundary is a chain with no branches. Confirm connectivity
    # separately, so a stray closed body cannot mask a puncture.
    graph = [[] for p in vertices]
    for a,b in index:
        graph[a].append(b)
        graph[b].append(a)
    seen = {0}
    stack = [0]
    while stack:
        for v in graph[stack.pop()]:
            if v not in seen:
                seen.add(v)
                stack.append(v)
    require(len(seen) == len(vertices), tag+' split surface')
    contours = {}
    for a,b in ends:
        contours.setdefault(a, []).append(b)
        contours.setdefault(b, []).append(a)
    require(all(len(neighbours)==2 for neighbours in contours.values()), tag+' broken perimeter')
    groups = []
    while contours:
        u = next(iter(contours))
        ids = []
        while u in contours:
            ids.append(u)
            a,b = contours.pop(u)
            u = a if a in contours else b
        groups.append(vertices[ids])
    require(sorted(map(len, groups)) == sorted(loop_counts), tag+' stray hole')
    return groups


def roof(q, heights):
    """Test the assembled surface of each layer at the actual authored edges."""
    seats = q[M][q[M][:,0,11] == 7]
    depths, tip_depths = [], []
    members = 0
    rim_counts = {}
    for i in range(-19,20):
        datum, _, n = ring(seats,i,4)
        base = (group(seats,i)[:,:,:3]-datum) @ FRAME
        back, = boundary(base,[n],'Back '+str(i))
        require(np.allclose(back[:,2],-.069,atol=2e-6), 'Unexpected front opening')
        face = (group(q[FACE],i)[:,:,:3]-datum) @ FRAME
        steps = (len(face)-368)//12
        rim_counts[steps] = rim_counts.get(steps,0)+1
        contour = boundary(face[:12*steps],[steps,steps],'Lip '+str(i))
        for j,leaf in enumerate(face[12*steps:-80].reshape(8,36,3,3)):
            contour += boundary(leaf,[12],'Petal '+str((i,j)))
        contour += boundary(face[-80:],[16],'Hub '+str(i))
        # All boundary vertices and edge midpoints of the rim, each
        # petal and the boss must be behind the actual backing surface.
        for loop in contour:
            probe = np.vstack([loop, (loop+np.roll(loop,1,axis=0))*.5])
            depths.extend(heights(base,probe[:,:2])-probe[:,2])
        members += 11
        for code,width in [(ROLL,(20 if i>=12 else 16 if i>=5 else 12)),
                           (PAN,4)]:
            if code==PAN and i==19:continue
            plate = group(q[code],i if code==ROLL else i+.5)
            count = len(plate)//(2*width)
            require(len(plate)==2*width*count,'Incomplete lap')
            boundary(plate,[2*(count+width)],code+' '+str(i))
            members += 1
        if i==19:continue
        ground = group(q[PLATE],i+.5)
        boundary(ground,[],'Drip '+str(i))
        bead, = boundary(group(q[BEAD],i+.5),[56],'Bead '+str(i))
        tip_depths.extend(heights(ground[:,:,[0,2,1]],bead[:,[0,2]])-bead[:,1])
        members += 2
    require(min(depths)>.00005 and min(tip_depths)>.0003,'Exposed mould edge')
    return dict(members=members,closed_drips=38,open_backs=39,
                continuous_rolls=39,continuous_pans=38,steps=rim_counts,
                stamp_probes=len(depths),stamp_cover=extents(depths),
                bead_probes=len(tip_depths),bead_cover=extents(tip_depths))
