import base64, hashlib, json, zlib
from pathlib import Path
root=Path("DriftGranulist")
payload=Path("ci/v123-overlay.b64").read_bytes()
assert hashlib.sha256(payload).hexdigest()=="f7485471f079c19e1b4fc7b3d3c8ea4d612e49f70cc3072a89018e2dc0ba6131","V1.2.3 overlay integrity failure"
delta=json.loads(zlib.decompress(base64.b64decode(payload,validate=True)))
for name,edit in delta.items():
    p=root/name
    old=p.read_bytes() if p.exists() else b""
    assert hashlib.sha256(old).hexdigest()==edit["base"],f"Wrong V1.2.2 base: {name}"
    data=b"".join(old[op[0]:op[0]+op[1]] if isinstance(op,list) else op.encode("utf-8",errors="surrogateescape") for op in edit["ops"])
    assert hashlib.sha256(data).hexdigest()==edit["out"],f"V1.2.3 integrity failure: {name}"
    p.parent.mkdir(parents=True,exist_ok=True)
    p.write_bytes(data)
    print("Verified V1.2.3:",name)

# Cache a software-backed rotor once; avoid per-pixel native texture locks.
p=root/"Source/Plugin.cpp"
s=p.read_bytes()
assert hashlib.sha256(s).hexdigest()=="66c6c823e188137d0db953bca44286e43678939b327d39ade7a0237655e483c7"
old=b'constexpr int n=256;Image img(Image::ARGB,n,n,true);'
new=b'constexpr int n=256;Image img(Image::ARGB,n,n,true,SoftwareImageType());{Image::BitmapData pixels(img,Image::BitmapData::readWrite);'
assert s.count(old)==1
s=s.replace(old,new)
old=b'img.setPixelAt(x,y,Colour(ch(luminance*.91f),ch(luminance*.99f),ch(luminance*1.04f),alpha));\n            }return img;'
new=b'pixels.setPixelColour(x,y,Colour(ch(luminance*.91f),ch(luminance*.99f),ch(luminance*1.04f),alpha));\n            }}return img;'
assert s.count(old)==1
s=s.replace(old,new)
assert hashlib.sha256(s).hexdigest()=="d331e34a23cfa589e7ad92ffb1e77d9e9ecde5546a44572bc52f98ae0f4ea3de"
p.write_bytes(s)
print("Verified software-backed rotor cache")
