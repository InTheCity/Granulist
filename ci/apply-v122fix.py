from pathlib import Path
import hashlib
p=Path("DriftGranulist/Tests/editor_preview.cpp")
s=p.read_bytes()
assert hashlib.sha256(s).hexdigest()=="96e4c175bb1f86b0ca61b81114c3a7e51afe1f494703405fe107acc2589fb2dd"
old=b'<<expected<<"\n";'
new=b'<<expected<<"\\n";'
assert s.count(old)==1
s=s.replace(old,new)
assert hashlib.sha256(s).hexdigest()=="a435c859f8c4057ce6c7ac0b116781494ed40034967339376f439711141cb083"
p.write_bytes(s)
print("Verified diagnostic newline fix")
