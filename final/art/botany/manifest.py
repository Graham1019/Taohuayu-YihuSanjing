"""Read-only check for name collisions or stale files before and after an export."""
from hashlib import sha256
from pathlib import Path
from argparse import ArgumentParser
from collections import Counter,defaultdict
import json
from functools import lru_cache

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]

# Replacement ranges are local to each master. The shoreline crown and
# the overhanging branch deliberately have different third reductions.
def series(prefix,count):
    return {prefix+'-'+str(i) for i in range(count)}

special={
    'LandingBed.blend': {'qy-bed':series('qy-bed',3)},
    'LeeBed.blend': {'qy-lip':series('qy-lip',3)},
    'QuyuanVerge.blend': {k:series(k,3) for k in ('qy-reed-soil','qy-flare-soil')},
    'WestVerge.blend': {k:series(k,3) for k in ('qy-arch-soil','qy-ridge-soil','qy-hollow-soil','qy-brink-soil')},
    'QuyuanDawn.blend': {'qy-dawn':series('qy-dawn',5),'qy-dawn-tips':series('qy-dawn-tips',4)},
    'Underbranches.blend': {k:{k+s for s in ('','-1','-2','-tip-3')} for k in ('qy-honey','qy-laurel')},
    'Waning.blend': {'qy-honey':{'qy-honey-3'}},
}

def check_profiles(sources):
    total=0
    for name,keys in sources.items():
        if name in special:
            expected=special[name]
        else:
            expected={stem:series(stem,5) for stem in {k.rsplit('-',1)[0] for k in keys}}
        diff=keys.symmetric_difference(set().union(*expected.values()))
        if diff:raise ValueError(f'Unexpected LOD inventory in {name}: {sorted(diff)}')
        total+=len(expected)
    return total

@lru_cache(maxsize=None)
def digest(path):
    return sha256(path.read_bytes()).hexdigest()

def entries(folder):
    ids=set()
    for src in sorted(folder.glob('*.json')):
        data=json.loads(src.read_text())
        if data['id']!='botany/'+src.stem or src.stem in ids:
            raise ValueError('Invalid asset ID in '+str(src))
        ids.add(src.stem)
        yield src.stem,data
    if not ids:
        raise ValueError('No registrations in '+str(folder))

def verify(candidates=None,source=None):
    published=dict(entries(ROOT/'art/audit/botany'))
    if candidates:
        pending=dict(entries(candidates))
        old={key for key,entry in published.items() if entry['source']==source}
        for key,entry in pending.items():
            if entry['source']!=source:
                raise ValueError('Mismatched candidate master for '+key)
            if key in published and key not in old:
                raise ValueError('Key '+key+' belongs to '+published[key]['source'])
        if old and old!=set(pending):
            raise ValueError('Unexpected key changes '+str(old.symmetric_difference(pending.keys())))
        return
    counts=Counter()
    groups=defaultdict(set)
    masters={}
    for path in HERE.rglob('*.blend'):
        if path.name in masters:raise ValueError('Ambiguous master '+path.name)
        masters[path.name]=path
    for key,data in published.items():
        blend=masters.get(data['source'])
        if blend is None:raise ValueError('Missing master for '+key)
        if digest(blend)!=data['source_sha256']:
            raise ValueError('Wrong source hash for '+key)
        target=ROOT/'assets/studio/botany'/(key+'.wlm')
        if digest(target)!=data['sha256']:
            raise ValueError('Wrong binary hash for '+key)
        counts[blend.name]+=1
        groups[blend.name].add(key)
    if set(masters)!=set(counts):
        raise ValueError('Missing master')
    if set(p.stem for p in (ROOT/'assets/studio/botany').glob('*.wlm'))!=set(published):
        raise ValueError('Unexpected runtime assets')
    print(check_profiles(groups),'profiles',sum(counts.values()),'LODs',dict(counts))

if __name__=='__main__':
    cli=ArgumentParser(description=__doc__)
    cli.add_argument('--candidate',type=Path)
    cli.add_argument('--name')
    args=cli.parse_args()
    if bool(args.candidate)!=bool(args.name):
        cli.error('Supply both --name and --candidate or neither')
    verify(args.candidate,args.name)
