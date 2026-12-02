import base64, hashlib, json, zlib
from pathlib import Path
root=Path("DriftGranulist")
payload=Path("ci/r12-overlay.b64").read_bytes()
assert hashlib.sha256(payload).hexdigest()=="c6bea63562d1aba9db5b5e83371e4a7eb5a9920c0c8c24cb3a3cc03424c44260","R12 overlay integrity failure"
delta=json.loads(zlib.decompress(base64.b64decode(payload,validate=True)))
for name, edit in delta.items():
    p=root/name
    old=p.read_bytes() if p.exists() else b""
    assert hashlib.sha256(old).hexdigest()==edit["base"], f"Wrong R11 base: {name}"
    data=b"".join(old[op[0]:op[0]+op[1]] if isinstance(op,list) else op.encode("utf-8",errors="surrogateescape") for op in edit["ops"])
    assert hashlib.sha256(data).hexdigest()==edit["out"], f"R12 integrity failure: {name}"
    p.parent.mkdir(parents=True,exist_ok=True)
    p.write_bytes(data)
    print("Verified R12:",name)
