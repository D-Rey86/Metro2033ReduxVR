import unittest
from pathlib import Path
from unittest.mock import Mock, patch
from metro_harness import Client, validate_status


class Tests(unittest.TestCase):
    def fixture(self):
        return dict(schema=1, build='metro-harness-v1', tick_ms=1000, pid=12, session=34, armed=True)

    def test_fresh(self):
        self.assertEqual(validate_status(self.fixture(), 1500, (12,34))['pid'], 12)

    def test_stale_future_wrong_session(self):
        for now, session in [(4000,(12,34)), (999,(12,34)), (1500,(12,35)), (1500,(13,34))]:
            with self.assertRaises(RuntimeError): validate_status(self.fixture(),now,session)

    def test_disarmed_wrong_build(self):
        for key,value in [('armed',False),('schema',2),('build','other')]:
            d=self.fixture();d[key]=value
            with self.assertRaises(RuntimeError): validate_status(d,1500)

    def test_cycle_command_waits_for_observed_result(self):
        c=Client(Path('.'));c.session=(12,34)
        c.write=Mock()
        c.status=Mock(side_effect=[dict(safe=True,known=True,result='idle',command_id=0),
            dict(command_id=123,result='pending'),
            dict(command_id=123,result='passed',known=True,charger_out=True)])
        with patch('metro_harness.time.time_ns',return_value=123000000), patch('metro_harness.time.sleep'):
            self.assertTrue(c.set_charger(True)['charger_out'])
        c.write.assert_called_once_with(123,1)

    def test_failed_command_cancels_without_retry_toggle(self):
        c=Client(Path('.'));c.session=(12,34);c.write=Mock()
        c.status=Mock(side_effect=[dict(safe=True,known=True,result='idle',command_id=0),
            dict(command_id=123,result='lost_safety')])
        with patch('metro_harness.time.time_ns',return_value=123000000):
            with self.assertRaises(RuntimeError):c.set_charger(True)
        self.assertEqual([call.args for call in c.write.call_args_list],[(123,1),(123,2)])


if __name__ == '__main__': unittest.main()
