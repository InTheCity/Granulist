import base64, hashlib, json, zlib
from pathlib import Path
root=Path("DriftGranulist")
payload=Path("ci/r19-overlay.b64").read_bytes()
assert hashlib.sha256(payload).hexdigest()=="8f72d068e7578a1f93417c158932bef32f55484f20c2ff9b7ebae8c8b0d59cc9","R19 overlay integrity failure"
delta=json.loads(zlib.decompress(base64.b64decode(payload,validate=True)))
for name,edit in delta.items():
    p=root/name
    old=p.read_bytes() if p.exists() else b""
    assert hashlib.sha256(old).hexdigest()==edit["base"],f"Wrong R18 base: {name}"
    data=b"".join(old[op[0]:op[0]+op[1]] if isinstance(op,list) else op.encode("utf-8",errors="surrogateescape") for op in edit["ops"])
    assert hashlib.sha256(data).hexdigest()==edit["out"],f"R19 integrity failure: {name}"
    p.parent.mkdir(parents=True,exist_ok=True)
    p.write_bytes(data)
    print("Verified R19:",name)
