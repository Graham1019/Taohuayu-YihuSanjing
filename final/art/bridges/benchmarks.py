"""Profile the existing OpenGL bridge viewpoints, with ordinary visitors."""
from pathlib import Path
import sys,csv,argparse,json
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'tools/studio'))
from stress import capture

cases=[('causeway','sudi-arch',0,0,3),('crest','sudi-walk',2,0,0),
       ('distant','retake-O01',0,0,0),('downpour','sudi-walk',1,1,2),
       ('snow','duanqiao-arch',3,3,0),('lamp','retake-O07',1,0,1),
       ('three','retake-K1A1595',2,0,1)]


def metadata(root, runs):
    report=[]
    for row in runs:
        data=json.loads((root/row['run']/'run.json').read_text(encoding='utf-8'))
        info={k:data[k] for k in ('test','started','seconds','skip','sha256')}
        keys='renderer api seed quality shadow samples vsync_requested launch_view launch_season launch_weather launch_hour framebuffer gpu_queries query_bits'
        info.update({k:data['settings'][k] for k in keys.split()})
        report.append(info)
    with (root/'runs.csv').open('w',encoding='utf-8',newline='') as f:
        writer=csv.DictWriter(f,fieldnames=list(report[0]),lineterminator='\n')
        writer.writeheader()
        writer.writerows(report)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--exe',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--seconds',type=float,default=8.)
    p.add_argument('--only',nargs='+',choices=[s[0] for s in cases])
    p.add_argument('--quality',nargs='+',choices=['art','eco'],default=['art','eco'])
    args=p.parse_args()
    data=[]
    for case in cases:
        if args.only and case[0] not in args.only:continue
        for q in args.quality:
            data.append(capture(args.out,args.exe.resolve(),case,q,args.seconds,'projected','',(1920,1080)))
            with (args.out/'profiles.csv').open('w',newline='') as f:
                writer=csv.DictWriter(f,fieldnames=list(data[0]),lineterminator='\n')
                writer.writeheader()
                writer.writerows(data)
            metadata(args.out,data)


if __name__=='__main__':main()
