import unittest
from audit_openvr_test_bridge import audit, INTERFACES


class BridgeGateTests(unittest.TestCase):
    def setUp(self):
        self.header = '\n'.join(f'IVR{n}_Version = "IVR{n}_026";' for n in INTERFACES)
        self.sources = {n: f'GEN_INTERFACE("{n}", "026")' for n in INTERFACES}

    def test_exact_registration_is_only_static_pass(self):
        result = audit(self.header, self.sources)
        self.assertTrue(result['version_gate_passed'])
        self.assertFalse(result['runtime_verified'])

    def test_older_version_does_not_pass(self):
        self.sources['System'] = 'GEN_INTERFACE("System", "022")'
        self.assertFalse(audit(self.header, self.sources)['version_gate_passed'])

    def test_comments_do_not_count(self):
        self.sources['System'] = '// GEN_INTERFACE("System", "026")\n/* GEN_INTERFACE("System", "026") */'
        self.assertFalse(audit(self.header, self.sources)['version_gate_passed'])

    def test_missing_and_ambiguous_headers_rejected(self):
        for header in ('', self.header + '\n' + self.header):
            with self.assertRaises(ValueError):
                audit(header, self.sources)


if __name__ == '__main__':
    unittest.main()
