import unittest
from audit_native_visual_lighting import trace


class TraceTests(unittest.TestCase):
    def test_absolute_slots_partial_rebind_and_null(self):
        draws = trace('''000010 PSSetShaderResources(StartSlot:3, NumViews:1, ppShaderResourceViews:0x1)
       3: view=0xAA resource=0xBB hash=1
000010 DrawIndexed(IndexCount:3)
000011 PSSetShaderResources(StartSlot:0, NumViews:1, ppShaderResourceViews:0x1)
       0: view=0xCC resource=0xDD hash=2
000011 DrawIndexedInstanced(IndexCountPerInstance:3)
000012 PSSetShaderResources(StartSlot:3, NumViews:1, ppShaderResourceViews:0x1)
       3: null
000012 Draw(VertexCount:3)
000013 PSSetShaderResources(StartSlot:0, NumViews:1, ppShaderResourceViews:0x1)
       0: view=0x000000 resource=0x000000
000013 Draw(VertexCount:3)
''')
        self.assertEqual(draws[10]['textures'][3]['resource'], '0xBB')
        self.assertEqual(draws[11]['textures'][3]['bound_at'], 10)
        self.assertEqual(draws[11]['textures'][0]['resource'], '0xDD')
        self.assertNotIn(3, draws[12]['textures'])
        self.assertIn(3, draws[10]['textures'])  # snapshots must not mutate
        self.assertNotIn(0, draws[13]['textures'])

    def test_completed_write_and_phase(self):
        draws = trace('''000004 Unmap(pResource:0xAB, Subresource:0) hash=1
000005 OMSetRenderTargets(NumViews:1)
000005 Map(pResource:0xAB, Subresource:0) hash=1
000005 DrawIndexed(IndexCount:3)
000006 Unmap(pResource:0xAB, Subresource:0) hash=1
000006 DrawIndexed(IndexCount:3)
''')
        self.assertEqual(draws[5]['last_writes']['0xAB'], 4)
        self.assertEqual(draws[6]['last_writes']['0xAB'], 6)
        self.assertEqual(draws[6]['target_changed_at'], 5)

    def test_sticky_shader_and_null_shader(self):
        draws = trace('''000001 PSSetShader(pPixelShader:0xA) hash=abcdef
000001 DrawIndexed(IndexCount:3)
000002 DrawIndexed(IndexCount:3)
000003 PSSetShader(pPixelShader:0x0)
000003 DrawIndexed(IndexCount:3)
''')
        self.assertEqual(draws[2]['shaders']['PS'], 'abcdef')
        self.assertIsNone(draws[3]['shaders']['PS'])


if __name__ == '__main__':
    unittest.main()
