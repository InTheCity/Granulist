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

old=b'events.writes>=2&&events.begin==events.end&&events.begin>=2'
new=b'events.writes>=2&&events.begin==1&&events.end==1'
assert s.count(old)==1
s=s.replace(old,new)
old=b'par->removeListener(&events);if(!ok)return false;++checked;'
new=b'par->removeListener(&events);std::cout<<k->label.getText().toStdString()<<" reset: writes "<<events.writes<<", begin "<<events.begin<<", end "<<events.end<<", value "<<par->convertFrom0to1(par->getValue())<<", readout "<<target->getText().toStdString()<<std::endl;if(!ok)return false;++checked;'
assert s.count(old)==1
s=s.replace(old,new)
old=b'if(a.getSample(0,j)!=b.getSample(0,j))return false;}'
new=b'if(a.getSample(0,j)!=b.getSample(0,j)){std::cerr<<"Sample 1 isolation failed at block "<<i<<", sample "<<j<<std::endl;return false;}}'
assert s.count(old)==1
s=s.replace(old,new)
assert hashlib.sha256(s).hexdigest()=="97274cfb04b2a620287d1c862a32225477b9d6cbf1bbdc063d59e7fac626aa32"
p.write_bytes(s)
print("Verified JUCE mouse gesture assertion")
