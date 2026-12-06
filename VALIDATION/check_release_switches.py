#!/usr/bin/env python3
"""Host structural checks only; not an Arduino or ESP32 compilation."""
from pathlib import Path
import subprocess, tempfile, re
p=Path(__file__).resolve().parents[1]/'firmware/RTAL_ERREGER_V1_0_1'
# Preprocess the actual sketch body with its external includes removed; deliberately
# not a typecheck of Arduino APIs. Configuration header is the real one.
s=(p/'RTAL_ERREGER_V1_0_1.ino').read_text()
s=re.sub(r'^\s*#include[^\n]*\n', '\n', s, flags=re.M)
s='#include "rtal_release_config.h"\n'+s
for serial in (0,1):
 for prof in (0,1):
  flags=[f'-DRTAL_SERIAL_DEBUG={serial}', f'-DRTAL_DSP_PROFILING={prof}']
  q=subprocess.run(['g++','-E','-P','-x','c++','-I'+str(p),*flags,'-DARDUINO_USB_MODE=0','-DCONFIG_TINYUSB_MIDI_ENABLED=1','-'],input=s,text=True,capture_output=True,check=True).stdout
  serial_calls=re.findall(r'\bSerial\.(?:begin|println|printf)\s*\(',q)
  assert bool(serial_calls)==bool(serial)
  assert ('stage_peak[' in q)==bool(prof)
  assert ('sy_prof_clock=profile_clock;' in q)==bool(prof)
  assert ('peak_us.exchange(0)' in q)==bool(serial)
  for token in ['Serial1.begin(31250','usbMidi.begin();USB.begin();','++deadline_misses','blocks++;','active_voices.store(voices','update_peak(meter_l','meter_clip.fetch_add','midi_clock.expire(micros())','i2s_channel_write','lv_timer_handler'][:-1]:
   assert token in q, token
  for token in ['sy_midi(synth,ev.st,ev.d1,ev.d2);','recall_nvs.putUShort','if (rtal_cpu2_init())','if(xTaskCreatePinnedToCore(audio_task','if(!psramFound())']:
   assert token in q, token
  # Macros must not evaluate arguments when disabled, even with no Serial object.
  sample='''#include "rtal_release_config.h"
#if RTAL_SERIAL_DEBUG
struct Fake { void begin(int){} void println(int){} void printf(const char*,int){} } Serial;
#endif
int main(){ int n=0; RTAL_LOG_BEGIN(++n); RTAL_LOG_PRINTLN(++n); RTAL_LOG_PRINTF("%d",++n); return n != (RTAL_SERIAL_DEBUG?3:0); }
'''
  with tempfile.TemporaryDirectory() as d:
   exe=str(Path(d)/'macro_test')
   subprocess.run(['g++','-std=c++11','-I'+str(p),*flags,'-x','c++','-','-o',exe],input=sample,text=True,check=True)
   subprocess.run([exe],check=True)
  # Actual DSP header preprocessor with the real includes.
  defs=subprocess.run(['gcc','-E','-dM','-x','c','-I'+str(p),*flags,'-'],input='#include "synth.h"\n',text=True,capture_output=True,check=True).stdout
  assert bool(re.search(r'^#define SY_PROF\b',defs,re.M))==bool(prof)
  assert '#define SY_SPLIT_FIX 1' in defs
  print(f'SERIAL={serial} PROFILING={prof}: sketch application Serial call sites={len(serial_calls)}, SY_PROF={prof}, static split=1, functional tokens retained; macro evaluation PASS')
# Actual engine object-symbol audit (host GCC, not target instruction count).
with tempfile.TemporaryDirectory() as d:
 for prof in (0,1):
  names=[]
  for f in ('synth.c','sy_voice.c'):
   o=str(Path(d)/(f+str(prof)+'.o'))
   subprocess.run(['gcc','-std=gnu99','-O2','-I'+str(p),f'-DRTAL_DSP_PROFILING={prof}','-c',str(p/f),'-o',o],check=True)
   names.append(subprocess.check_output(['nm',o],text=True))
  names='\n'.join(names)
  for sym in ['sy_prof_clock','sy_prof','sy_prof_v','sy_split']:
   assert bool(re.search(r'\b'+sym+r'$',names,re.M))==bool(prof),sym
  print(f'DSP object symbols: PROFILING={prof}: all four profiling symbols '+('present' if prof else 'absent')+' PASS')
