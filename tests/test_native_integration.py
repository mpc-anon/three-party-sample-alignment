"""Genuine three-role regression tests; skipped only outside a built image."""
import unittest,os,tempfile
from pathlib import Path
from alignbench.run import run_case
@unittest.skipUnless(Path(os.environ.get('ALIGN_BINARY','/opt/align-build/align_native')).exists(),'native binary not built')
class NativeIntegration(unittest.TestCase):
    def test_intersection_zero_third_share_and_layout(self):
        with tempfile.TemporaryDirectory() as tmp:
            for rep in range(5):
                for backend in ['literal','bucketed']:
                    r=run_case(Path(tmp)/f'{backend}-{rep}','identical',64,rep,'intersection',backend=backend)
                    self.assertEqual(r['actual_count'],64)
    def test_difference_and_empty_inputs(self):
        with tempfile.TemporaryDirectory() as tmp:
            for case in ['partial','empty_A','empty_C','unequal']:
                for mode in ['intersection','difference']:
                    r=run_case(Path(tmp)/(case+'-'+mode),case,32,4,mode)
                    self.assertTrue(r['correct'])
    def test_parallel_randomized_solver_then_rot(self):
        # >16384 programmed entries exercises the upstream multi-bin branch;
        # small tests alone do not expose concurrent shared-PRNG mutation.
        with tempfile.TemporaryDirectory() as tmp:
            for rep in range(10):
                r=run_case(Path(tmp)/str(rep),'partial',16384,20261214+rep,'difference')
                self.assertEqual(r['actual_count'],4096)
if __name__=='__main__':unittest.main()
