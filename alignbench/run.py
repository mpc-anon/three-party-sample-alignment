"""Run 3 genuine native crypto processes, then independently verify the output.

All parties are benchmark processes on one machine. Local TCP is unauthenticated;
authenticated confidential pairwise channels are an assumed deployment service.
The harness may read all generated sets; no role receives another role's file.
"""
import argparse,hashlib,json,os,platform,subprocess,time,socket
from pathlib import Path
from .datasets import configuration,generate,oracle

def fingerprint(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def free_ports():
    # Port checks only; retries are bounded in native role connection setup.
    for base in range(31000,62000,3):
        socks=[]
        try:
            for p in range(base,base+3):
                s=socket.socket();socks.append(s);s.bind(('127.0.0.1',p))
            return base
        except OSError:pass
        finally:
            for s in socks:s.close()
    raise RuntimeError('No consecutive ports')

def run_case(out,kind,n,seed,mode,threads=4,cap=262144,timeout=600,backend='bucketed'):
    out=Path(out);out.mkdir(parents=True,exist_ok=False)
    binary=os.environ.get('ALIGN_BINARY','/opt/align-build/align_native')
    counts=configuration(kind,n);sets=generate(counts,seed)
    sizes=[len(sets[k]) for k in 'ABC']
    for i,k in enumerate('ABC',1):(out/f'P{i}.txt').write_text(''.join(x+'\n' for x in sets[k]))
    expected=oracle(sets,mode)
    config={'mode':mode,'backend':backend,'case':kind,'nominal_size':n,'sizes':sizes,'venn_counts':counts,'dataset_seed':seed,
            'computational_security_bits':128,'field_bits':128,'okvs_ssp':40,'opprf_internal_ssp':40,
            'correlated_okvs_profile':'Baxos-plus-independent-GF128-column-v1','column_hash':'Blake2 128-bit; independent domain and fresh public 128-bit salt; RO model',
            'threads_requested':threads,'gmw_triple_threads_upstream':2,'max_program_entries_per_chunk':cap,
            'crypto_randomness':'OS entropy; never fixed by the dataset seed','network':os.environ.get('ALIGN_NETWORK_PROFILE','unshaped localhost TCP'),
            'accounting':'one full fresh execution; connection and core separately; core includes all preprocessing, base OTs, and final completion barriers',
            'binary_sha256':fingerprint(binary),'platform':platform.platform(),'python':platform.python_version(),
            'input_sha256':{f'P{i}':fingerprint(out/f'P{i}.txt') for i in (1,2,3)}}
    (out/'config.json').write_text(json.dumps(config,indent=2)+'\n')
    base=free_ports();processes=[];handles=[];start=time.perf_counter()
    try:
        for role in (1,2,3):
            log=open(out/f'P{role}.log','wb');handles.append(log)
            processes.append(subprocess.Popen([binary,str(role),mode,str(out),*map(str,sizes),str(base),str(threads),str(cap),backend],stdout=log,stderr=subprocess.STDOUT))
        deadline=time.monotonic()+timeout
        while any(p.poll() is None for p in processes):
            if any(p.poll() not in (None,0) for p in processes):raise RuntimeError('Native role failed; see role logs')
            if time.monotonic()>deadline:raise TimeoutError('Case timed out')
            time.sleep(.02)
        if any(p.returncode for p in processes):raise RuntimeError('Native role failed')
    except Exception as e:
        (out/'failure.json').write_text(json.dumps({'error':str(e),'wall_seconds':time.perf_counter()-start})+'\n')
        raise
    finally:
        for p in processes:
            if p.poll() is None:p.kill();p.wait()
        for h in handles:h.close()
    stats=[json.loads((out/f'P{i}.json').read_text()) for i in (1,2,3)]
    lines=(out/'output.txt').read_text().splitlines();actual=set(lines)
    fp=len(actual-expected);fn=len(expected-actual)
    report={'correct':fp==fn==0 and len(actual)==len(lines),'false_positives':fp,'false_negatives':fn,
            'expected_count':len(expected),'actual_count':len(actual),'wall_seconds':time.perf_counter()-start,
            'core_seconds':max(p['core_seconds'] for p in stats),'sent_bytes':sum(p['sent_bytes'] for p in stats),
            'received_bytes':sum(p['received_bytes'] for p in stats),'max_role_rss_kib':max(p['peak_rss_kib'] for p in stats),
            'logical_program_entries':sum(p['program_entries'] for p in stats if p['role']!=1),
            'output_sha256':fingerprint(out/'output.txt'),
            'roles':stats,'config':config}
    if report['sent_bytes']!=report['received_bytes']:raise AssertionError('Traffic accounting mismatch')
    (out/'result.json').write_text(json.dumps(report,indent=2)+'\n')
    if not report['correct']:raise AssertionError(f'Incorrect output: {fp} FP; {fn} FN')
    print(json.dumps({k:report[k] for k in ['correct','actual_count','core_seconds','sent_bytes']}),flush=True)
    return report

def main():
    p=argparse.ArgumentParser();p.add_argument('--output',required=True);p.add_argument('--case',default='partial');p.add_argument('--size',type=int,default=64);p.add_argument('--seed',type=int,default=1);p.add_argument('--mode',choices=['intersection','difference'],default='intersection');p.add_argument('--threads',type=int,default=4);p.add_argument('--max-entries',type=int,default=262144);p.add_argument('--timeout',type=int,default=600);p.add_argument('--backend',choices=['literal','bucketed'],default='bucketed')
    a=p.parse_args();run_case(a.output,a.case,a.size,a.seed,a.mode,a.threads,a.max_entries,a.timeout,a.backend)
if __name__=='__main__':main()
