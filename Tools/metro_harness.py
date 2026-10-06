"""Development-only Metro charger harness client. Never launches or changes VR runtimes."""
import argparse
import ctypes
import json
import os
from pathlib import Path
import time


def validate_status(data, now_ms, session=None):
    if data.get('schema') != 1 or data.get('build') != 'metro-harness-v1':
        raise RuntimeError('Wrong harness build/schema')
    age = now_ms - data['tick_ms']
    if not 0 <= age <= 2000:
        raise RuntimeError('Harness heartbeat is stale; no live input-thread proof')
    if session is not None and (data['pid'], data['session']) != session:
        raise RuntimeError('Game session changed; refusing stale commands')
    if not data['armed']:
        raise RuntimeError('Harness disarmed')
    return data


def tick_ms():
    fn = ctypes.windll.kernel32.GetTickCount64
    fn.restype = ctypes.c_ulonglong
    return fn()


class Client:
    def __init__(self, game):
        self.root = game / 'VisualGestures'
        self.session = None

    def status(self):
        data = json.loads((self.root / 'metro_harness.json').read_text())
        return validate_status(data, tick_ms(), self.session)

    def write(self, id_, action):
        pid, session = self.session
        path = self.root / 'metro_harness.request'
        temp = path.with_suffix('.client-tmp')
        temp.write_text(f'{pid} {session} {id_} {action}\n', encoding='ascii')
        os.replace(temp, path)

    def set_charger(self, desired):
        before = self.status()
        if not before['safe'] or not before['known'] or before['result'] == 'pending':
            raise RuntimeError('Game not ready, controls active, or another command pending')
        id_ = max(time.time_ns() // 1_000_000, before['command_id'] + 1)
        self.write(id_, int(desired))
        deadline = time.monotonic() + 8
        try:
            while time.monotonic() < deadline:
                data = self.status()
                if data['command_id'] == id_:
                    if data['result'] == 'passed':
                        if not data['known'] or data['charger_out'] != desired:
                            raise RuntimeError('Completion/state mismatch')
                        return data
                    if data['result'] != 'pending':
                        raise RuntimeError(f"Native command failed: {data['result']}")
                time.sleep(.15)
            raise RuntimeError('Command timed out; no retry issued')
        except BaseException:
            self.write(id_, 2)  # Cancel only this ID. Never blindly toggle on failure.
            raise

    def hold(self, desired, seconds):
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            data = self.status()
            if not data['safe'] or not data['known'] or data['charger_out'] != desired:
                raise RuntimeError('State/safety changed during hold')
            time.sleep(.2)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command', choices=['status', 'cycle'])
    parser.add_argument('--game', type=Path, default=Path('H:/Games/Steam/steamapps/common/Metro 2033 Redux'))
    parser.add_argument('--report', type=Path)
    parser.add_argument('--wait-ready', type=int, default=0,
                        help='Wait up to this many seconds for active gameplay; does not launch the game')
    args = parser.parse_args()
    client = Client(args.game)
    try:
        if not 0 <= args.wait_ready <= 300:
            raise RuntimeError('--wait-ready must be between 0 and 300')
        deadline = time.monotonic() + args.wait_ready
        while True:
            try:
                initial = client.status()
                ready = initial['safe'] and initial['known'] and not initial['charger_out']
                if args.command == 'status' or not args.wait_ready or ready:
                    break
            except (OSError, ValueError, RuntimeError):
                if time.monotonic() >= deadline:
                    raise
            if time.monotonic() >= deadline:
                raise RuntimeError('Gameplay readiness timed out; no command issued')
            time.sleep(.25)
        client.session = (initial['pid'], initial['session'])
        if args.command == 'status':
            print(json.dumps(initial, indent=2));return 0
        if not args.report:
            raise RuntimeError('cycle requires --report for evidence preservation')
        if args.report.exists():
            raise RuntimeError('Report already exists; choose a new evidence path')
        if not initial['safe'] or not initial['known'] or initial['charger_out']:
            raise RuntimeError('Start in active gameplay with charger holstered and controls neutral')
        evidence = dict(schema=1, scenario='charger_out_5s_away_5s', initial=initial,
                        passed=False, limitation='Native state transitions only; no pump, pose replay or pixel/stereo acceptance.')
        try:
            evidence['drawn'] = client.set_charger(True)
            client.hold(True, 5)
            evidence['holstered'] = client.set_charger(False)
            client.hold(False, 5)
            evidence['final'] = client.status()
            evidence['passed'] = True
        except Exception as exc:
            evidence['error'] = str(exc)
        finally:
            args.report.parent.mkdir(parents=True, exist_ok=True)
            with args.report.open('x') as f:
                json.dump(evidence, f, indent=2)
        print(json.dumps(evidence, indent=2))
        return 0 if evidence['passed'] else 1
    except (OSError, ValueError, RuntimeError) as exc:
        print(f'BLOCKED: {exc}');return 2


if __name__ == '__main__':
    raise SystemExit(main())
