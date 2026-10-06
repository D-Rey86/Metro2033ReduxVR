"""Check the measured bind-space reference and replay bad startup references."""
from pathlib import Path
import re
import math

root = Path(__file__).resolve().parents[1]
source = (root / 'ThirdParty/3Dmigoto/DirectX11/HackerContext.cpp').read_text()
block = re.search(r'gameplayWristCoeffs\[\] = \{(.*?)\n\t\};', source, re.S)[1]
rows = [[float(n) for n in re.findall(r'([-+]?\d*\.\d+(?:e[-+]?\d+)?)f', row)]
        for row in block.splitlines() if '{' in row]
assert len(rows) == 3 and all(len(row) == 4 for row in rows)
reference = [sum(row[axis] for row in rows) for axis in range(3)]
assert abs(sum(row[3] for row in rows)-1) < 1e-7
historical = [-.77408, -.00993, -.01049]
bad = [.41935, .07666, -.37931]
distance = lambda a,b: math.sqrt(sum((x-y)**2 for x,y in zip(a,b)))
print('Measured bind-space wrist:', reference)
print('Distance to archived normal idle capture (m):', distance(reference,historical))
print('Distance to failing startup capture (m):', distance(reference,bad))
assert distance(reference,historical) < .001
assert distance(reference,bad) > 1
assert 'watchWristReferenceValid[4] = { true, true, false, false }' in source
for axis in range(3):
    expression = ' + '.join(f'gameplayWristCoeffs[{i}].p[{axis}]' for i in range(3))
    assert expression in source
assert '{ -0.51268f, -0.00885f, 0.00092f }' in source
print('PASS: normal reference is measured and initialized before live capture; other skeleton policies retained.')
