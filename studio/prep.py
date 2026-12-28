from pathlib import Path
from shutil import copyfile
root=Path('DriftGranulist')
for name in ['Voices31.h','VoicePanel.h','Browser.h','Voicing.h','Textures.h','Seeker.h','Factory.h','LiveCapture.h','Bloom.h','Tuning.h','ColourRack.h','Controls.h','Engine.h','Studio.cpp']:
    copyfile('studio/'+name,root/'Source'/name)
copyfile('studio/Preview.cpp',root/'Tests/studio_preview.cpp')
copyfile('studio/QA.cpp',root/'Tests/studio_qa.cpp')
copyfile('studio/Guide.txt',root/'README.txt')
p=root/'CMakeLists.txt'
s=p.read_text().replace('2.0.0','3.1.0').replace('PLUGIN_CODE DGrn','PLUGIN_CODE DgFg').replace('tv.driftsignal.granulist ','tv.driftsignal.granulistforge ').replace('"Drift Granulist"','"Drift Granulist Forge"').replace('Source/Plugin.cpp','Source/Studio.cpp').replace('Tests/editor_preview.cpp','Tests/studio_preview.cpp')
s=s.replace('target_compile_definitions(GranulistPreview PRIVATE JUCE_WEB_BROWSER=0','target_compile_definitions(GranulistPreview PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0')
if 'add_executable(studio_qa ' not in s: p.write_text(s+'\nadd_executable(studio_qa Tests/studio_qa.cpp)\nadd_test(NAME studio_audio COMMAND studio_qa)\n')
