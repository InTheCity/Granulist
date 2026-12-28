#pragma once
#include "Controls.h"
namespace studio {
inline constexpr const char* families[]={
 "Warm currents","Glass & light","Choir & breath","Film strings","Low orbit",
 "Tape & memory","Particle fields","Tidal motion","Clockwork","Long horizons",
 "Sunlit silk","Prism pads","Vowel clouds","Chamber bows","Moving water","Memory pads","Deep earth","High altitude","Resonant metal","Endless dusk"};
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
 {"Last Light","AGRS","IVTI",43,146,3,91,849,6,18,84,41,16,11,72,69,14,'r',"An extended rise into a high fading halo"},
 {"Sunlit Veil","GWGS","VTSV",12,62,11,21,290,9,14,13,73,13,9,62,38,6,'b',"Slow strings open into a luminous upper octave"},
 {"Mulberry","GAGW","STVI",22,79,17,37,395,14,10,42,61,54,7,36,53,8,'p',"Soft reed centre and a dusky stereo wash"},
 {"Porcelain Air","SWAG","VITP",17,78,6,29,356,19,13,7,67,28,5,65,61,9,'c',"Vocal harmonics shimmer above a quiet bed"},
 {"Satin Tide","WGSG","ITVT",29,83,23,43,449,12,19,24,81,23,14,54,46,7,'d',"Long saw swells pass between the edges"},
 {"Nectar Glow","GWRG","TVIS",8,60,29,17,302,17,9,4,65,17,4,42,43,7,'b',"Warm FM bloom settles into soft triangles"},
 {"Soft Focus Lake","GPGS","IPTV",19,78,14,32,401,10,16,17,57,30,17,49,56,8,'p',"Wide layers breathe in opposing pairs"},
 {"Peach Glass","AWSG","PVST",24,78,9,24,362,15,18,58,72,45,6,58,46,7,'c',"A high formant rises through the middle"},
 {"Milkweed","WGGW","SSVT",11,59,18,31,413,20,15,9,85,32,11,39,35,6,'b',"Airy pulses over a warm octave below"},
 {"The Long Room","SGAG","TVVI",36,102,26,54,560,13,10,33,69,43,8,44,70,10,'b',"A quiet bowed tone with an extended tail"},
 {"Daybreak","MWGG","VSTT",13,68,7,26,401,18,16,22,58,12,10,68,49,7,'d',"Bell colour melting into bright strings"},
 {"Crystal Rain","PGMW","VTSV",7,66,11,18,272,10,14,13,55,25,6,74,57,8,'b',"Fine particles behind a silver FM crest"},
 {"Lightwell","MWGS","STVI",16,80,17,33,371,15,11,42,78,20,3,63,66,9,'p',"Bell overtones linger in a deep room"},
 {"Thin Ice","AASG","VITP",27,83,6,39,416,20,12,7,64,39,5,76,51,8,'c',"High drifting partials on a still centre"},
 {"Quartz Lace","SGWG","ITVT",18,70,23,23,329,13,21,24,83,51,8,82,42,7,'d',"Two bright sidebands trade places"},
 {"Blue Vessel","MRGW","TVIS",5,63,29,41,446,18,9,4,70,26,4,51,55,8,'b',"A hollow struck edge folds into a sine"},
 {"Raindrop Lens","PGWA","IPTV",13,68,14,16,305,11,20,17,58,50,11,69,48,7,'p',"Glass fragments orbit a focused overtone"},
 {"Lustre","WSGP","PVST",19,73,9,30,398,16,12,58,72,49,13,62,47,7,'c',"Gentle pulse choir with a glint above"},
 {"Moon Dial","WGMG","SSVT",34,100,18,52,539,9,18,9,68,60,7,67,71,10,'b',"Slow metallic rise into a long diffusion"},
 {"Iridescent","SRGP","TVVI",21,78,26,27,398,14,19,33,60,20,9,82,52,8,'b',"Moving upper partials echo the recording"},
 {"Clear Hours","WWGS","VSTT",11,72,7,45,515,19,12,22,88,61,2,56,61,9,'d',"Pure FM centre with widely spaced echoes"},
 {"Open Air","SGAG","VTSV",17,74,11,34,368,11,13,13,71,65,8,53,53,8,'b',"A slow open vowel over a velvet floor"},
 {"Murmuration","GSPS","STVI",29,92,17,22,305,16,20,42,52,65,12,47,64,9,'p',"Breathy grains wrap a shifting choir"},
 {"Honey Choir","AWGG","VITP",13,67,6,32,374,9,10,7,79,66,9,42,47,7,'c',"Close harmony texture with low warmth"},
 {"Oriel","RASG","ITVT",23,84,23,45,461,14,18,24,76,34,4,65,60,9,'d',"Narrow vowel sweeps upwards into air"},
 {"Quiet Mouths","GGWS","TVIS",10,61,29,51,506,19,12,4,68,65,7,29,41,7,'b',"Round throaty overtones and soft noise"},
 {"Solace","SWAG","IPTV",26,86,14,37,431,12,15,17,83,19,5,38,58,8,'p',"Slow modulated sine voices breathe together"},
 {"Glass Chapel","ASWG","PVST",32,99,9,57,560,17,11,58,62,59,10,72,73,10,'c',"Bright head voice with a hanging tail"},
 {"Hushed Hall","SGGW","SSVT",20,79,18,26,383,10,16,9,64,39,15,46,56,8,'b',"Whispered pulses drift into unison"},
 {"Breath Marks","GPRA","TVVI",9,62,26,19,350,15,21,33,57,59,6,60,44,7,'b',"Soft vowel waves cross the stereo field"},
 {"Evening Mass","AGSS","VSTT",38,102,7,48,533,20,15,22,82,45,3,40,67,9,'d',"Low choir slowly opens into a halo"},
 {"Bow Pressure","GGRS","VTSV",6,52,11,15,254,12,11,13,71,12,7,61,31,6,'b',"Dry strings with a textured front edge"},
 {"Amber Quartet","AGWG","STVI",14,69,17,25,323,17,14,42,82,66,11,48,48,7,'p',"Four staggered bows with soft vibrato"},
 {"Spun Silver","WSGA","VITP",18,75,6,38,410,10,17,7,59,33,4,70,53,8,'c',"A high solo line in a bed of grains"},
 {"Viola Mist","GRGW","ITVT",22,81,23,36,407,15,13,24,75,64,14,34,57,8,'d',"Darker middle register with velvet edges"},
 {"Small Orchestra","WASG","TVIS",26,88,29,29,374,20,16,4,78,38,10,63,62,9,'b',"Wide octave stack with a measured rise"},
 {"Paper Bow","GPGG","IPTV",9,58,14,17,311,13,19,17,54,33,6,52,37,6,'p',"Reedy pulse layers grazed by noise"},
 {"Understudy","RGAG","PVST",30,82,9,46,494,18,11,58,68,26,5,39,43,7,'c',"Cello-like low partials unfold slowly"},
 {"Red Curtain","WGWS","SSVT",16,76,18,33,425,11,12,9,86,50,19,57,59,8,'b',"Wide warm saws fall into soft echoes"},
 {"Silken Wire","SGRG","TVVI",12,66,26,22,368,16,14,33,63,53,9,54,46,7,'b',"Subtle metallic sheen over bowed samples"},
 {"After the Hall","SGAW","VSTT",37,103,7,56,581,9,17,22,67,50,13,45,70,10,'d',"Long tails blend the edges of each bow"},
 {"Salt Mirror","WGPS","VTSV",15,70,11,24,308,13,17,13,68,70,4,58,49,7,'b',"Slow FM ripples under a clear top"},
 {"Two Rivers","GRSG","STVI",19,77,17,31,359,18,20,42,61,69,8,51,54,8,'p',"Opposing scans under a liquid formant"},
 {"Drift Net","GPGW","VITP",22,73,6,41,428,11,17,7,55,68,14,44,40,7,'c',"Suspended grains sweep in a wide arc"},
 {"Low Tide","GWGG","ITVT",33,96,23,50,491,16,13,24,80,63,3,33,65,9,'d',"Round low sine swells with a long wake"},
 {"Foam Light","PASG","TVIS",8,68,29,16,296,9,18,4,48,52,11,77,59,8,'b',"Short bright grain clouds float apart"},
 {"Rain Basin","MGWP","IPTV",13,73,14,21,335,14,22,17,60,47,7,66,58,8,'p',"Bell ripples pass between the speakers"},
 {"Sea Fan","WSRG","PVST",17,73,9,27,380,19,19,58,76,43,17,56,51,8,'c',"Broad pulse waves bend around a centre"},
 {"Undertow","SGAG","SSVT",25,79,18,39,461,12,16,9,71,29,6,36,47,7,'b',"A darker rising band beneath the wash"},
 {"Falling Sun","AGSG","TVVI",21,86,26,36,452,17,14,33,74,72,9,73,68,9,'b',"FM glints leave diffuse trails"},
 {"Open Channel","GWSW","VSTT",31,92,7,55,575,10,12,22,83,53,12,48,60,9,'d',"Two slow string currents meet in the middle"},
 {"Ribbon Loop","WGGW","VTSV",11,65,11,21,290,14,17,52,76,56,15,44,46,7,'b',"Worn tape colour and loose ensemble pitch"},
 {"Faded Print","GSGR","STVI",20,79,17,33,371,19,13,56,56,50,9,32,57,8,'p',"Dark pulses bloom behind the recording"},
 {"Dust Projector","PGGW","VITP",9,60,6,18,290,12,19,60,65,24,6,61,41,7,'c',"Glassy dust over a warm FM core"},
 {"Yesterday Blue","SAGG","ITVT",24,84,23,39,425,17,15,64,69,18,10,49,58,8,'d',"A wistful middle band slips in and out"},
 {"Soft Relay","WGWG","TVIS",14,64,29,26,356,10,18,68,84,43,18,68,39,6,'b',"Bright saws with a gentle pitch wander"},
 {"Dusty Reels","GRWG","IPTV",32,95,14,53,527,15,11,72,72,19,8,38,65,9,'p',"Soft low octaves with a long tape trail"},
 {"Slide Film","GSPA","PVST",16,73,9,29,392,20,20,76,52,50,5,63,53,8,'c',"Reversed flecks orbit a resonant vowel"},
 {"Faint Signal","GSGW","SSVT",26,88,18,45,497,13,10,80,80,34,3,41,62,9,'b',"FM edges dissolve into low noise"},
 {"Cinema Foyer","AGSW","TVVI",18,76,26,36,452,18,14,84,78,54,13,55,55,8,'b',"Broad bowed chords through gentle flutter"},
 {"Last Summer","RGWG","VSTT",34,100,7,48,533,11,17,88,61,51,7,46,71,10,'d',"Warm middle partials gradually thin out"},
 {"Basalt Column","WGRG","VTSV",17,67,11,49,458,15,11,13,82,43,6,31,39,9,'b',"Centred low brass with a slow beating edge"},
 {"Mantle","AGGS","STVI",38,97,17,74,617,20,17,42,71,46,4,28,56,11,'p',"Overlapping partials surge below the surface"},
 {"Core Shadow","WGSG","VITP",24,79,6,65,572,13,10,7,86,48,2,24,48,10,'c',"FM bass with a restrained higher shadow"},
 {"Iron Root","GWWG","ITVT",11,59,23,43,449,18,14,24,75,67,10,37,35,9,'d',"Low pulse oscillators grind gently together"},
 {"Buried River","GSRG","TVIS",31,92,29,58,548,11,20,4,56,17,8,42,60,12,'b',"A wandering vowel emerges from deep grains"},
 {"Fault Plane","AGWG","IPTV",43,100,14,82,701,16,13,17,80,27,15,46,52,11,'p',"Detuned saws open slowly across the floor"},
 {"Oil Black","WWAG","PVST",20,71,9,93,776,9,8,58,90,66,3,18,41,10,'c',"Dark sine layers in a narrow field"},
 {"Stone Choir","SAMG","SSVT",35,99,18,71,653,14,15,9,66,28,7,35,67,12,'b',"Low harmonics breathe through a cavity"},
 {"Tectonic","GGSR","TVVI",27,80,26,53,554,19,18,33,51,24,11,25,44,10,'b',"Long grains grind against a steady octave"},
 {"Ember Core","GRWG","VSTT",45,104,7,88,773,12,14,22,74,46,5,41,57,11,'d',"Warm slow FM pulses in the lowest band"},
 {"Cirrus Veil","SAGP","VTSV",27,90,11,68,572,16,11,13,66,22,6,71,64,12,'b',"High airy partials hang over a thin bed"},
 {"Slow Comet","WGSG","STVI",35,102,17,75,623,9,14,42,78,22,8,65,72,13,'p',"Wide FM tail with a soft bright edge"},
 {"White Distance","SWAG","VITP",41,106,6,91,728,14,10,7,70,21,14,58,69,12,'c',"Remote strings with a shimmering crown"},
 {"Above Snow","AGWS","ITVT",19,79,23,57,533,19,17,24,83,49,3,80,58,11,'d',"Clear singing centre with icy upper air"},
 {"Sky Lantern","MWGG","TVIS",24,86,29,49,494,12,16,4,72,28,4,53,62,12,'b',"Sine body and a drifting second halo"},
 {"Cold Corona","RPSG","IPTV",36,104,14,78,677,17,19,17,57,56,9,75,74,13,'p',"High moving bands surround a quiet core"},
 {"Air Current","WGSG","PVST",15,72,9,46,494,10,18,58,80,50,17,63,53,11,'c',"Broad pulse drone with slow side motion"},
 {"Halo Dust","PGMS","SSVT",22,86,18,61,593,15,12,9,53,71,7,78,66,12,'b',"Bright granules behind soft FM chimes"},
 {"Zenith","ASGA","TVVI",46,115,26,94,800,20,15,33,76,66,5,67,76,13,'b',"A thin formant rises into a long tail"},
 {"Night Flight","GSWW","VSTT",32,93,7,83,743,13,13,22,85,50,10,45,61,12,'d',"Mellow strings gliding above the clouds"},
 {"Singing Bowl","MGWA","VTSV",12,75,11,44,428,17,13,13,70,12,3,61,64,12,'b',"Bell partials soften into a long ring"},
 {"Copper Veins","MRGG","STVI",25,84,17,62,545,10,17,42,58,66,8,48,56,11,'p',"Warm metal glows beneath a resonant band"},
 {"Temple Wire","WMGS","VITP",29,84,6,79,656,15,15,7,84,39,2,76,48,10,'c',"Narrow bright sidebands shift very slowly"},
 {"Distant Gong","MAGG","ITVT",8,75,23,71,617,20,10,24,61,65,5,35,72,13,'d',"Deep muted strike with lingering colour"},
 {"Mercury Pool","SGMR","TVIS",32,93,29,53,518,13,21,4,54,44,10,69,60,12,'b',"Liquid formants fold over modal grains"},
 {"Glass Pendulum","MWGM","IPTV",21,84,14,46,485,18,20,17,76,48,6,67,65,12,'p',"Two bell tones sway in contrary motion"},
 {"Brass Rail","GMRW","PVST",17,70,9,59,572,11,12,58,73,40,12,53,45,10,'c',"Wide sustained brass with a rubbed edge"},
 {"Blue Steel","SWAG","SSVT",39,99,18,88,755,16,15,9,81,50,4,57,59,11,'b',"High FM sheen over a dark steady body"},
 {"Resonant Arch","AMGS","TVVI",34,100,26,72,668,9,18,33,68,61,7,62,70,13,'b',"A slow harmonic wave moves up the stack"},
 {"Last Bell","MMWG","VSTT",42,110,7,96,815,14,11,22,60,49,3,44,75,13,'d',"Sparse modal echoes dissolve into silence on release"},
 {"Hour Blue","GWSG","VTSV",32,95,11,84,668,18,10,13,76,55,9,43,64,12,'b',"Soft saws breathe at widely spaced rates"},
 {"Twilight Field","SGRA","STVI",39,104,17,99,767,11,16,42,63,70,6,52,68,12,'p',"Faint vowel sounds pass through the centre"},
 {"Night Orchard","GWGS","VITP",26,86,6,73,620,16,14,7,66,61,5,37,58,11,'c',"Mellow FM shimmer behind deep grains"},
 {"Tidal Lock","WGAG","ITVT",21,78,23,69,605,9,17,24,85,60,12,30,52,11,'d',"Steady low pulse against a wandering top"},
 {"Dusk Bloom","AWGS","TVIS",44,111,29,89,734,14,18,4,77,34,8,59,73,13,'b',"Slow open harmonics with a rising crown"},
 {"Deep Window","WWRG","IPTV",37,99,14,97,791,19,9,17,81,69,2,27,63,12,'p',"A quiet wavetable drone in a dark room"},
 {"Still Forest","GGSP","PVST",28,86,9,66,614,12,15,58,56,34,15,47,55,11,'c',"Warm string noise with a slow stereo sway"},
 {"Lunar Haze","MSWG","SSVT",40,109,18,92,779,17,12,9,70,48,4,55,76,13,'b',"Soft bell overtones sink into the distance"},
 {"After Midnight","GRSG","TVVI",31,92,26,81,722,10,14,33,68,32,7,33,60,12,'b',"Very low formants move through soft air"},
 {"Until Morning","ASWG","VSTT",47,115,7,101,815,15,18,22,79,65,13,60,77,13,'d',"A long octave sunrise with deep diffusion"},
};
inline constexpr int soundCount=sizeof(factory)/sizeof(Recipe);
static_assert(soundCount==200);
struct VoiceDesign {int model,contour,motion;};
inline constexpr VoiceDesign designs[]={
  {1,43,54},
  {1,69,32},
  {2,61,47},
  {1,11,78},
  {3,33,28},
  {1,48,63},
  {2,78,70},
  {1,81,57},
  {1,24,32},
  {3,18,62},
  {3,48,54},
  {3,12,36},
  {2,92,44},
  {3,72,86},
  {3,84,27},
  {2,58,84},
  {1,74,41},
  {3,59,70},
  {2,71,79},
  {3,30,43},
  {2,42,47},
  {2,61,81},
  {1,34,34},
  {2,79,72},
  {2,25,40},
  {3,14,57},
  {2,68,36},
  {1,89,63},
  {2,50,88},
  {2,37,55},
  {1,12,35},
  {1,32,54},
  {2,77,65},
  {1,54,47},
  {1,26,62},
  {1,83,78},
  {2,21,38},
  {1,8,41},
  {3,45,50},
  {1,47,67},
  {3,18,65},
  {2,56,83},
  {1,67,69},
  {3,38,47},
  {2,85,74},
  {3,66,90},
  {1,86,77},
  {2,17,64},
  {3,54,51},
  {1,22,43},
  {1,27,66},
  {1,81,45},
  {3,41,76},
  {2,46,58},
  {1,14,73},
  {1,48,38},
  {2,74,84},
  {3,77,34},
  {1,37,51},
  {2,29,69},
  {1,17,39},
  {2,24,67},
  {3,71,32},
  {1,87,53},
  {2,48,80},
  {1,9,46},
  {3,30,23},
  {2,34,59},
  {1,57,73},
  {3,12,54},
  {2,84,37},
  {3,44,50},
  {1,21,34},
  {2,62,66},
  {3,24,62},
  {2,95,77},
  {1,77,74},
  {3,68,43},
  {2,71,58},
  {1,38,47},
  {3,19,45},
  {2,47,68},
  {3,88,57},
  {3,57,31},
  {2,75,87},
  {3,37,82},
  {1,14,42},
  {3,72,59},
  {2,61,73},
  {3,29,38},
  {1,20,33},
  {2,51,61},
  {3,36,52},
  {1,78,65},
  {2,69,71},
  {3,62,26},
  {1,46,58},
  {3,23,41},
  {2,18,54},
  {1,31,72},
};
static_assert(sizeof(designs)/sizeof(VoiceDesign)==soundCount-100);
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
 return (k>=Living&&k<Total)||(k>=VoiceModel&&k<=VoiceBody)||k==RecipeGain||(k>=Filter&&k<=Order)||(k>=Knobs&&k<Scenes)||(k>=Insert&&k<=Post)||k==Bloom||k==BloomTime||k==Morph||k==MotionRun||k==BlendXY;
}
// Each row scores the four sources independently. The last field is the
// preferred playing style. The first 100 and second 100 keep their 3.0 layers.
struct Arrangement31 {const char* voices;int feel;};
inline constexpr Arrangement31 arrangement[]={
  {"5297",1}, // 1  Amber Linen
  {"A965",1}, // 2  Cedar Loft
  {"845A",1}, // 3  Butter Lamp
  {"9750",0}, // 4  Soft Focus
  {"6527",1}, // 5  Golden Seam
  {"758A",1}, // 6  Honeycomb
  {"9645",1}, // 7  Felt and Wire
  {"9573",1}, // 8  Oat Silk
  {"5378",1}, // 9  Apricot Sky
  {"4695",0}, // 10  Firelight
  {"6743",1}, // 11  Quartz Garden
  {"7568",1}, // 12  Silver Thread
  {"5397",0}, // 13  Snowblind
  {"4687",3}, // 14  Cut Crystal
  {"475A",1}, // 15  Prism Rain
  {"7563",0}, // 16  Polar Halo
  {"864A",1}, // 17  Opal Stair
  {"6379",0}, // 18  Ice Chapel
  {"4783",1}, // 19  Dichroic
  {"6593",1}, // 20  First Light
  {"9735",0}, // 21  Chapel Air
  {"3679",1}, // 22  Lung Glass
  {"7369",1}, // 23  Cantor
  {"9573",0}, // 24  Hushed Gallery
  {"5927",1}, // 25  Velour Voices
  {"7389",1}, // 26  Open Mouth
  {"9793",0}, // 27  Exhale
  {"375A",1}, // 28  Harmonic Union
  {"9753",1}, // 29  Folding Choir
  {"6795",0}, // 30  Vespers
  {"6952",1}, // 31  Cello Smoke
  {"7536",1}, // 32  High Gallery
  {"2957",1}, // 33  Muted Section
  {"9672",3}, // 34  Rosin
  {"5A69",0}, // 35  Nocturne
  {"5253",1}, // 36  Wide Screen
  {"7693",1}, // 37  Harmonic Bow
  {"8527",1}, // 38  Tremolo Hall
  {"6297",0}, // 39  Lower Balcony
  {"2569",0}, // 40  Final Reel
  {"A875",0}, // 41  Gravity Well
  {"6785",0}, // 42  Basalt
  {"975A",0}, // 43  Submerged
  {"857A",1}, // 44  Black Current
  {"7A69",0}, // 45  Ash Planet
  {"6895",2}, // 46  Underpass
  {"4765",1}, // 47  Iron Tide
  {"A978",0}, // 48  Dark Matter
  {"8254",0}, // 49  Slow Engines
  {"5679",0}, // 50  Event Horizon
  {"2A97",1}, // 51  Cassette Sun
  {"57A8",3}, // 52  Splice Garden
  {"8297",1}, // 53  Old Cinema
  {"85A7",0}, // 54  Half Speed
  {"7593",1}, // 55  Ribbon Choir
  {"A798",2}, // 56  Rewind
  {"9587",3}, // 57  Paper Hiss
  {"8259",1}, // 58  Deck Drift
  {"5379",0}, // 59  Faded Photograph
  {"8A52",1}, // 60  Capstan
  {"6497",3}, // 61  Fireflies
  {"9765",1}, // 62  Lichen
  {"A567",1}, // 63  Stardust
  {"689A",3}, // 64  Pebble Beach
  {"97A3",1}, // 65  Pollen
  {"4657",2}, // 66  Meteor Trail
  {"847A",1}, // 67  Static Orchard
  {"79A5",0}, // 68  Black Sand
  {"6948",1}, // 69  Shore Birds
  {"9537",0}, // 70  Falling Snow
  {"5789",1}, // 71  Ebb and Flow
  {"8A76",3}, // 72  Ripples
  {"6753",0}, // 73  Shelf Ice
  {"978A",1}, // 74  Kelp Forest
  {"5849",1}, // 75  White Water
  {"3879",0}, // 76  Neap Tide
  {"A759",1}, // 77  Flood Plain
  {"6A79",1}, // 78  Diving Bell
  {"8576",1}, // 79  Crossing Wakes
  {"9A58",0}, // 80  Night Ferry
  {"8A57",3}, // 81  Soft Division
  {"4A86",4}, // 82  Odd Hours
  {"67A8",1}, // 83  Pendulum
  {"A458",3}, // 84  Neon Rain
  {"78A5",1}, // 85  Clock Drift
  {"82A9",2}, // 86  Slow Relay
  {"A687",4}, // 87  Pinwheel
  {"764A",3}, // 88  Under Glass
  {"9A80",0}, // 89  Machines Asleep
  {"86A4",5}, // 90  Shutter
  {"5937",0}, // 91  Blue Hour
  {"7562",0}, // 92  Afterglow
  {"A789",0}, // 93  Desert Radio
  {"76A3",0}, // 94  Permafrost
  {"795A",0}, // 95  Beyond the Pines
  {"9754",0}, // 96  Violet Drift
  {"6A57",0}, // 97  Monument
  {"5649",0}, // 98  Solar Wind
  {"9768",0}, // 99  Quiet Earth
  {"A539",0}, // 100  Last Light
  {"5792",1}, // 101  Sunlit Veil
  {"A829",1}, // 102  Mulberry
  {"7369",1}, // 103  Porcelain Air
  {"5285",1}, // 104  Satin Tide
  {"4A79",1}, // 105  Nectar Glow
  {"9572",0}, // 106  Soft Focus Lake
  {"376A",1}, // 107  Peach Glass
  {"825A",1}, // 108  Milkweed
  {"6597",0}, // 109  The Long Room
  {"4563",1}, // 110  Daybreak
  {"A674",1}, // 111  Crystal Rain
  {"64A3",1}, // 112  Lightwell
  {"7368",0}, // 113  Thin Ice
  {"A487",1}, // 114  Quartz Lace
  {"6A97",3}, // 115  Blue Vessel
  {"376A",1}, // 116  Raindrop Lens
  {"2586",1}, // 117  Lustre
  {"4765",0}, // 118  Moon Dial
  {"7369",1}, // 119  Iridescent
  {"A478",1}, // 120  Clear Hours
  {"9375",1}, // 121  Open Air
  {"7953",0}, // 122  Murmuration
  {"5972",1}, // 123  Honey Choir
  {"3679",1}, // 124  Oriel
  {"9783",0}, // 125  Quiet Mouths
  {"4973",1}, // 126  Solace
  {"6375",0}, // 127  Glass Chapel
  {"9582",1}, // 128  Hushed Hall
  {"7963",1}, // 129  Breath Marks
  {"6735",0}, // 130  Evening Mass
  {"2659",3}, // 131  Bow Pressure
  {"5276",1}, // 132  Amber Quartet
  {"3967",1}, // 133  Spun Silver
  {"5A79",1}, // 134  Viola Mist
  {"2576",1}, // 135  Small Orchestra
  {"9865",3}, // 136  Paper Bow
  {"79A6",1}, // 137  Understudy
  {"52A8",1}, // 138  Red Curtain
  {"6479",1}, // 139  Silken Wire
  {"7625",0}, // 140  After the Hall
  {"487A",1}, // 141  Salt Mirror
  {"7538",1}, // 142  Two Rivers
  {"9852",1}, // 143  Drift Net
  {"A957",0}, // 144  Low Tide
  {"6793",3}, // 145  Foam Light
  {"6A84",1}, // 146  Rain Basin
  {"5287",1}, // 147  Sea Fan
  {"37A9",1}, // 148  Undertow
  {"4756",1}, // 149  Falling Sun
  {"5728",0}, // 150  Open Channel
  {"8527",1}, // 151  Ribbon Loop
  {"279A",1}, // 152  Faded Print
  {"A967",3}, // 153  Dust Projector
  {"7395",0}, // 154  Yesterday Blue
  {"285A",1}, // 155  Soft Relay
  {"8597",0}, // 156  Dusty Reels
  {"7938",1}, // 157  Slide Film
  {"49A7",0}, // 158  Faint Signal
  {"6527",1}, // 159  Cinema Foyer
  {"3759",0}, // 160  Last Summer
  {"8675",0}, // 161  Basalt Column
  {"A769",0}, // 162  Mantle
  {"4A78",0}, // 163  Core Shadow
  {"2856",0}, // 164  Iron Root
  {"7968",0}, // 165  Buried River
  {"5A78",0}, // 166  Fault Plane
  {"AA97",0}, // 167  Oil Black
  {"6379",0}, // 168  Stone Choir
  {"975A",0}, // 169  Tectonic
  {"478A",0}, // 170  Ember Core
  {"3795",0}, // 171  Cirrus Veil
  {"A456",0}, // 172  Slow Comet
  {"5379",0}, // 173  White Distance
  {"7638",0}, // 174  Above Snow
  {"4A69",0}, // 175  Sky Lantern
  {"3786",0}, // 176  Cold Corona
  {"2598",0}, // 177  Air Current
  {"649A",0}, // 178  Halo Dust
  {"7365",0}, // 179  Zenith
  {"5A29",0}, // 180  Night Flight
  {"6A47",0}, // 181  Singing Bowl
  {"7689",0}, // 182  Copper Veins
  {"46A3",0}, // 183  Temple Wire
  {"A679",0}, // 184  Distant Gong
  {"3768",0}, // 185  Mercury Pool
  {"6A48",0}, // 186  Glass Pendulum
  {"265A",0}, // 187  Brass Rail
  {"A487",0}, // 188  Blue Steel
  {"367A",0}, // 189  Resonant Arch
  {"649A",0}, // 190  Last Bell
  {"529A",0}, // 191  Hour Blue
  {"7935",0}, // 192  Twilight Field
  {"A495",0}, // 193  Night Orchard
  {"8527",0}, // 194  Tidal Lock
  {"3567",0}, // 195  Dusk Bloom
  {"47A9",0}, // 196  Deep Window
  {"9257",0}, // 197  Still Forest
  {"6453",0}, // 198  Lunar Haze
  {"3A97",0}, // 199  After Midnight
  {"5792",0}, // 200  Until Morning
};
static_assert(sizeof(arrangement)/sizeof(Arrangement31)==soundCount);
inline int arrangementVoice(int index,int lane){
 char ch=arrangement[index].voices[lane];return ch=='A'?10:ch-'0';
}
inline float handoffFor(int index){
 const auto& r=factory[index];
 return arrangement[index].feel==2?.23f:clamp(.22f+.0048f*r.release+.005f*r.attack,.27f,1.12f);
}
inline void orchestrate(Patch& out,int index){
 const auto& r=factory[index];auto g=out.main;
 float warmth=.01f*r.colour;
 bool drone=arrangement[index].feel==0;
 g[Living]=clamp(.19f+.005f*r.bloom+.007f*r.unison+(drone?.12f:0.f),.24f,.91f);
 g[LifeTime]=clamp(r.seconds*(drone?1.43f:1.05f)+.21f*r.release,12.f,204.f);
 constexpr float ratios[]={.5f,1,1.5f,2,2.5f,3,4,1.005f,2.01f,3.5f};
 for(int i=0;i<4;i++){
  int model=arrangementVoice(index,i);
  auto v=g+LocalStart+i*LocalCount;
  float bias=std::array<float,4>{-.09f,.03f,.16f,-.015f}[i];
  float contour=.01f*((r.position+19*i+2*r.unison+r.spray)%91+4);
  float activity=.14f+.0085f*((r.reverse+11*i+2*r.unison+r.bloom)%86);
  v[LocalVoice]=float(model);
  v[LocalBlend]=clamp(.73f+.17f*activity+.06f*(model==7)+.04f*(i==0));
  v[LocalTone]=clamp(warmth+bias+.08f*(model==9)-.09f*(model==10),.09f,.96f);
  v[LocalShape]=model==6?.08f+.8f*contour:model==7?.08f+.82f*warmth:contour;
  v[LocalMotion]=clamp(activity*(drone?.74f:1.f)+.065f);
  v[LocalWidth]=clamp(.46f+.15f*i+.006f*r.unison-(i==0&&drone?.28f:0));
  v[LocalAlgo]=float((r.position+i+r.unison)%4);
  v[LocalRatio]=ratios[(r.density+r.unison+i*3)%10];
  v[LocalFeedback]=clamp(.08f+.54f*activity+.22f*warmth);
 }
}
inline Patch soundDesign(int index,const std::array<Spec,all>& specs,bool enhanced=false){
 index=std::clamp(index,0,soundCount-1);
 const auto& r=factory[index];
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
 if(enhanced)orchestrate(out,index);
 if(index<100){g[RecipeGain]=trim[index];return out;}
 const int k=index-100,f=k/10,j=k%10;
 bool drone=f>=6;
 auto design=designs[k];
 float colour=.01f*r.colour,motion=.01f*design.motion;
 g[VoiceModel]=float(design.model);g[VoiceShape]=.01f*design.contour;
 g[VoiceDepth]=.68f+.03f*((j*7+f)%11);g[VoiceColour]=colour;
 g[VoiceDrift]=motion;g[VoiceRate]=(1.1f+motion*2.3f)/r.seconds;
 g[VoiceWidth]=f==6?.35f+.3f*motion:.61f+.39f*motion;
 g[VoiceBody]=clamp((1-colour)*(f==6?.98f:f==7?.17f:.61f));
 g[Width]=f==6?.87f:1.02f+.17f*motion;
 g[Diffusion]=.13f+.34f*g[Bloom];g[Chorus]+=.065f*motion;
 // Register plans from low foundation to halo. Only the oscillator changes octave.
 constexpr const char* registers[]={"0010","0100","0001","0000","-001","0000","00-0","-000","0010","-001"};
 auto reg=registers[(j+f)%10];
 for(int i=0;i<4;i++){
  auto p=out.layer[i];float sign=i%2?-1.f:1.f;
  p[Oct]=reg[i]=='-'?-1.f:reg[i]=='1'?1.f:0.f;
  if(f==6)p[Oct]=i<2||i==3?-1:0;
  if(f==7)p[Oct]=i==1||i==3?1:0;
  if(f==0&&j==7)p[Oct]=i==0?-1:0;
  if(f==3&&j==4)p[Oct]=i==0?-1:i==3?1:0;
  if(f==5&&j==5)p[Oct]=i<2?-1:0;
  p[Lfo]=std::max(.011f,(1.14f+.34f*i+.15f*(j%3))/r.seconds);
  p[Wave]=(j==3||j==6)?1.f:0.f;
  p[Phase]=frac(.07f*j+.237f*i);p[Swirl]=clamp(.17f+.7f*motion+.035f*i);
  p[Sus]=drone?.96f:.84f+.045f*(i%3);
  p[Inertia]=drone?.6f:.18f+.39f*motion;
  p[Pan]*=f==6?.42f:1.17f;
  p[Drift]=clamp(.13f+.48f*motion+.05f*i);
  if((f==4||j==5)&&i%2){p[Pos]=.86f;p[Depth]=-.72f;p[Travel]=3;}
  if(f==2||f==5||j==5)p[Noise]=.009f+.018f*motion;
  if(f==1||f==7||f==8)for(int band=6;band<bands;band++)p[BandRate+band]=sign*(.12f+.013f*band);
  auto route=[&](int slot,int src,int dst,float depth){auto v=p+Routes+slot*3;v[0]=float(src);v[1]=float(dst);v[2]=depth;};
  route(0,0,11,.09f+.22f*motion);
  route(1,0,9,sign*motion*(f==6?.036f:f==4?.23f:.12f));
  route(2,3,5,.29f);route(3,5,11,.26f);
  route(4,0,8,.021f+.073f*motion);
  route(5,0,j%2?1:3,j%2?.22f*motion:.058f*motion);
  route(6,17,11,.28f);route(7,18,8,.38f);
 }
 switch(f){
 case 0:g[Chorus]+=.15f;g[SplitDrive]=.06f;break;
 case 1:g[Shimmer]=.14f+.16f*colour;g[Delay]=.12f+.22f*motion;break;
 case 2:g[Formant]=.19f+.29f*motion;g[Vowel]=g[VoiceShape];g[Chorus]+=.11f;break;
 case 3:g[Chorus]+=.18f;g[Wow]=.045f+.085f*motion;g[SplitDrive]=.09f;break;
 case 4:g[Phaser]=.13f+.23f*motion;g[Sweep]=g[VoiceRate];g[Delay]=.27f;break;
 case 5:g[Wow]=.17f+.19f*motion;g[Wobble]=.13f+.3f*motion;g[SplitDrive]=.14f;g[Delay]=.21f;break;
 case 6:g[Filter]=1;g[Cutoff]=570+5200*colour;g[Q]=.22f;g[SplitDrive]=.18f;break;
 case 7:g[Shimmer]=.13f+.14f*colour;g[Diffusion]=.45f;break;
 case 8:g[Delay]=.17f+.15f*motion;g[Phaser]=.12f;g[Sweep]=g[VoiceRate];g[Shimmer]=.14f;break;
 case 9:g[Diffusion]=.5f;g[Chorus]+=.16f;g[Shimmer]=.16f*colour;break;
 }
 // Conservative per-patch compensation, leaving the dynamics of the source intact.
 static constexpr float newTrim[]={
  1.070f,1.135f,1.044f,0.930f,1.058f,1.026f,0.964f,0.986f,1.120f,0.914f,
  1.014f,1.097f,1.008f,0.992f,1.145f,0.921f,0.939f,0.990f,0.860f,1.007f,
  1.247f,1.282f,1.425f,1.266f,1.490f,1.416f,1.092f,1.147f,1.221f,1.490f,
  1.039f,1.090f,1.059f,1.253f,1.009f,0.978f,1.243f,0.955f,1.055f,1.159f,
  1.129f,1.234f,1.077f,1.219f,0.970f,1.033f,1.130f,1.480f,1.084f,1.226f,
  1.289f,1.288f,0.981f,1.229f,1.179f,1.193f,1.212f,1.338f,1.124f,1.314f,
  0.916f,0.995f,1.009f,0.850f,0.991f,0.935f,1.053f,1.065f,0.954f,0.991f,
  0.914f,1.163f,1.045f,0.829f,1.348f,0.776f,1.093f,0.997f,0.991f,1.490f,
  0.919f,1.025f,1.017f,1.204f,0.897f,0.885f,1.056f,1.174f,0.919f,1.181f,
  1.114f,0.936f,1.115f,1.340f,0.950f,1.490f,0.884f,1.075f,1.262f,0.913f,
 };
 static_assert(sizeof(newTrim)/sizeof(float)==soundCount-100);
 g[RecipeGain]=newTrim[k];
 return out;
}
}
