from pathlib import Path
import unittest


class HeldChargerTests(unittest.TestCase):
    def test_assembly_eligibility_is_independent_of_world_scale(self):
        renderer = Path(__file__).resolve().parents[1] / 'ThirdParty/3Dmigoto/DirectX11'
        source = (renderer / 'NativeChargerCoordinatorProbe.inl').read_text()
        held = source.split('if(replaceHeld){', 1)[1].split('heldGeneration=current;', 1)[0]
        self.assertNotIn('worldscale', held.lower())
        self.assertIn('GetPersistentChargerAttachment', held)
        self.assertIn('ReparentInstance(parent,canonicalInstances[i],heldInstances[i])', held)


if __name__ == '__main__':
    unittest.main()
