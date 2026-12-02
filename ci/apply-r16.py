import base64, hashlib, json, zlib
from pathlib import Path
root=Path("DriftGranulist")
# R15's README differed from the successful Windows R14 artifact.
# Supersede it with R16's instrument guide; retain byte-exact checks on all code.
for version,digest in [(15,"91bcf8db8eeec1a1a716842a24194040f547b39405f5be803490b424202cd862"),(16,"abf659e9c044db376bc19fb9b7e73b710cfb4e647464949a6b716a5e20d7b2e1")]:
    payload=Path(f"ci/r{version}-overlay.b64").read_bytes()
    assert hashlib.sha256(payload).hexdigest()==digest,f"R{version} overlay integrity failure"
    delta=json.loads(zlib.decompress(base64.b64decode(payload,validate=True)))
    for name,edit in delta.items():
        if version==15 and name=="README.md":
            print("Retiring obsolete arrangement documentation")
            continue
        p=root/name
        old=p.read_bytes() if p.exists() else b""
        assert hashlib.sha256(old).hexdigest()==edit["base"],f"Wrong R{version-1} base: {name}"
        data=b"".join(old[op[0]:op[0]+op[1]] if isinstance(op,list) else op.encode("utf-8",errors="surrogateescape") for op in edit["ops"])
        assert hashlib.sha256(data).hexdigest()==edit["out"],f"R{version} integrity failure: {name}"
        p.parent.mkdir(parents=True,exist_ok=True)
        p.write_bytes(data)
        print(f"Verified R{version}:",name)
(root/"README.md").write_bytes((root/"INSTRUMENT.md").read_bytes())
