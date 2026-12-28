#pragma once
#include "Controls.h"
namespace studio {
inline constexpr const char* families[]={
 "Warm currents","Glass & light","Choir & breath","Film strings","Low orbit",
 "Tape & memory","Particle fields","Tidal motion","Clockwork","Long horizons"};
struct Recipe {
 const char* title;
 const char* layers; // grain, spectral, wavetable, additive, resynth, modal, particles, transients
 const char* shapes; // velvet, saw, pulse, triangle, sine
 int attack,release,position,seconds,size,density,spray,reverse,synth,table,unison,colour,bloom,decay;
 char motion; // bounce, forward, spiral, drift, draw, Euclidean, hold, reverse, rise
 const char* character;
};
inline constexpr Recipe factory[]={
 // attack and release in deciseconds. Position, spread, mix and tone in percent.
 {"Amber Linen","GGWG","VTVV",8,46,13,19,350,15,6,8,47,22,8,51,32,6,'b',"Warm velvet over slow grain swells"},
 {"Cedar Loft","GARG","TSVT",13,55,26,24,480,12,11,21,38,34,5,38,41,7,'d',"Low wood with a brushed harmonic edge"},
 {"Butter Lamp","WGGW","SVTS",4,28,8,12,204,22,3,3,72,17,12,62,23,3,'f',"Bright analogue swell with a clean centre"},
 {"Soft Focus","GGGP","VITT",23,71,36,32,625,9,17,40,23,51,13,46,44,10,'h',"Blurred clouds held close to one point"},
 {"Golden Seam","AGGW","VTIS",7,37,5,15,285,17,5,13,51,40,4,70,24,4,'r',"A thin gleam rising above the body"},
 {"Honeycomb","GMGA","TPVV",11,62,21,22,394,16,9,0,58,32,10,54,38,8,'c',"Rounded pulse through soft resonances"},
 {"Felt and Wire","MGGW","ITVT",3,42,44,17,142,28,6,7,33,18,3,48,26,4,'b',"Small felt attacks melting into a pad"},
 {"Oat Silk","GGGA","VVTI",17,78,9,41,740,8,3,24,63,9,16,34,37,12,'s',"Quiet upper partials and a wide slow breath"},
 {"Apricot Sky","RWWG","TVSV",9,54,18,10,253,20,14,11,56,62,7,74,35,5,'p',"A turning wave of bright harmonics"},
 {"Firelight","GWGM","PVST",6,39,33,14,327,14,7,30,69,24,21,44,19,4,'d',"Thick oscillators with irregular flicker"},

 {"Quartz Garden","RMAG","ITII",12,65,7,21,205,19,13,16,28,18,6,85,48,8,'p',"Soft-edged crystalline overtones"},
 {"Silver Thread","AWRG","IVIT",5,51,26,13,180,27,5,0,36,42,2,91,32,7,'f',"Fine high harmonics over a moving core"},
 {"Snowblind","SPPG","ITVI",22,86,48,36,435,13,44,65,18,13,19,73,61,12,'d',"A frost of moving spectral peaks"},
 {"Cut Crystal","MMRW","TIPI",2,36,11,9,74,36,7,0,24,25,4,82,29,4,'c',"Quick glass attack and long modal tail"},
 {"Prism Rain","PMWG","IITV",7,58,31,18,96,48,52,46,19,41,11,78,56,9,'b',"Scattered bright droplets around a sustained note"},
 {"Polar Halo","ARSR","IIII",28,104,16,48,420,9,12,25,49,7,5,79,66,14,'h',"High sine halo above suspended partials"},
 {"Opal Stair","WGRA","STIT",9,47,3,11,262,23,16,60,42,76,9,65,39,5,'r',"Wavetable glints climbing in one sweep"},
 {"Ice Chapel","MRAG","VITI",15,94,38,26,135,25,21,5,31,15,15,88,58,13,'s',"Resonant stone and a bright distant choir"},
 {"Dichroic","SRWG","PTII",6,42,23,16,208,17,11,32,40,33,24,68,30,6,'c',"Two spectral colours crossing in stereo"},
 {"First Light","GARM","TIVI",19,73,6,34,541,11,4,56,51,11,8,76,46,9,'b',"A reversed wash opening onto a pure tone"},

 {"Chapel Air","WGGA","VVIT",15,68,17,22,365,12,4,6,66,38,8,49,47,8,'b',"A close vowel choir in a broad room"},
 {"Lung Glass","RGSW","TIIV",10,62,32,27,297,18,15,23,34,21,6,72,55,8,'p',"Open breath with a glassy upper voice"},
 {"Cantor","AWMG","VTIV",4,53,9,15,164,27,5,0,53,57,3,61,42,6,'r',"A focused solo line with distant doubles"},
 {"Hushed Gallery","GSAG","TVII",26,91,39,39,643,8,22,45,29,17,19,36,59,11,'h',"Soft consonants hovering in space"},
 {"Velour Voices","WGWG","TVVT",8,38,25,16,317,19,8,11,78,46,17,45,30,5,'d',"Thick layered vowel tones"},
 {"Open Mouth","GWRM","SPVT",12,57,5,12,251,21,13,8,61,12,12,69,36,6,'f',"A saw choir moving into open vowels"},
 {"Exhale","SGGP","IVTI",19,83,49,25,494,13,38,78,22,24,10,59,49,10,'s',"A spectral sigh with reversed grain tails"},
 {"Harmonic Union","AAWG","IIVT",14,75,14,31,411,14,5,4,43,20,5,82,52,12,'c',"Stacked harmonics with gentle vowel motion"},
 {"Folding Choir","PRGR","VITV",11,49,28,19,187,34,31,36,47,53,23,64,41,7,'p',"Wide granular voices folding inward"},
 {"Vespers","RGWA","VVTI",31,117,7,56,702,7,7,30,57,32,9,42,63,14,'b',"Slow low voices beneath a fading octave"},

 {"Cello Smoke","GGMW","STVS",9,50,18,28,448,14,8,18,49,27,9,40,31,6,'b',"Dark bow pressure and warm low strings"},
 {"High Gallery","WARG","SVTT",12,68,7,16,271,23,7,0,65,34,14,81,48,9,'r',"A widening high string register"},
 {"Muted Section","GWSG","TTTV",20,41,30,38,526,11,6,22,41,66,8,32,26,5,'h',"Close muted strings with soft movement"},
 {"Rosin","MGPG","SVPT",3,32,11,10,105,38,27,12,37,17,18,70,24,4,'d',"Grain friction over a bowed attack"},
 {"Nocturne","RWGG","VSTI",18,84,42,33,582,10,11,55,46,33,6,47,58,12,'s',"Reversed string bed with a low swell"},
 {"Wide Screen","GGWA","SSVT",17,73,4,23,361,19,9,14,73,9,24,67,45,8,'p',"Expansive detuned ensemble"},
 {"Harmonic Bow","ARGM","ITSV",6,56,22,14,167,29,10,6,32,21,3,87,44,7,'c',"Thin suspended string harmonics"},
 {"Tremolo Hall","GWGR","SPTV",8,45,12,11,152,31,5,24,56,24,12,59,39,7,'e',"Tempo-linked bow pulses with room decay"},
 {"Lower Balcony","WMGG","VSPT",11,63,35,26,301,18,15,0,67,43,11,44,32,8,'f',"Warm violas beneath a resonant top line"},
 {"Final Reel","SGRW","TSSV",35,122,8,51,643,8,24,64,48,13,20,57,62,13,'r',"A very long cinematic rise"},

 {"Gravity Well","GWSG","SVTP",14,80,18,28,518,11,6,21,68,11,8,31,34,9,'b',"Low octave weight with a slow orbit"},
 {"Basalt","MGGA","PTSI",7,53,33,35,138,24,11,4,43,42,4,39,32,7,'h',"Solid resonant bass and soft harmonic dust"},
 {"Submerged","SGWG","TTIV",25,97,12,48,730,8,22,66,31,38,13,24,57,12,'d',"Muted underwater spectral movement"},
 {"Black Current","RGPG","SVPS",10,61,28,18,241,25,38,19,52,19,19,46,41,6,'p',"Dark rolling cloud and rough high edges"},
 {"Ash Planet","WWMG","PSTS",13,50,7,13,330,16,7,6,76,33,14,35,26,4,'f',"Broad low pulse and table harmonics"},
 {"Underpass","GGMR","VVSI",5,36,41,12,205,23,12,41,36,56,7,41,21,5,'e',"Syncopated underground resonance"},
 {"Iron Tide","MSGR","SSPI",23,111,4,44,207,15,19,29,42,23,18,55,64,13,'s',"Metallic undertow with a long decay"},
 {"Dark Matter","GSAG","IIVT",33,129,51,63,814,6,13,82,21,7,5,27,55,14,'h',"Stationary shadow with a soft sub voice"},
 {"Slow Engines","PWGG","PSSV",11,66,15,20,453,21,28,17,59,27,28,49,31,7,'c',"A pulsing detuned mechanical drone"},
 {"Event Horizon","RSGW","VTSI",27,102,6,59,611,10,8,33,48,61,10,37,60,12,'r',"A distant spectral mass approaching slowly"},

 {"Cassette Sun","GWGG","VTST",6,44,10,17,295,17,12,13,51,48,12,53,26,5,'b',"Soft tape drift and gently rounded highs"},
 {"Splice Garden","PGWG","ITPV",8,55,26,14,162,31,46,57,29,37,14,65,42,7,'d',"Short cuttings of reversed tape"},
 {"Old Cinema","WGRG","SVVT",17,87,8,36,531,12,8,39,63,31,6,38,47,11,'s',"Faded strings with a wavering projector tone"},
 {"Half Speed","GGWM","TPVI",22,93,46,42,766,6,13,24,38,28,17,30,37,10,'h',"Long dark grains and a lower octave"},
 {"Ribbon Choir","ARGG","VVST",13,72,17,27,393,16,10,9,53,19,15,58,40,9,'c',"Warm breathing harmonics on a worn reel"},
 {"Rewind","GPGW","TSIV",4,39,14,8,352,19,23,100,18,54,10,67,28,4,'s',"Fully reversed grains with a clear attack"},
 {"Paper Hiss","SGGP","ITTI",15,65,31,22,119,46,33,45,26,67,7,72,51,7,'p',"A thin noisy halo around smooth oscillators"},
 {"Deck Drift","WWRG","PTSV",10,47,5,11,288,23,8,4,79,77,23,43,29,5,'f',"Warping wavetable pair with analogue weight"},
 {"Faded Photograph","GGAG","TVVI",29,114,38,58,672,8,19,71,35,43,4,33,56,13,'r',"A slow exposure of blurred partials"},
 {"Capstan","MWPG","PSVT",7,56,23,16,189,29,26,35,46,34,20,49,32,6,'e',"A gently skipping mechanical rhythm"},

 {"Fireflies","PGWA","ITVI",8,48,12,17,116,46,52,17,24,31,9,81,49,7,'b',"Bright particles hovering over a soft bed"},
 {"Lichen","GPPM","VTTI",19,84,33,34,461,20,17,61,31,21,16,42,52,12,'h',"Tiny movements inside a soft fixed cloud"},
 {"Stardust","PARP","IITI",14,95,6,28,87,65,79,56,18,18,13,89,64,13,'d',"A halo of very fine octave grains"},
 {"Pebble Beach","TMGG","PITV",4,37,22,9,58,24,36,3,32,46,4,66,33,5,'f',"Rounded transient grains rolling in stereo"},
 {"Pollen","PPWG","TVVT",11,59,43,23,243,32,43,43,39,34,19,54,39,8,'c',"Thick floating grains with a velvet centre"},
 {"Meteor Trail","PRGM","SIVI",6,76,4,12,175,38,66,78,27,14,22,77,55,10,'r',"A rising field with a long sparkling tail"},
 {"Static Orchard","SPGP","IPTI",17,69,25,31,97,56,32,33,23,53,8,71,43,9,'p',"Fine spectral branches and loose pulses"},
 {"Black Sand","MPPG","TSVP",12,64,35,26,302,18,48,16,34,38,12,35,37,7,'s',"Dark granular sand and a low resonator"},
 {"Shore Birds","TPAG","ITVT",5,43,16,14,73,32,59,47,41,24,7,78,46,6,'e',"Syncopated points orbit a sustained chord"},
 {"Falling Snow","PGSG","VITI",24,116,8,54,384,17,83,89,20,11,3,50,62,14,'d',"Wide, slow, dissolving octaves"},

 {"Ebb and Flow","GGWG","VTIV",14,74,4,13,433,13,8,15,41,25,12,55,45,9,'b',"Counter-moving grain paths in four layers"},
 {"Ripples","WPGM","TIVT",5,35,18,7,177,27,18,44,43,63,6,74,33,4,'p',"Fast overlapping circular gestures"},
 {"Shelf Ice","SRGG","ITTI",23,91,37,44,580,11,16,70,33,14,9,60,59,12,'s',"A spectral sheet moving in reverse"},
 {"Kelp Forest","GMWG","VVST",11,68,23,21,344,19,24,18,54,40,15,39,36,8,'d',"Soft swaying reeds with a resonant layer"},
 {"White Water","PPGR","SITV",8,49,10,8,124,47,51,49,26,19,21,79,44,7,'f',"Rapid scans across fine grain spray"},
 {"Neap Tide","AWGG","ITVT",19,79,41,30,395,14,4,12,62,50,5,47,37,9,'h',"Subtle stationary harmonics with slow panning"},
 {"Flood Plain","GSRM","VSTP",31,128,2,57,752,7,31,63,36,24,17,57,64,13,'r',"Long unbroken swell from the start region"},
 {"Diving Bell","MRGW","IITV",9,70,15,18,153,24,11,14,38,32,4,62,52,10,'c',"Bell tone moving through darker water"},
 {"Crossing Wakes","RWWG","TPVS",12,55,7,11,256,20,17,46,57,59,23,64,28,6,'p',"Two crossing wave motions in stereo"},
 {"Night Ferry","GGSP","STVT",18,87,28,32,511,10,14,33,46,26,10,32,43,11,'b',"Dark distant tones crossing an open field"},

 {"Soft Division","GGWG","VTVT",6,41,9,12,230,17,11,4,48,26,8,55,24,5,'e',"A soft regular pulse under long grains"},
 {"Odd Hours","WGPM","PTVI",11,57,24,19,157,28,23,32,57,63,11,61,36,7,'e',"Uneven five-step accents in the high layer"},
 {"Pendulum","MGGA","ITVT",4,62,7,16,86,20,5,11,39,22,5,71,46,9,'b',"A swinging bell against held harmonics"},
 {"Neon Rain","TPWG","SITP",3,40,17,9,71,42,53,48,45,35,17,82,38,6,'e',"Short glass attacks over a pumping pad"},
 {"Clock Drift","RGGS","TVSI",15,73,34,27,394,14,10,20,31,37,14,47,45,8,'d',"Asymmetric drifting filter pulses"},
 {"Slow Relay","GMWR","VPTV",19,89,11,36,586,9,8,6,68,15,9,39,55,11,'c',"A low pulse passed between long voices"},
 {"Pinwheel","PWAG","IPTV",7,49,22,14,165,34,43,55,26,46,20,76,32,6,'p',"Rotating granular accents around a fixed pitch"},
 {"Under Glass","AGRM","IITV",9,66,13,20,209,21,16,15,42,31,3,87,50,10,'e',"A chiming clock behind clear overtones"},
 {"Machines Asleep","WSGG","STVP",22,101,41,43,655,8,19,41,61,54,18,29,39,12,'h',"Very slow pulses in a muted wash"},
 {"Shutter","TGPG","PSTV",2,31,5,6,57,29,37,67,33,20,11,64,26,4,'e',"A quick shutter over a long soft sustain"},

 {"Blue Hour","GSWA","VVTI",25,109,6,54,633,9,11,28,44,27,8,46,58,13,'b',"Four distant layers drifting apart"},
 {"Afterglow","WGRG","ITVT",18,97,16,47,477,13,5,4,62,52,12,69,50,11,'r',"A luminous slow rise with a long release"},
 {"Desert Radio","SPGW","TPIS",16,82,31,39,295,21,49,34,32,34,21,57,48,9,'d',"Thin distant transmission and grain scatter"},
 {"Permafrost","SSAG","IITI",38,138,44,73,801,6,4,51,25,12,4,71,68,14,'h',"Suspended spectral bands on a pure sine floor"},
 {"Beyond the Pines","GMWA","TVSV",13,86,18,34,324,18,13,12,55,39,14,40,44,10,'f',"A wooded low register with warm high air"},
 {"Violet Drift","RPGG","VITI",24,119,12,58,539,12,28,73,29,22,17,64,62,13,'s',"Reversing pads and faint octave particles"},
 {"Monument","MMGW","SSVT",17,93,8,29,289,17,16,5,71,19,7,35,56,12,'c',"A massive low resonator under detuned saws"},
 {"Solar Wind","PGSR","ITSV",28,124,26,61,439,22,71,39,37,45,26,81,65,14,'p',"Bright sweeping particles with spectral drift"},
 {"Quiet Earth","GGWT","TVVI",32,132,37,67,732,7,7,9,47,34,5,28,51,12,'h',"Slow close grains with a remote transient layer"},
 {"Last Light","AGRS","IVTI",43,146,3,91,849,6,18,84,41,16,11,72,69,14,'r',"An extended rise into a high fading halo"}
};
static_assert(sizeof(factory)/sizeof(Recipe)==100);
inline int lookup(const char* list,char value){
 for(int i=0;list[i];i++)if(list[i]==value)return i;
 return 0;
}
inline bool recipeLayer(int k){
 switch(k){
 case Level:case Root:case Tune:case Fine:case Enable:case Lo:case Hi:case KeyTrack:
 case Original:case SourceError:case Solo:case Start:case End:return false;
 default:return true;
 }
}
inline bool recipeMaster(int k){
 return (k>=VoiceModel&&k<=VoiceBody)||k==RecipeGain||(k>=Filter&&k<=Order)||(k>=Knobs&&k<Scenes)||(k>=Insert&&k<=Post)||k==Bloom||k==BloomTime||k==Morph||k==MotionRun||k==BlendXY;
}
inline Patch soundDesign(int index,const std::array<Spec,all>& specs){
 const auto& r=factory[std::clamp(index,0,99)];
 Patch out{};
 const int group=index/10;
 for(int i=0;i<4;i++){
  auto p=out.layer[i];
  for(int j=0;j<Count;j++)p[j]=specs[i*Count+j].value;
  int engine=lookup("GSWARMPT",r.layers[i]);
  p[Engine]=float(engine);p[OscType]=float(lookup("VSPTI",r.shapes[i]));
  p[Atk]=std::min(7.8f,.1f*r.attack*(1+.24f*i));
  p[Dec]=.67f+.035f*r.release;p[Sus]=.82f+.04f*(i%3);p[Rel]=std::min(14.9f,.1f*r.release*(1+.055f*i));
  p[Pos]=clamp(.01f*r.position+.075f*i);p[Depth]=.9f-p[Pos];
  p[Travel]=float(r.motion=='h'?0:r.motion=='d'?5:r.motion=='p'?4:r.motion=='f'?1:r.motion=='r'?7:r.motion=='s'?2:3);
  if(r.motion=='c'&&i%2){p[Pos]=.93f;p[Depth]=.01f*r.position-.93f;}
  if(r.motion=='h')p[Depth]=0;
  p[Speed]=1/(r.seconds*(1+.27f*i));p[Offset]=i*.047f;
  p[Rate]=float(r.density)*(.91f+.065f*i);
  p[Size]=std::min(980.f,r.size*(.87f+.1f*i));p[Spray]=r.spray*.01f;p[Reverse]=r.reverse*.01f;
  p[Spread]=clamp(.32f+r.unison*.018f+.065f*i);p[Shape]=clamp(.04f+r.colour*.0024f);
  p[Jitter]=(group==6?.011f:.0035f)*r.unison;
  p[Hybrid]=clamp(r.synth*.01f+std::array<float,4>{0.f,.095f,-.11f,.055f}[i],.1f,.88f);
  p[TableMix]=clamp(r.table*.01f+.044f*i);
  p[Air]=clamp((r.colour-10)*.01f+.045f*i);p[Timbre]=clamp(r.colour*.01f+.025f*(i-1));
  p[Unison]=r.unison*(.84f+.09f*i);p[Detune]=r.unison*.6f;
  p[Drift]=clamp(.11f+r.unison*.016f+(group==5?.32f:0));p[Swirl]=.33f+.11f*i;
  p[Resonance]=.84f+.001f*r.bloom;p[Stretch]=1.f+(r.colour-50)*(engine==4?.0015f:.00032f);
  p[Inertia]=r.motion=='d'?.45f:.12f;
  p[Phase]=.23f*i;p[Lfo]=std::min(1.f,(1.65f+i*.22f)/r.seconds);
  p[Wave]=r.motion=='d'?5.f:r.motion=='p'?7.f:0.f;p[Chaos]=.12f+.002f*r.spray;
  p[Steps]=float(7+3*i);p[Chance]=1;
  for(int j=0;j<points;j++){
   float t=j/31.f;
   p[Curve+j]=clamp(.5f+.34f*sine(t+.25f*i)+.15f*sine((2+i)*t+.1f));
  }
  for(int k=0;k<bands;k++){
   float high=k/15.f;
   p[Mask+k]=clamp(1+(.01f*r.colour-.55f)*high,.35f,1.4f);
   if((group==1||group==9)&&k>9)p[BandRate+k]=(i%2?-.28f:.19f);
   if(group==9&&k<4)p[BandRate+k]=0;
  }
  auto route=[&](int slot,int src,int dst,float depth){p[Routes+slot*3]=float(src);p[Routes+slot*3+1]=float(dst);p[Routes+slot*3+2]=depth;};
  route(0,0,11,.035f+.001f*r.bloom);
  route(1,0,9,(i%2?-1:1)*(.038f+.001f*r.spray));
  route(2,3,11,.17f);route(3,5,5,.25f);
  if(group==0){p[Oct]=i==3&&r.colour<50?-1:0;route(2,3,1,.21f);}
  if(group==1){p[Oct]=i==2?1:0;p[Stretch]+=.013f;if(i==3)route(3,5,17,.17f);}
  if(group==2){p[Oct]=i==3?1:0;p[Noise]=.022f+.0008f*r.spray;route(1,0,11,.087f);}
  if(group==3){p[Oct]=i==0&&r.colour<58?-1:i==3?1:0;route(3,5,11,.21f);}
  if(group==4){p[Oct]=i<2?-1:0;p[Air]*=.71f;p[Pan]*=.51f;}
  if(group==5){p[Noise]=.026f;route(1,0,10,.0055f);p[Drift]=.72f;}
  if(group==6){p[Spread]=.93f;route(2,3,3,.27f);p[Oct]=i==3?1:0;}
  if(group==7){route(1,0,9,i%2?-.26f:.26f);p[Spread]=.79f;}
  if(group==8||r.motion=='e'){
   p[Sync]=1;p[Speed]=1.f/(16+8*i);p[Wave]=r.motion=='e'?6:0;
   p[Lfo]=std::array<float,4>{.25f,.125f,.25f,.0625f}[i]*(r.seconds<12?2:1);
   p[Steps]=float(std::array<int,4>{8,5,12,16}[i]);p[Pulses]=float(std::array<int,4>{3,2,5,7}[i]);
   route(0,0,8,i%2?-.19f:.16f);route(1,0,11,.12f);
  }
  if(group==9){p[Oct]=i==2?1:0;route(0,0,11,.14f);p[Inertia]=.35f;}
 }
 auto g=out.main;
 for(int k=0;k<Total;k++)g[k]=specs[4*Count+k].value;
 g[Bloom]=.01f*r.bloom;g[BloomTime]=float(r.decay);
 g[Chorus]=clamp(.035f+.009f*r.unison);g[Width]=group==4?.93f:1.035f+.004f*r.unison;
 g[Room]=.0021f*r.bloom;g[DiffuseTail]=.55f+.004f*r.bloom;
 g[Diffusion]=.003f*r.bloom;
 switch(group){
 case 0:g[SplitDrive]=.082f;g[Chorus]+=.11f;break;
 case 1:g[Shimmer]=.19f+.002f*r.bloom;g[Delay]=.17f;break;
 case 2:g[Formant]=.19f+r.colour*.003f;g[Vowel]=clamp(.01f*r.position+.004f*r.colour);g[Chorus]+=.17f;break;
 case 3:g[Chorus]+=.23f;g[Wow]=.08f;g[Shimmer]=.115f;break;
 case 4:g[SplitDrive]=.17f;g[Filter]=1;g[Cutoff]=750+49.f*r.colour;g[Q]=.19f;break;
 case 5:g[Wow]=.21f+.009f*r.unison;g[Wobble]=.08f+.011f*r.spray;g[SplitDrive]=.105f;g[Delay]=.235f;break;
 case 6:g[Delay]=.34f;g[Shimmer]=.155f;g[Diffusion]=.29f;break;
 case 7:g[Phaser]=.24f;g[Sweep]=1.9f/r.seconds;g[Chorus]=.25f;break;
 case 8:g[Delay]=.43f;g[Phaser]=.12f;g[Sweep]=.21f;break;
 case 9:g[Shimmer]=.17f;g[Diffusion]=.38f;g[Chorus]=.18f;break;
 }
 static constexpr float trim[100]={0.864f,0.896f,0.944f,0.800f,0.870f,0.922f,0.802f,0.916f,0.968f,0.838f,0.926f,0.831f,0.818f,0.999f,0.909f,0.938f,0.976f,0.847f,0.867f,0.929f,1.263f,1.177f,1.359f,1.164f,1.109f,1.265f,1.047f,1.197f,1.054f,1.370f,1.036f,1.055f,1.139f,0.847f,0.965f,0.917f,1.065f,0.975f,0.976f,1.048f,1.016f,0.941f,1.013f,0.911f,0.874f,0.894f,0.893f,0.949f,0.800f,1.011f,1.086f,1.107f,1.294f,1.347f,1.133f,1.020f,1.032f,1.246f,1.217f,1.103f,0.961f,0.989f,0.800f,1.059f,0.936f,0.935f,0.913f,0.916f,0.933f,0.883f,0.842f,1.021f,0.919f,0.976f,0.800f,1.024f,1.089f,0.999f,0.977f,0.951f,0.913f,1.046f,0.884f,0.949f,0.907f,1.066f,0.801f,1.016f,0.935f,0.922f,1.210f,1.018f,1.069f,0.989f,1.125f,0.832f,1.275f,0.936f,1.338f,0.812f};
 g[RecipeGain]=trim[index];
 return out;
}
}
