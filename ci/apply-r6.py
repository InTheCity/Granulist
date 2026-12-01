import base64, hashlib, json, zlib
from pathlib import Path
root=Path("DriftGranulist")
for archive,digest in [
    ("ci/r5-docs.b64","36cd65542b7cc5ddc5cb679e8911645754e2dc0c3f877a21e3845a3dae882ad7"),
    ("ci/r6-overlay.b64","902a95d4840c73f5497f023360ccdd8d073eb107a8a6386b82e16383d8065d76"),
]:
    payload=Path(archive).read_bytes()
    assert hashlib.sha256(payload).hexdigest()==digest, f"Overlay integrity failure: {archive}"
    delta=json.loads(zlib.decompress(base64.b64decode(payload,validate=True)))
    for name, edit in delta.items():
        p=root/name
        old=p.read_bytes() if p.exists() else b""
        assert hashlib.sha256(old).hexdigest()==edit["base"], f"Wrong source base: {name}"
        data=b"".join(old[op[0]:op[0]+op[1]] if isinstance(op,list) else op.encode("utf-8",errors="surrogateescape") for op in edit["ops"])
        assert hashlib.sha256(data).hexdigest()==edit["out"], f"Source integrity failure: {name}"
        p.parent.mkdir(parents=True,exist_ok=True)
        p.write_bytes(data)
        print("Verified source:",name)
