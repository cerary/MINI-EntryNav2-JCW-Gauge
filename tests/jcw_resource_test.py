"""Exercise the JCW generator independently of the upstream multi-resolution generator."""
import subprocess, sys, tempfile, unittest, xml.etree.ElementTree as ET
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]

class Resources(unittest.TestCase):
    def test_target(self):
        with tempfile.TemporaryDirectory() as d:
            cmd = [sys.executable, str(ROOT/'toolchain/jcw_resources.py'), d]
            self.assertEqual(subprocess.run(cmd).returncode, 0)
            first = {p.name:p.read_bytes() for p in Path(d).iterdir()}
            subprocess.run(cmd, check=True)
            self.assertEqual(first, {p.name:p.read_bytes() for p in Path(d).iterdir()})
            xml = ET.fromstring(first['GaugeApp.xml'])
            self.assertEqual(xml.find('.//entryButton').get('action'), '8')
            self.assertEqual(xml.find('.//hmiAction[@id="8"]').get('target'), '10')
            states = {s.get('id'):s for s in xml.iter('hmiState')}
            self.assertEqual(set(states), {'10','12','15','16','17'})
            for state, model in [('10','99'),('15','1099'),('16','2099'),('17','3099')]:
                nodes = states[state].findall('./components/*')
                self.assertEqual([(x.tag,x.get('model')) for x in nodes], [('image',model)])
                self.assertEqual({p.get('id'):p.get('value') for p in nodes[0].iter('property')},
                    {'2':'false','3':'true','9':'1280','10':'480','20':'0','21':'0'})
            self.assertEqual([b.get('action') for b in states['12'].findall('./components/button')][:4], ['8','11','13','14'])
            self.assertEqual([(c.tag,c.get('id'),c.get('model')) for c in states['12'].findall('./components/*')[4:]],
                [('separator','605',None),('label','607','47')])
            self.assertEqual([b.get('action') for b in states['10'].findall('./optionComponents/button')], ['8','11','13','14','7'])
            self.assertEqual([(x.get('id'),x.get('target')) for x in xml.iter('focusEvent')], [('90','10'),('92','15'),('93','16'),('94','17')])

if __name__ == '__main__': unittest.main()
