"""Serial, repeated full executions with exact correctness and raw evidence."""
import argparse,json,statistics,math,csv,random
from pathlib import Path
from .run import run_case

def summarize(root):
    groups={}
    for p in Path(root).glob('*/result.json'):
        r=json.loads(p.read_text());c=r['config'];key=(c['mode'],c['backend'],c['case'],c['nominal_size'])
        groups.setdefault(key,[]).append(r)
    rows=[]
    for key,records in sorted(groups.items()):
        values=[r['core_seconds'] for r in records];mean=statistics.mean(values);sd=statistics.stdev(values) if len(values)>1 else 0
        # Student-t rather than an invented normal interval for small samples.
        critical={2:12.706,3:4.303,4:3.182,5:2.776,6:2.571,7:2.447,8:2.365,9:2.306,10:2.262}.get(len(values),1.96)
        half=critical*sd/math.sqrt(len(values)) if len(values)>1 else None
        rows.append(dict(zip(['mode','backend','case','nominal_size'],key),runs=len(values),mean_seconds=mean,sd_seconds=sd,median_seconds=statistics.median(values),ci95_halfwidth_seconds=half,mean_sent_bytes=statistics.mean(r['sent_bytes'] for r in records),all_correct=all(r['correct'] for r in records),false_positives=sum(r['false_positives'] for r in records),false_negatives=sum(r['false_negatives'] for r in records)))
    if rows:
        with open(Path(root)/'summary.csv','w',newline='') as f:
            w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
    (Path(root)/'summary.json').write_text(json.dumps(rows,indent=2)+'\n')
    return rows

def main():
    p=argparse.ArgumentParser();p.add_argument('--output',required=True);p.add_argument('--repetitions',type=int,default=5);p.add_argument('--sizes',type=int,nargs='+',default=[4096,16384,65536,262144]);p.add_argument('--backend',choices=['literal','bucketed'],default='bucketed');p.add_argument('--correctness-only',action='store_true');p.add_argument('--skip-boundaries',action='store_true');p.add_argument('--skip-extra',action='store_true');p.add_argument('--threads',type=int,default=4);p.add_argument('--timeout',type=int,default=1800)
    a=p.parse_args();root=Path(a.output);root.mkdir(parents=True,exist_ok=True)
    cases=['disjoint','identical','difference_full','partial','low_overlap','high_overlap','unequal','nested','empty_A','empty_C']
    jobs=[] if a.skip_boundaries else [(case,64,rep,mode) for case in cases for rep in range(2) for mode in ['intersection','difference']]
    if not a.correctness_only:
        jobs += [('partial',n,rep,mode) for n in a.sizes for rep in range(a.repetitions) for mode in ['intersection','difference']]
        if not a.skip_extra:jobs += [(case,16384,rep,mode) for case in ['low_overlap','high_overlap','unequal','nested'] for rep in range(3) for mode in ['intersection','difference']]
    random.Random(20261214).shuffle(jobs)
    failures=[]
    for case,n,rep,mode in jobs:
        dest=root/f'{a.backend}_{case}_{n}_{rep}_{mode}'
        if (dest/'result.json').exists():continue
        try:run_case(dest,case,n,20261214+rep,mode,a.threads,timeout=a.timeout,backend=a.backend)
        except Exception as e:failures.append({'case':str(dest.name),'error':str(e)});print(json.dumps(failures[-1]),flush=True)
        summarize(root)
    (root/'failures.json').write_text(json.dumps(failures,indent=2)+'\n')
    if failures:raise SystemExit(1)
if __name__=='__main__':main()
