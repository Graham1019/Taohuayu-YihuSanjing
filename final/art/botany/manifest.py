"""Read-only check for name collisions or stale files before and after an export."""
from hashlib import sha256
from pathlib import Path
from argparse import ArgumentParser
from collections import Counter,defaultdict
import json
from functools import lru_cache

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]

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
        for key in pending:
            if key in published and key not in old:
                raise ValueError('Key '+key+' belongs to '+published[key]['source'])
        if old and old!=set(pending):
            raise ValueError('Unexpected key changes '+str(old.symmetric_difference(pending.keys())))
        return
    counts=Counter()
    groups=defaultdict(set)
    for key,data in published.items():
        blend=HERE/data['source']
        if digest(blend)!=data['source_sha256']:
            raise ValueError('Wrong source hash for '+key)
        target=ROOT/'assets/studio/botany'/(key+'.wlm')
        if digest(target)!=data['sha256']:
            raise ValueError('Wrong binary hash for '+key)
        counts[blend.name]+=1
        k,index=key.rsplit('-',1)
        groups[(blend.name,k)].add(int(index))
    if set(p.name for p in HERE.glob('*.blend'))!=set(counts):
        raise ValueError('Missing master')
    if set(p.stem for p in (ROOT/'assets/studio/botany').glob('*.wlm'))!=set(published):
        raise ValueError('Unexpected runtime assets')
    for pair,levels in groups.items():
        if levels!=set(range(5)):raise ValueError(f'Missing LOD {pair} {levels}')
    print(len(groups),'profiles',sum(counts.values()),'LODs',dict(counts))

if __name__=='__main__':
    cli=ArgumentParser(description=__doc__)
    cli.add_argument('--candidate',type=Path)
    cli.add_argument('--name')
    args=cli.parse_args()
    if bool(args.candidate)!=bool(args.name):
        cli.error('Supply both --name and --candidate or neither')
    verify(args.candidate,args.name)
