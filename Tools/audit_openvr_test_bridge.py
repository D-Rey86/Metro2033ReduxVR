"""Static ABI gate for the three OpenVR interfaces used by Metro's render path.

This is not a behavioral compatibility claim. No game, DLL, or runtime is loaded.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

INTERFACES = ('System', 'Compositor', 'Overlay')


def audit(header: str, implementations: dict[str, str]) -> dict:
    rows = []
    for name in INTERFACES:
        versions = re.findall(r'IVR' + name + r'_Version\s*=\s*"(IVR' + name + r'_\d+)"', header)
        if len(versions) != 1:
            raise ValueError(f'Expected exactly one IVR{name} version')
        # Ignore comments so examples and TODOs do not count as implementations.
        source = re.sub(r'/\*.*?\*/|//[^\n]*', '', implementations[name], flags=re.S)
        implemented = re.findall(r'GEN_INTERFACE\(\s*"' + name + r'"\s*,\s*"(\d+)"', source)
        required = versions[0]
        available = sorted({'IVR' + name + '_' + v for v in implemented})
        rows.append(dict(interface=name, required=required, available=available,
                         registered=required in available))
    return dict(schema=1, scope='Static exact-version registration gate only',
                interfaces=rows, version_gate_passed=all(r['registered'] for r in rows),
                runtime_verified=False,
                limitation='A passing registration check does not prove methods, controller actions, overlays, texture-with-pose submission, or xr-sim compatibility.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--bridge', type=Path, required=True)
    parser.add_argument('--header', type=Path, default=Path(__file__).resolve().parents[1] / 'ThirdParty/openvr/headers/openvr.h')
    parser.add_argument('--report', type=Path, required=True)
    args = parser.parse_args()
    header = args.header.read_bytes()
    sources = {name: (args.bridge / 'OpenOVR/Reimpl' / ('CVR' + name + '.cpp')).read_text(encoding='utf-8')
               for name in INTERFACES}
    report = audit(header.decode('utf-8'), sources)
    report['header_sha256'] = hashlib.sha256(header).hexdigest()
    report['bridge_commit'] = subprocess.check_output(
        ['git', '-C', str(args.bridge), 'rev-parse', 'HEAD'], text=True).strip()
    report['bridge_dirty'] = bool(subprocess.check_output(
        ['git', '-C', str(args.bridge), 'status', '--porcelain'], text=True).strip())
    with args.report.open('x', encoding='utf-8') as out:
        json.dump(report, out, indent=2)
    print(json.dumps(report, indent=2))
    return 0 if report['version_gate_passed'] else 2


if __name__ == '__main__':
    raise SystemExit(main())
