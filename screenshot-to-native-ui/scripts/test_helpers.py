import tempfile
import unittest
from pathlib import Path
from PIL import Image
from analyze_image import analyze
from compare_images import compare
from init_project import generate
from iteration_status import status

class Helpers(unittest.TestCase):
    def test_identity_and_difference(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t);Image.new('RGB',(32,32),'#123456').save(p/'a.png')
            r=compare(p/'a.png',p/'a.png',p/'identity')
            self.assertEqual(r['ssim'],1);self.assertEqual(r['rgb_rmse_normalized'],0)
            Image.new('RGB',(32,32),'white').save(p/'b.png')
            changed=compare(p/'a.png',p/'b.png',p/'different')
            self.assertLess(changed['ssim'],.5);self.assertGreater(changed['rgb_mae_normalized'],.5)

    def test_alignment_is_explicit(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t);Image.new('RGB',(32,32),'red').save(p/'a.png');Image.new('RGB',(16,16),'red').save(p/'b.png')
            with self.assertRaises(ValueError):compare(p/'a.png',p/'b.png',p/'out')
            self.assertEqual(compare(p/'a.png',p/'b.png',p/'out',resize=True)['ssim'],1)
            with self.assertRaises(ValueError):compare(p/'a.png',p/'a.png',p/'out',crop=[-1,0,10,10])

    def test_analysis(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t)/'image.png';Image.new('RGB',(80,40),'red').save(p)
            r=analyze(p);self.assertEqual((r['width'],r['height']),(80,40));self.assertEqual(r['dominant_colors'][0]['hex'],'#ff0000')

    def test_iteration_termination(self):
        self.assertEqual(status([]),'continue');self.assertEqual(status([.99]),'target')
        self.assertEqual(status([.7,.7001,.7]),'plateau');self.assertEqual(status([.5]*15),'iteration_limit')
        self.assertEqual(status([.5,.6,.7]),'continue')
        with self.assertRaises(ValueError):status([],maximum=0)

    def test_generator_contract(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t);(p/'ui.cpp').write_text('void SetupUI(){} void DrawUI(){}')
            out=generate(p/'project',p/'ui.cpp')
            self.assertTrue((out/'vendor/imgui/backends/imgui_impl_dx11.cpp').is_file())
            self.assertEqual((out/'src/ui.cpp').read_text(),(p/'ui.cpp').read_text())
            with self.assertRaises(FileExistsError):generate(out,p/'ui.cpp')
            with self.assertRaises(ValueError):generate(p/'other',p/'ui.cpp','qt')
            with self.assertRaises(FileNotFoundError):generate(p/'missing',p/'no.cpp')

if __name__=='__main__':unittest.main()
