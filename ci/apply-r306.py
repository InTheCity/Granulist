import base64, hashlib, json, zlib
from pathlib import Path
root=Path("DriftGranulist")
payload=Path("ci/r306-overlay.b64").read_bytes()
assert hashlib.sha256(payload).hexdigest()=="dccafff53784606832f00383e10a3d5d45aef4204a56851af13d7841f8da57f4","R30.6 overlay integrity failure"
delta=json.loads(zlib.decompress(base64.b64decode(payload,validate=True)))
for name,edit in delta.items():
    p=root/name
    old=p.read_bytes() if p.exists() else b""
    assert hashlib.sha256(old).hexdigest()==edit["base"],f"Wrong R30.5 base: {name}"
    data=b"".join(old[op[0]:op[0]+op[1]] if isinstance(op,list) else op.encode("utf-8",errors="surrogateescape") for op in edit["ops"])
    assert hashlib.sha256(data).hexdigest()==edit["out"],f"R30.6 integrity failure: {name}"
    p.parent.mkdir(parents=True,exist_ok=True)
    p.write_bytes(data)
    print("Verified R30.6:",name)
