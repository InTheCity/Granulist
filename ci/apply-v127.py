"""V1.2.7: remove all hover instructions from the active editor."""
from pathlib import Path
import re
import sys

root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("DriftGranulist")
# The checked-out sources come from the verified V1.2.6 overlay.
assert b"VERSION 1.2.6" in (root / "CMakeLists.txt").read_bytes()
# Match only standalone tooltip setter statements, including strings with semicolons.
setter = re.compile(rb'(?:(?:[\w]+(?:\[[0-9]+\]|\.back\(\))?)(?:\.|->))*setTooltip\((?:"[^"\r\n]*"|[^;"\r\n])*\);')
for name, expected in [("MonoEditor.h", 12), ("Plugin.cpp", 7)]:
    path = root / "Source" / name
    data = path.read_bytes()
    assert data.count(b"setTooltip(") == expected, f"Unexpected tooltip count: {name}"
    if name == "MonoEditor.h":
        assert data.count(b"TooltipWindow tips{this,550};") == 1
        data = data.replace(b"TooltipWindow tips{this,550};", b"")
        data, n = re.subn(rb'^  const char\* descriptions\[\]=[^\r\n]*\r?\n', b'', data, flags=re.M)
        assert n == 1
        data = data.replace(b'DRIFTSIGNAL   /   1.2.6', b'DRIFTSIGNAL   /   1.2.7')
    data, n = setter.subn(b"", data)
    assert n == expected and b"setTooltip(" not in data, f"Unexpected setter removal: {name}, {n}"
    path.write_bytes(data)
project = root / "CMakeLists.txt"
project.write_bytes(project.read_bytes().replace(b"VERSION 1.2.6", b"VERSION 1.2.7"))
readme = root / "README.txt"
data = readme.read_bytes()
assert b"DRIFT GRANULIST V1.2.4" in data
data = data.replace(b"DRIFT GRANULIST V1.2.4", b"DRIFT GRANULIST V1.2.7")
data = data.replace(b"DriftSignal.tv", b"DriftSignal.tv" + (b"\r\n" if b"DriftSignal.tv\r\n" in data else b"\n") + b"Hover instruction popups removed. All controls and sound processing unchanged.", 1)
readme.write_bytes(data)
print("V1.2.7: hover window and tooltip text removed.")
