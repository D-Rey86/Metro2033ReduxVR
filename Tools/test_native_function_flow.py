import unittest
from inspect_native_function_flow import decode_flow


class FlowTests(unittest.TestCase):
    def test_follows_both_branches_and_skips_calls(self):
        # jz +1; ret; call +0; ret. Both reachable returns; call is recorded.
        report = decode_flow(bytes.fromhex('7401c3e800000000c3'), 0, 0, 9)
        self.assertTrue(report['all_reachable_edges_resolved'])
        self.assertEqual([i['address'] for i in report['instructions']], [0, 2, 3, 8])
        self.assertEqual(report['calls'][0]['target'], 8)

    def test_backward_loop_is_bounded(self):
        report = decode_flow(bytes.fromhex('ebfe'), 0, 0, 2)
        self.assertEqual(report['decoded_bytes'], 2)
        self.assertTrue(report['all_reachable_edges_resolved'])

    def test_indirect_and_outside_are_unresolved(self):
        for code in ('ffe0', 'eb7f'):
            report = decode_flow(bytes.fromhex(code), 0, 0, 2)
            self.assertFalse(report['all_reachable_edges_resolved'])

    def test_conflicting_instruction_boundaries(self):
        # Conditional target enters the following mov-immediate instruction.
        report = decode_flow(bytes.fromhex('7401b800000000c3'), 0, 0, 8)
        self.assertFalse(report['all_reachable_edges_resolved'])

    def test_truncated_and_budget(self):
        for data, limit in ((b'\x48', 10), (b'\x90\xc3', 1)):
            report = decode_flow(data, 0, 0, len(data), byte_limit=limit)
            self.assertFalse(report['all_reachable_edges_resolved'])

    def test_rip_indirect_call_records_pointer(self):
        report = decode_flow(bytes.fromhex('ff1503000000c3'), 0, 0, 7)
        self.assertEqual(report['calls'][0]['iat_or_pointer_rva'], 9)


if __name__ == '__main__':
    unittest.main()
