import base64, hashlib, json, zlib
from pathlib import Path
root=Path("DriftGranulist")
payload=Path("ci/v122-overlay.b64").read_bytes()
assert hashlib.sha256(payload).hexdigest()=="12e758773fe9ac482bc3730a92bad864d284bb75e31b2e1eb0b22d5b1967b6bb","V1.2.2 overlay integrity failure"
delta=json.loads(zlib.decompress(base64.b64decode(payload,validate=True)))
for name,edit in delta.items():
    p=root/name
    old=p.read_bytes() if p.exists() else b""
    assert hashlib.sha256(old).hexdigest()==edit["base"],f"Wrong V1.2.1 base: {name}"
    data=b"".join(old[op[0]:op[0]+op[1]] if isinstance(op,list) else op.encode("utf-8",errors="surrogateescape") for op in edit["ops"])
    assert hashlib.sha256(data).hexdigest()==edit["out"],f"V1.2.2 integrity failure: {name}"
    p.parent.mkdir(parents=True,exist_ok=True)
    p.write_bytes(data)
    print("Verified V1.2.2:",name)
