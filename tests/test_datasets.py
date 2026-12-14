import unittest
from alignbench.datasets import configuration,generate,oracle,REGIONS
class DatasetTests(unittest.TestCase):
    def test_all_regions_and_output_counts(self):
        c=dict(zip(REGIONS,range(1,8)));s=generate(c,43)
        for region,want in c.items():
            universe=set.union(*(set(x) for x in s.values()))
            got=sum(all((x in s[k])==(k in region) for k in 'ABC') for x in universe)
            self.assertEqual(got,want)
        self.assertEqual(len(oracle(s,'intersection')),7)
        self.assertEqual(len(oracle(s,'difference')),4)
    def test_reproducibility(self):
        c=configuration('partial',64);self.assertEqual(generate(c,1),generate(c,1));self.assertNotEqual(generate(c,1),generate(c,2))
    def test_edge_cases(self):
        for case in ('empty_A','empty_C','disjoint','identical','difference_full','unequal','nested'):
            s=generate(configuration(case,32));self.assertTrue(oracle(s,'intersection')<=set(s['A']));self.assertTrue(oracle(s,'difference').isdisjoint(s['C']))
if __name__=='__main__':unittest.main()
