// SPDX-License-Identifier: GPL-3.0-only
// V1.0.1 RELEASE MODE & DSP EFFICIENCY: optional logging and detailed profiling.
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <driver/i2s_std.h>
extern "C" {
#include "synth.h"
#include "sy_tables.h"
#include "sy_hyb_lfow.h"
}
#include "init_patch.h"
#include "rtal_cpu2.h"
#include "Board.h"
#include <atomic>
#include <SD.h>
#include "rtal_clock.h"
#include "rtal_phase_clock.h"
#include "rtal_preset.h"
#include <math.h>
#include <initializer_list>
#include "rtal_mix.h"
#include "rtal_osc_params.h"
#include "rtal_mod_names.h"
#include "rtal_midi.h"
#include "rtal_tx_clock.h"
#include <Preferences.h>
#include "rtal_splash.h"
#include <sdkconfig.h>
#if !ARDUINO_USB_MODE && CONFIG_TINYUSB_MIDI_ENABLED
#include "USB.h"
#include "USBMIDI.h"
#define RTAL_USB_MIDI 1
static USBMIDI usbMidi("RealTimeAudioLab Erreger");
#else
#define RTAL_USB_MIDI 0
#endif

// Explicit declarations: Arduino must not generate these before Param is visible.
static bool is_step(const Param &d);
static void schedule_gui_cc(const Param &d,unsigned raw);
static bool is_toggle(const Param &d);
static int get_value(const Param &d);
static Param active_param(unsigned i);
static const char *help_text_for(unsigned page,unsigned i,const Param &d);

// Pin assignments for the JC4827W543 board.
// Confirm external PCM5102A and MIDI wiring before powering hardware.
#ifndef RTAL_I2S_BCLK
#define RTAL_I2S_BCLK 16
#endif
#ifndef RTAL_I2S_LRCK
#define RTAL_I2S_LRCK 15
#endif
#ifndef RTAL_I2S_DOUT
#define RTAL_I2S_DOUT 7
#endif
#ifndef RTAL_MIDI_RX
#define RTAL_MIDI_RX 17
#endif

#ifndef RTAL_MIDI_TX
#define RTAL_MIDI_TX 18
#endif
static sy_synth *synth = nullptr;
static i2s_chan_handle_t tx_chan = nullptr;
static TaskHandle_t audio_task_handle = nullptr;
static QueueHandle_t midi_queue = nullptr;
static std::atomic<uint32_t> blocks{0}, i2s_errors{0}, deadline_misses{0};
#if RTAL_SERIAL_DEBUG
static std::atomic<uint32_t> peak_us{0};
#endif
#if RTAL_DSP_PROFILING
extern "C" uint32_t (*sy_prof_clock)(void);
extern "C" uint32_t sy_prof[7], sy_split[2];
static std::atomic<uint32_t> stage_peak[7]{}, split_snapshot{0}, active_peak{0}, v6_snapshot{0};
#endif
static void update_peak(std::atomic<uint32_t>& dst, uint32_t v) {
  uint32_t old=dst.load(std::memory_order_relaxed);
  while(v>old && !dst.compare_exchange_weak(old,v,std::memory_order_relaxed)) {}
}
#if RTAL_DSP_PROFILING
static uint32_t profile_clock() { return micros(); }
#endif
struct MidiEvent { uint8_t st, d1, d2; };
static std::atomic<uint32_t> dropped{0}, active_voices{0};
static std::atomic<uint32_t> meter_l{0},meter_r{0},meter_clip{0};
static std::atomic<unsigned> midi_out_mode{0}, tx_epoch{1}, tx_dropped{0};
static QueueHandle_t tx_queue=nullptr;
static std::atomic<unsigned> tx_port{0}, tx_chan_setting{16}, tx_clock_enable{0}, tx_cc_enable{0}, tx_transport{0}, tx_bpm{120}, tx_clock_missed{0};
static std::atomic<bool> tx_clock_running{false};
struct TxEvent { uint32_t epoch; uint8_t st,a,b; };
static void tx_enqueue(uint8_t st,uint8_t a,uint8_t b){
  if(!tx_queue)return; TxEvent e={tx_epoch.load(),st,a,b};
  if(xQueueSend(tx_queue,&e,0)!=pdTRUE){tx_dropped.fetch_add(1);tx_epoch.fetch_add(1);}
}

static_assert(SY_MAX_VOICES == 6, "Six voice safe build required");
static std::atomic<bool> panic{false}, audio_ready{false};
// Zero = no pending update; 1..128 = latest GUI value + 1.
static std::atomic<uint32_t> gui_pending[266]{};
static uint32_t gui_last_block[266]{};
static unsigned gui_cursor=0;
static std::atomic<bool> gui_dirty{false};
static std::atomic<uint32_t> mix_pending{0}, mix_applied{0}, waves_applied{0};
static unsigned active_page=0;
static unsigned nav_bank=0, bank_page[4]={0,12,23,30};
static const unsigned group_count[]={12,11,9,5};
static const unsigned group_start[]={0,12,23,30};
static const uint32_t group_color[]={0x237b9e,0x7853a0,0xa56b32,0x397b62};
static unsigned group_for(unsigned p){return (p==33||p==34)?2:p<12?0:p<23?1:p<30?2:3;}
static unsigned group_at(unsigned g,unsigned i){return g==2&&i>=7?33+i-7:g==3&&i>=3?35+i-3:group_start[g]+i;}
static lv_obj_t *nav_text[NAV_COUNT], *group_btn[4];
static bool ui_sync=false;
static std::atomic<unsigned> clock_source{0}, ext_bpm100{0}, ext_display100{0};
static std::atomic<bool> ext_running{false};
static std::atomic<uint32_t> ext_restart{0};
// MIDI task owns transport; audio task reads a coherent, non-blocking snapshot.
static std::atomic<uint32_t> phase_seq{0},phase_pos{0},phase_hi{0},phase_flags{0},phase_reset{0};
static RtalPhaseClock ext_phase; static bool ext_transport_seen=false;
static void publish_phase(uint64_t pos,unsigned flags,unsigned reset){phase_seq.fetch_add(1);phase_pos.store((uint32_t)pos);phase_hi.store((uint32_t)(pos>>32));phase_flags.store(flags);phase_reset.store(reset);phase_seq.fetch_add(1);}
static uint8_t wave_records[9][SY_UWAVE_LEN];
static bool wave_present[9]={};
static const uint8_t *sd_wave(int id){return id>=2&&id<=10&&wave_present[id-2]?wave_records[id-2]:nullptr;}
static lv_obj_t *bpm_label;
static int display_bpm=0;
static unsigned preset_bank=0, preset_slot=0;
static Preferences recall_nvs;
static bool recall_available=false;
static std::atomic<unsigned> master_volume{100};
static unsigned master_saved=100, headroom_saved=3, tune_saved=10, transpose_saved=24, out_saved=0, poly_saved=6;
static std::atomic<unsigned> headroom{3}, master_tune{10}, master_transpose{24}, poly_limit{6}, poly_applied{6};
static lv_obj_t *level_bar[2], *level_label[2], *clip_label, *info_label;
static void update_meter();
static const float headroom_gain[]={1.f,0.707945784f,0.501187234f,0.354813389f,0.251188643f};
static unsigned tx_port_saved=0, tx_chan_saved=16, tx_clock_saved=0, tx_cc_saved=0;
static bool global_save_pending=false;
static char global_status[64]="MASTER IS GLOBAL | SAVE GLOBAL TO KEEP";
static void save_global_request(){global_save_pending=true;}
static void service_global(){
  if(!global_save_pending || active_voices.load()!=0)return;
  global_save_pending=false;unsigned v=master_volume.load();
  if(!recall_available){strcpy(global_status,"NVS UNAVAILABLE");return;}
  unsigned h=headroom.load();bool ok1=v==master_saved || recall_nvs.putUChar("master",(uint8_t)v)==1;bool ok2=h==headroom_saved || recall_nvs.putUChar("headroom",(uint8_t)h)==1;if(ok1)master_saved=v;if(ok2)headroom_saved=h;unsigned t=master_tune.load(),tr=master_transpose.load(),o=midi_out_mode.load();
  bool ok3=t==tune_saved||recall_nvs.putUChar("tune",t)==1; if(ok3)tune_saved=t;
  bool ok4=tr==transpose_saved||recall_nvs.putUChar("transpose",tr)==1; if(ok4)transpose_saved=tr;
  bool ok5=o==out_saved||recall_nvs.putUChar("mout",o)==1; if(ok5)out_saved=o;
  unsigned pl=poly_limit.load();bool ok6=pl==poly_saved||recall_nvs.putUChar("poly",pl)==1;if(ok6)poly_saved=pl;
  unsigned tp=tx_port.load(),tc=tx_chan_setting.load(),cl=tx_clock_enable.load(),cc=tx_cc_enable.load();
  bool ok7=!RTAL_USB_MIDI||tp==tx_port_saved||recall_nvs.putUChar("txport",tp)==1;if(ok7&&RTAL_USB_MIDI)tx_port_saved=tp;
  bool ok8=tc==tx_chan_saved||recall_nvs.putUChar("txchan",tc)==1;if(ok8)tx_chan_saved=tc;
  bool ok9=cl==tx_clock_saved||recall_nvs.putUChar("txclock",cl)==1;if(ok9)tx_clock_saved=cl;
  bool ok10=cc==tx_cc_saved||recall_nvs.putUChar("txcc",cc)==1;if(ok10)tx_cc_saved=cc;
  if(ok1&&ok2&&ok3&&ok4&&ok5&&ok6&&ok7&&ok8&&ok9&&ok10){strcpy(global_status,"GLOBAL SAVED");}
  else strcpy(global_status,"GLOBAL SAVE FAILED");
}
static bool boot_recalled=false, boot_reading=false;
static RtalPreset boot_preset={};
static constexpr unsigned NO_RECALL=0xffff;
static unsigned recall_saved=NO_RECALL, recall_pending=NO_RECALL;
static uint32_t recall_since=0, splash_since=0;
static bool splash_shown=false;
static void remember_slot(){recall_pending=preset_bank*128+preset_slot;recall_since=millis();}
static void service_recall(){
  if(!recall_available || recall_pending==NO_RECALL)return;
  if(recall_pending==recall_saved){recall_pending=NO_RECALL;return;}
  const uint32_t age=millis()-recall_since;
  if(age<750 || (active_voices.load()!=0 && age<3000))return;
  unsigned value=recall_pending;recall_pending=NO_RECALL;
  if(recall_nvs.putUShort("last",(uint16_t)value)==sizeof(uint16_t)){recall_saved=value;RTAL_LOG_PRINTF("LAST PRESET SAVED bank=%u slot=%u\n",value/128,value%128);}
  else RTAL_LOG_PRINTLN("WARN: LAST PRESET NVS WRITE FAILED");
}
static QueueHandle_t preset_req=nullptr,preset_reply=nullptr;
struct PresetCommand { uint8_t op; RtalPreset data; }; // 1 load, 2 snapshot, 3 rename
static bool submit_preset(PresetCommand &c,unsigned op);
static bool preset_busy=false;
static unsigned preset_op=0;
static char preset_status[64]="SELECT SLOT", current_name[11]="Init Saw";
static lv_obj_t *rename_box=nullptr, *rename_text=nullptr, *rename_keys=nullptr;
static lv_obj_t *help_box=nullptr, *browser_box=nullptr;
static bool rename_lower=false;
static void open_rename();
static void open_browser();
static void refresh_browser();
static void help_cb(lv_event_t *e);
static void preset_action(unsigned op);
static void service_preset();
static void preset_info();
static void update_bpm();
static bool enqueue(uint8_t st,uint8_t a,uint8_t b) {
  MidiEvent ev={st,a,b};
  if(xQueueSend(midi_queue,&ev,0)==pdTRUE) return true;
  ++dropped;
  // Only lost note/sustain events warrant emergency recovery, never GUI/clock.
  const uint8_t type=st&0xF0;
  if(type==0x80 || type==0x90 || (type==0xB0 && (a==64 || a==120 || a==123))) panic.store(true);
  return false;
}
// The same eight LVGL widgets are reused for every page, keeping SRAM use low.
static lv_obj_t *panel, *sliders[SLOT_COUNT], *values[SLOT_COUNT], *labels[SLOT_COUNT], *nav[NAV_COUNT];
static uint8_t local_patch[266];
static MidiTarget targets[MIDI_NONE]; static unsigned target_count=0, selected_target=0;
static std::atomic<unsigned> midi_map[128], midi_channel{0}, midi_input{0}, clock_port{0}, native_cc{1}, learn_target{0}, last_cc{256}, pc_request{0}, clock_generation{0};
static unsigned tx_channel_value(){unsigned c=tx_chan_setting.load();return c<16?c:midi_channel.load();}
static std::atomic<bool> midi_ui_dirty{false};
static int target_index[MIDI_NONE];
static QueueHandle_t ui_snapshot=nullptr;
static uint32_t gui_changed_at[266]={}, preset_sync_at=0;
static char midi_msg[64]="SELECT TARGET / LEARN";
static void midi_action(unsigned op);
static void midi_footer();
static void service_midi_ui();
static void load_midi_settings();
static bool read_midi_config(const char *path,MidiSettings &cfg);
static void service_program_change();
static void init_midi_targets(){target_count=midi_targets(targets);for(auto &i:target_index)i=-1;for(unsigned i=0;i<target_count;i++)target_index[targets[i].id]=i;for(auto &m:midi_map)m.store(MIDI_NONE);for(const auto &d:default_ccs)midi_map[d.cc].store(d.id);}

static lv_obj_t *step_btn[SLOT_COUNT][2], *step_text[SLOT_COUNT][2], *preview, *wave_status, *footer;
static lv_point_t wave_points[129];
static uint8_t levels[2]={127,0};
static bool free_mix=false;
static uint32_t mix_requested_at=0, wave_requested_at[2]={0,0};
static int shown_wave=-1, shown_shape=-1, shown_page=-1;
static unsigned shown_ack=0xffffffffu;
static bool shown_ready=false;
static uint8_t shape_percent[128]{};
static bool is_step(const Param &d) {return (d.kind>=PK_MCHAN && d.kind!=PK_MASTER) || d.kind==PK_CLKSRC || d.kind==PK_BANK || d.kind==PK_SLOT || d.kind==PK_ACTION || d.kind==PK_WAVE || d.kind==PK_O3MODE || d.kind==PK_FMMODE || d.kind==PK_SWITCH || d.kind==PK_FILTER || d.kind==PK_ROUTE || d.kind==PK_POLARITY || d.kind==PK_SAT || d.kind==PK_LFOSH || d.kind==PK_CLOCK || d.kind==PK_LFOMODE || d.kind==PK_L3DEST || d.kind==PK_MXSRC || d.kind==PK_MXDST || d.kind==PK_KEYMODE || d.kind==PK_SMOOTH || d.kind==PK_UNISON || d.kind==PK_FXMODE || d.kind==PK_FXSH || d.kind==PK_DIST || d.kind==PK_PLUS1 || d.kind==PK_ARPMODE || d.kind==PK_PATTERN || d.kind==PK_ARPCLOCK;}
static bool is_toggle(const Param &d) {return d.kind==PK_TRANSPORT || d.kind==PK_TXCLOCK || d.kind==PK_TXCC || d.kind==PK_GLOBAL_ACTION || d.kind==PK_MACTION || d.kind==PK_SWITCH || d.kind==PK_POLARITY || d.kind==PK_CLKSRC || d.kind==PK_ACTION;}
static int get_value(const Param &d) {return d.kind==PK_TXPORT?tx_port.load():d.kind==PK_TXCHAN?tx_chan_setting.load():d.kind==PK_TXCLOCK?tx_clock_enable.load():d.kind==PK_TXCC?tx_cc_enable.load():d.kind==PK_TRANSPORT?0:d.kind==PK_POLY?poly_limit.load():d.kind==PK_TUNE?master_tune.load():d.kind==PK_TRANSPOSE?master_transpose.load():d.kind==PK_MOUT?midi_out_mode.load():d.kind==PK_HEADROOM?headroom.load():d.kind==PK_MASTER?master_volume.load():d.kind==PK_GLOBAL_ACTION?0:d.kind==PK_MCHAN?midi_channel.load():d.kind==PK_MPORT?(d.id?clock_port.load():midi_input.load()):d.kind==PK_MTARGET?selected_target:d.kind==PK_MACTION?0:d.kind==PK_CLKSRC?clock_source.load():d.kind==PK_BANK?preset_bank:d.kind==PK_SLOT?preset_slot:d.kind==PK_ACTION?0:d.kind==PK_LEVEL1?levels[0]:d.kind==PK_LEVEL2?levels[1]:d.kind==PK_DRY?127-local_patch[d.id]:local_patch[d.id];}
static void native_balance(unsigned v) {
  local_patch[33]=v; free_mix=false;
  for(unsigned j=0;j<2;j++) levels[j]=(uint8_t)(rtal_balance_gain(j,v)*127.f+.5f);
}
static void send_mix(uint32_t command) {
  mix_requested_at=millis(); mix_pending.store(command,std::memory_order_release);
}
static void refresh_wave(bool force);
static void sync_controls();
static void sync_mix_controls();
static void publish(unsigned id, unsigned v) {
  gui_changed_at[id]=millis();
  gui_pending[id].store(v+1,std::memory_order_release);
  gui_dirty.store(true,std::memory_order_release);
}
// Delay and reverb share the same original bytes. Never rewrite a byte just by changing the page/mode.
static bool fx_reverb() {return local_patch[112]>=2 && local_patch[112]<=4;}
static Param active_param(unsigned i) {
  Param d=params[active_page][i];
  if(d.kind==PK_MTARGET)d.hi=target_count?target_count-1:0;
  if((d.kind==PK_MPORT || d.kind==PK_TXPORT) && !RTAL_USB_MIDI)d.hi=0;
  if(active_page==23 && fx_reverb()) {
    if(d.id==114)d.name="PRE-DELAY";
    if(d.id==116)d.name="DECAY";
    if(d.id==117){d.name="ROOM";d.hi=3;d.kind=PK_PLUS1;}
  }
  return d;
}
static bool fx_inactive(unsigned id) {
  if(active_page!=23)return false;
  unsigned m=local_patch[112];
  if(id==114)return !m || local_patch[148] || m>=9;
  if(id==148)return !m || m>=9;
  if(id==115)return !m || m==2;
  if(id==116 || id==117)return !m;
  if(id==118)return !m || fx_reverb();
  return false; // SEND still changes dry gain when mode is OFF in the native engine.
}
static void show_value(unsigned i,int v) {
  const Param d=active_param(i);
  if(!d.name) return;
  if(fx_inactive(d.id)){lv_label_set_text(values[i],"--");return;}
  switch(d.kind) {
    case PK_TXPORT: lv_label_set_text(values[i],v?"USB":"DIN");break;
    case PK_TXCHAN: if(v==16)lv_label_set_text(values[i],"FOLLOW RX");else lv_label_set_text_fmt(values[i],"CH %d",v+1);break;
    case PK_TXCLOCK: case PK_TXCC: lv_label_set_text(values[i],v?"ON":"OFF");lv_label_set_text(step_text[i][0],v?"ON":"OFF");lv_obj_center(step_text[i][0]);break;
    case PK_TRANSPORT: lv_label_set_text(values[i],"");lv_label_set_text(step_text[i][0],d.name);lv_obj_center(step_text[i][0]);break;
    case PK_POLY: if(poly_applied.load()!=(unsigned)v)lv_label_set_text_fmt(values[i],"%d WAIT",v);else lv_label_set_text_fmt(values[i],"%d / 6",v);break;
    case PK_TUNE: lv_label_set_text_fmt(values[i],"A4 %d Hz",430+v);break;
    case PK_TRANSPOSE: lv_label_set_text_fmt(values[i],"%+d st",v-24);break;
    case PK_MOUT: {const char *m[]={"OFF","THRU","ARP OUT"};lv_label_set_text(values[i],m[constrain(v,0,2)]);break;}
    case PK_HEADROOM: {const char *h[]={"ORIGINAL","-3 dB","-6 dB","-9 dB","-12 dB"};lv_label_set_text(values[i],h[constrain(v,0,4)]);break;}
    case PK_SHLAYERS: {const char *h[]={"+12","+12/+19","+12/+24","+12/-12","+7"};lv_label_set_text(values[i],h[constrain(v,0,4)]);break;}
    case PK_SHTAIL: lv_label_set_text(values[i],v?"FREE":"LIMITED");break;
    case PK_MASTER: lv_label_set_text_fmt(values[i],"%d%%",v);break;
    case PK_SWING: if(local_patch[130]!=0||local_patch[145]>6)lv_label_set_text(values[i],"INACTIVE");else lv_label_set_text_fmt(values[i],"%d%%",50+(v*17+63)/127);break;
    case PK_GLOBAL_ACTION: lv_label_set_text(values[i],global_save_pending?"WAIT IDLE":"");lv_label_set_text(step_text[i][0],d.name);lv_obj_center(step_text[i][0]);break;
    case PK_MCHAN: lv_label_set_text_fmt(values[i],"CH %d",v+1);break;
    case PK_MPORT: lv_label_set_text(values[i],v==0?"DIN":v==1?"USB":"BOTH");break;
    case PK_MTARGET: {const auto &t=targets[v];lv_label_set_text(values[i],t.name);break;}
    case PK_MACTION: {const char *label=d.id==1?(learn_target.load()?"CANCEL":"LEARN"):d.id==4?(native_cc.load()?"ON":"OFF"):d.name;lv_label_set_text(step_text[i][0],label);lv_obj_center(step_text[i][0]);lv_label_set_text(values[i],d.id==1 && learn_target.load()?"MOVE CC":d.id==4?"ORIGINAL":"");break;}
    case PK_CLKSRC: lv_label_set_text(values[i],v?"EXTERNAL":"INTERNAL");lv_label_set_text(step_text[i][0],v?"EXT":"INT");lv_obj_center(step_text[i][0]);break;
    case PK_BANK: lv_label_set_text(values[i],v==0?"FACTORY A":v==1?"FACTORY B":"USER");break;
    case PK_SLOT: lv_label_set_text_fmt(values[i],"%03d",v+1);break;
    case PK_ACTION: lv_label_set_text(values[i],"");lv_label_set_text(step_text[i][0],d.name);lv_obj_center(step_text[i][0]);break;
    case PK_FXMODE: {static const char *m[]={"OFF","DELAY","REVERB","REV+FB 1","REV+FB 2","2:1","4:3","4:1","8:7","SYNC 1+1","SYNC 2+1","SYNC 3+1","SYNC 4+1","SYNC 5+1","SYNC 2+3","SYNC 2+5","SYNC 3+2","SYNC 3+3","SYNC 3+4","SYNC 3+5","SYNC 4+3","SYNC 4+5","SYNC 5+2","SYNC 5+3","SYNC 5+4","SYNC 5+5"};lv_label_set_text(values[i],m[constrain(v,0,25)]);break;}
    case PK_FXSH: {static const char *m[]={"SINE","TRI","SAW","SQUARE","S&H","S&G"};lv_label_set_text(values[i],m[constrain(v,0,5)]);break;}
    case PK_DIST: {static const char *m[]={"OFF","LIGHT","SOFT","MIDDLE","HARD","DIGITAL","SHAPER","RECTIFY","BIT RED","RATE RED","LOWPASS","HIGHPASS"};lv_label_set_text(values[i],m[constrain(v,0,11)]);break;}
    case PK_ARPMODE: {static const char *m[]={"OFF","UP","DOWN","UP/DOWN","PLAYED","RANDOM","CHORD"};lv_label_set_text(values[i],m[constrain(v,0,6)]);break;}
    case PK_PATTERN: if(!v)lv_label_set_text(values[i],"REGULAR");else lv_label_set_text_fmt(values[i],"PAT %02d",v);break;
    case PK_PLUS1: lv_label_set_text_fmt(values[i],"%d",v+1);break;
    case PK_DRY: {float a=127-v;float g=a<=64?1.f-a*.00576562f:.631f-(a-64.f)*.00985806f;lv_label_set_text_fmt(values[i],"%d%%",v==0?0:(int)(g*100.f+.5f));break;}
    case PK_WAVE:
      if(v==0) lv_label_set_text(values[i],"SINE");
      else if(v==1) lv_label_set_text(values[i],"TRI");
      else if(v==64) lv_label_set_text(values[i],"NARROW");
      else if(v>=2 && v<=10 && audio_ready.load() && wave_present[v-2])lv_label_set_text_fmt(values[i],"%.10s",(const char*)wave_records[v-2]);
      else lv_label_set_text_fmt(values[i],"WAVE %d",v);
      break;
    case PK_O3MODE: {
      static const char *m[]={"OFF","SLAVE","SAW","SQUARE","SINE","TRI"};
      if(v<6) lv_label_set_text(values[i],m[constrain(v,0,5)]);
      else if(v==68) lv_label_set_text(values[i],"NARROW");
      else lv_label_set_text_fmt(values[i],"WAVE %d",v-4);
      break;
    }
    case PK_FMMODE: {
      static const char *m[]={"FM 1","FM 2","FM 3","NOISE","INPUT*"};
      lv_label_set_text(values[i],m[constrain(v,0,4)]); break;
    }
    case PK_SWITCH: lv_label_set_text(values[i],v?"ON":"OFF"); lv_label_set_text(step_text[i][0],v?"ON":"OFF"); lv_obj_center(step_text[i][0]); break;
    case PK_POLARITY: lv_label_set_text(values[i],v?"POS":"NEG"); lv_label_set_text(step_text[i][0],v?"POS":"NEG"); lv_obj_center(step_text[i][0]); break;
    case PK_FILTER: {static const char *m[]={"LP","HP","BP","BS","MUTE","ANALOG 2","BYPASS","ANALOG 4"};lv_label_set_text(values[i],m[constrain(v,0,7)]);break;}
    case PK_ROUTE: {static const char *m[]={"SER 4","SER 6","PARALLEL","SPLIT"};lv_label_set_text(values[i],m[constrain(v,0,3)]);break;}
    case PK_SAT: {static const char *m[]={"OFF","LIGHT","SOFT","MIDDLE","HARD","DIGITAL","SHAPER","RECTIFY","BIT RED","RATE RED","RATE+FLW","LOWPASS","LP+FLW","HIGHPASS","HP+FLW"};lv_label_set_text(values[i],m[constrain(v,0,14)]);break;}
    case PK_LFOSH: {static const char *m[]={"SINE","TRI","SAW","SQUARE","S&H","S&G"}; if(v<6)lv_label_set_text(values[i],m[constrain(v,0,5)]);else lv_label_set_text_fmt(values[i],"WAVE %d",v-4);break;}
    case PK_ARPLEN: if(v==127)lv_label_set_text(values[i],"LEGATO");else lv_label_set_text_fmt(values[i],"%d",v);break;
    case PK_ARPCLOCK: case PK_CLOCK: {static const char *m[]={"OFF","1/64","1/32","1/16","1/8","1/4","1/2","3/64","3/32","3/16","3/8","1/16 TRI","1/8 TRI","1/4 TRI","1/2 TRI","2/3 BAR","3/4 BAR","1 BAR","2 BARS","4 BARS"};lv_label_set_text(values[i],d.kind==PK_ARPCLOCK && !v?"AUTO 1/8":m[constrain(v,0,19)]);break;}
    case PK_LFOMODE: lv_label_set_text(values[i],v?"MONO":"POLY");break;
    case PK_L3DEST: {static const char *m[]={"OSC 1","OSC 1 B","OSC 2","DEST 3*","DEST 4*","DEST 5*","DEST 6*","SHIM AMT","SHIM MOD"};lv_label_set_text(values[i],m[constrain(v,0,8)]);break;}
    case PK_MXSRC: lv_label_set_text(values[i],mod_src[constrain(v,0,27)]);break;
    case PK_MXDST: lv_label_set_text(values[i],mod_dst[constrain(v,0,127)]);break;
    case PK_KEYMODE: {static const char *m[]={"POLY","MONO 1","MONO 2","MONO 3","MONO 4","HOLD"};lv_label_set_text(values[i],m[constrain(v,0,5)]);break;}
    case PK_SMOOTH: {static const char *m[]={"STEP","GLIDE","STEP 2","GLIDE 2"};lv_label_set_text(values[i],m[constrain(v,0,3)]);break;}
    case PK_UNISON: lv_label_set_text_fmt(values[i],"%d / 6",v+1);break;
    case PK_BPM: if(clock_source.load()){if(display_bpm)lv_label_set_text_fmt(values[i],"EXT %d",display_bpm);else lv_label_set_text(values[i],"EXT WAIT");}else lv_label_set_text_fmt(values[i],"INT %d",v+63);break;
    case PK_CUT2: if(local_patch[160])lv_label_set_text_fmt(values[i],"%+d",v-64);else lv_label_set_text_fmt(values[i],"%d",v);break;
    case PK_NOTE: {static const char *m[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};lv_label_set_text_fmt(values[i],"%s%d (%d)",m[v%12],v/12-1,v);break;}
    case PK_BIPOLAR: lv_label_set_text_fmt(values[i],"%+d",v-64); break;
    case PK_SHAPE:
      if(v==0) lv_label_set_text(values[i],"WAVE");
      else if(v==64) lv_label_set_text(values[i],"SAW");
      else if(v==127) lv_label_set_text(values[i],"SQUARE");
      else lv_label_set_text_fmt(values[i],v<64?"W>SAW %d":"SAW>SQ %d",v);
      break;
    case PK_PERCENT: case PK_LEVEL1: case PK_LEVEL2: lv_label_set_text_fmt(values[i],"%d%%",(v*100+63)/127); break;
    default: if(active_page==34 && d.id==260)lv_label_set_text_fmt(values[i],"%d ms",(int)(20.f*powf(10.f,v/127.f)+.5f));
      else if(active_page==34 && d.id==265)lv_label_set_text_fmt(values[i],"%d ms",(4000*v*v+8064)/16129);
      else if(d.id==33 && free_mix) lv_label_set_text(values[i],"FREE");
      else lv_label_set_text_fmt(values[i],"%d",v); break;
  }
}
static TxEvent gui_tx_pending[120]{};static bool gui_tx_valid[120]{};
static void service_gui_cc(){static unsigned cursor=0;static uint32_t last=0;uint32_t now=millis();if(now-last<25)return;last=now;for(unsigned n=0;n<120;n++){unsigned c=(cursor+n)%120;if(!gui_tx_valid[c])continue;gui_tx_valid[c]=false;cursor=(c+1)%120;const auto &e=gui_tx_pending[c];if(tx_cc_enable.load()&&e.epoch==tx_epoch.load()&&xQueueSend(tx_queue,&e,0)!=pdTRUE){++tx_dropped;}break;}}
// Only physical GUI changes generate feedback, never received CC or preset snapshots.
static void schedule_gui_cc(const Param &d,unsigned raw){
  if(!tx_cc_enable.load()||!midi_target_param(d))return;
  unsigned id=d.kind==PK_LEVEL1?256:d.kind==PK_LEVEL2?257:d.id;
  if(id>=MIDI_NONE||target_index[id]<0)return;
  const auto &target=targets[target_index[id]];
  // Reverse the active mapping (including custom CC22/26 ranges).
  for(unsigned c=0;c<120;c++){if(midi_reserved(c)||midi_map[c].load()!=id)continue;
    unsigned v=rtal_cc_output(target,c,raw);
    // Coalesce GUI CCs and stamp configuration epoch for safe port/channel changes.
    gui_tx_pending[c]={tx_epoch.load(),(uint8_t)(0xb0|tx_channel_value()),(uint8_t)c,(uint8_t)v};gui_tx_valid[c]=true;break;}
}
static void set_control(unsigned i,int v) {
  const Param d=active_param(i);
  if(!d.name || fx_inactive(d.id) || preset_busy || (d.kind==PK_SWING && (local_patch[130]!=0||local_patch[145]>6))) return;
  if(d.kind==PK_TXPORT){tx_port.store(constrain(v,0,(int)d.hi));tx_epoch.fetch_add(1);show_value(i,v);return;}
  if(d.kind==PK_TXCHAN){tx_chan_setting.store(constrain(v,0,16));tx_epoch.fetch_add(1);show_value(i,v);return;}
  if(d.kind==PK_TXCLOCK){tx_clock_enable.store(v!=0);sync_controls();return;}
  if(d.kind==PK_TXCC){tx_cc_enable.store(v!=0);tx_epoch.fetch_add(1);show_value(i,v);return;}
  if(d.kind==PK_POLY){poly_limit.store(constrain(v,1,6));show_value(i,v);return;}
  if(d.kind==PK_TUNE){master_tune.store(constrain(v,0,20));show_value(i,v);return;}
  if(d.kind==PK_TRANSPOSE){master_transpose.store(constrain(v,0,48));show_value(i,v);return;}
  if(d.kind==PK_MOUT){midi_out_mode.store(constrain(v,0,2));tx_epoch.fetch_add(1);show_value(i,v);return;}
  if(d.kind==PK_HEADROOM){headroom.store(constrain(v,0,4));show_value(i,v);return;}
  if(d.kind==PK_MASTER){master_volume.store(constrain(v,0,100));show_value(i,v);return;}
  if(d.kind==PK_MCHAN || d.kind==PK_MPORT || d.kind==PK_MTARGET){
    if(d.kind==PK_MTARGET){selected_target=v;learn_target.store(0);}
    else if(d.kind==PK_MCHAN){midi_channel.store(v);tx_epoch.fetch_add(1);panic.store(true);learn_target.store(0);}
    else if(d.id){clock_port.store(v);ext_bpm100.store(0);ext_display100.store(0);clock_generation.fetch_add(1);}
    else {midi_input.store(v);tx_epoch.fetch_add(1);panic.store(true);learn_target.store(0);}
    sync_controls();return;
  }
  if(d.kind==PK_CLKSRC){clock_source.store(v!=0); display_bpm=0;sync_controls();update_bpm();return;}
  if(d.kind==PK_BANK || d.kind==PK_SLOT){if(d.kind==PK_BANK)preset_bank=v;else preset_slot=v;if(d.kind==PK_BANK)sync_controls();else show_value(i,v);preset_info();return;}
  if(d.kind==PK_BPM && clock_source.load())return;
  if(midi_target_param(d) && !learn_target.load()){unsigned id=d.kind==PK_LEVEL1?256:d.kind==PK_LEVEL2?257:d.id;if(target_index[id]>=0)selected_target=target_index[id];}
  v=constrain(v,(int)d.lo,(int)d.hi);
  if(d.kind==PK_LEVEL1 || d.kind==PK_LEVEL2) {
    unsigned k=d.kind==PK_LEVEL1?0:1;
    if(levels[k]==v && free_mix) return;
    levels[k]=v; free_mix=true;schedule_gui_cc(d,v);
    send_mix(0x10000u | ((uint32_t)levels[0]<<8) | levels[1]);
    sync_mix_controls();
  } else if(d.id==33) {
    if(local_patch[33]==v && !free_mix) return;
    native_balance(v); schedule_gui_cc(d,v); send_mix(0x20000u | (uint32_t)v); sync_mix_controls();
  } else {
    unsigned raw=d.kind==PK_DRY?127-v:v;
    if(local_patch[d.id]==raw) return;
    local_patch[d.id]=raw; if(d.kind==PK_WAVE)wave_requested_at[active_page-1]=millis();
    publish(d.id,raw); schedule_gui_cc(d,raw); show_value(i,v);
    if(active_page==23 && (d.id==112 || d.id==148))sync_controls();
    if(active_page==29 && d.id==132)refresh_wave(true);
    if(active_page==33 && (d.id==130||d.id==145))sync_controls();
    if(active_page==34 && d.id==258)refresh_wave(true);
  }
  if(d.kind==PK_WAVE || d.kind==PK_SHAPE || active_page==10 || active_page==11 || d.kind==PK_LFOSH || d.id==71 || d.id==83) refresh_wave(false);
}
static void slider_cb(lv_event_t *e) {
  unsigned i=(unsigned)(uintptr_t)lv_event_get_user_data(e);
  if(ui_sync || i>=SLOT_COUNT || lv_event_get_code(e)!=LV_EVENT_VALUE_CHANGED) return;
  set_control(i,lv_slider_get_value(sliders[i]));
}
static void step_cb(lv_event_t *e) {
  unsigned k=(unsigned)(uintptr_t)lv_event_get_user_data(e), i=k/2;
  if(ui_sync || preset_busy || i>=SLOT_COUNT) return;
  const Param d=active_param(i);
  if(!d.name || !is_step(d) || fx_inactive(d.id)) return;
  lv_event_code_t c=lv_event_get_code(e);
  if(c!=LV_EVENT_PRESSED && c!=LV_EVENT_LONG_PRESSED_REPEAT) return;
  if(d.kind==PK_FXMODE && c!=LV_EVENT_PRESSED)return;
  if(d.kind==PK_TRANSPORT){if(c==LV_EVENT_PRESSED && k%2==0 && tx_clock_enable.load() && !clock_source.load())tx_transport.store(d.id);return;}
  if(d.kind==PK_GLOBAL_ACTION){if(c==LV_EVENT_PRESSED && k%2==0){if(d.id==1){master_volume.store(100);headroom.store(3);master_tune.store(10);master_transpose.store(24);poly_limit.store(6);midi_out_mode.store(0);tx_port.store(0);tx_chan_setting.store(16);tx_clock_enable.store(0);tx_cc_enable.store(0);tx_transport.store(0);tx_epoch.fetch_add(1);strcpy(global_status,"DEFAULTS | SAVE GLOBAL TO KEEP");}else{save_global_request();strcpy(global_status,"SAVE GLOBAL: WAIT FOR SILENCE");}sync_controls();}return;}
  if(d.kind==PK_MACTION){if(c==LV_EVENT_PRESSED && k%2==0)midi_action(d.id);return;}
  if(d.kind==PK_ACTION){if(c==LV_EVENT_PRESSED && k%2==0)preset_action(d.id);return;}
  if(is_toggle(d)) {if(c==LV_EVENT_PRESSED && k%2==0)set_control(i,!get_value(d));return;}
  int v=constrain(get_value(d),(int)d.lo,(int)d.hi)+(k%2?1:-1);
  if(v>d.hi) v=d.lo; if(v<d.lo) v=d.hi;
  set_control(i,v);
}
static void refresh_wave(bool force) {
  for(unsigned k=0;k<2;k++){if(active_page==32){lv_obj_clear_flag(level_bar[k],LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(level_label[k],LV_OBJ_FLAG_HIDDEN);}else{lv_obj_add_flag(level_bar[k],LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(level_label[k],LV_OBJ_FLAG_HIDDEN);}}
  if(active_page==32){lv_obj_clear_flag(clip_label,LV_OBJ_FLAG_HIDDEN);lv_obj_set_pos(footer,12,226);lv_obj_set_style_text_font(footer,&lv_font_montserrat_12,0);}else{lv_obj_add_flag(clip_label,LV_OBJ_FLAG_HIDDEN);lv_obj_set_pos(footer,12,238);}
  if(active_page==35){lv_obj_clear_flag(info_label,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(preview,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(wave_status,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(footer,LV_OBJ_FLAG_HIDDEN);return;}
  lv_obj_add_flag(info_label,LV_OBJ_FLAG_HIDDEN);
  if(active_page==34){lv_obj_add_flag(preview,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(wave_status,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(footer,LV_OBJ_FLAG_HIDDEN);lv_label_set_text(footer,fx_reverb()?(local_patch[258]?"SHIMMER | HALF REVERB | DECAY 127 BYPASS":"SHIMMER OFF | AMOUNT 0"):"SHIMMER | SELECT REVERB IN DLY/REV");return;}
  if(active_page==36){lv_obj_add_flag(preview,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(wave_status,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(footer,LV_OBJ_FLAG_HIDDEN);lv_label_set_text(footer,global_save_pending?"SAVE GLOBAL: WAIT IDLE":tx_clock_running.load()?"CLOCK OUT RUN | INT":!strcmp(global_status,"GLOBAL SAVED")?"GLOBAL SAVED | CLOCK STOP":!strcmp(global_status,"GLOBAL SAVE FAILED")?"GLOBAL SAVE FAILED":clock_source.load()?"EXT | CLOCK VIA THRU ONLY":"CLOCK OUT STOP | INT ONLY");return;}
  if(active_page==32||active_page==33){lv_obj_add_flag(preview,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(wave_status,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(footer,LV_OBJ_FLAG_HIDDEN);lv_label_set_text(footer,active_page==32?global_status:"SWING | REGULAR PATTERN, STRAIGHT CLOCK ONLY");return;}
  if(active_page==31){lv_obj_add_flag(preview,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(wave_status,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(footer,LV_OBJ_FLAG_HIDDEN);midi_footer();return;}
  if(active_page==30){lv_obj_add_flag(preview,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(wave_status,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(footer,LV_OBJ_FLAG_HIDDEN);lv_label_set_text(footer,preset_status);return;}
  bool osc=active_page==1 || active_page==2;
  bool ready=audio_ready.load(std::memory_order_acquire);
  if(active_page==10 || active_page==11) {
    unsigned base=active_page==10?59:54;
    // Schematic only: normalized stage widths, not calibrated time or live level.
    int a=6+local_patch[base]*30/127,d=8+local_patch[base+1]*30/127,r=6+local_patch[base+4]*30/127;
    int y=32-local_patch[base+2]*30/127;
    int endy=constrain(y-(int(local_patch[base+3])-64)*12/64,2,32);
    wave_points[0]={0,32};wave_points[1]={(lv_coord_t)a,2};wave_points[2]={(lv_coord_t)(a+d),(lv_coord_t)y};
    wave_points[3]={(lv_coord_t)(128-r),(lv_coord_t)endy};wave_points[4]={128,32};
    lv_obj_add_flag(footer,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(wave_status,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(preview,LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(wave_status,active_page==10?"AMP ADSR | SCHEMATIC":"FILT ADSR | SCHEMATIC");lv_obj_set_style_text_color(wave_status,lv_color_hex(0x8ee4b0),0);
    lv_obj_set_style_line_color(preview,lv_color_hex(0x8ee4b0),0);lv_line_set_points(preview,wave_points,5);lv_obj_invalidate(preview);shown_page=-1;return;
  }
  if(active_page==12 || active_page==14 || active_page==16) {
    unsigned id=active_page==12?68:active_page==14?80:136;
    unsigned sh=local_patch[id];
    float sym=active_page==12?local_patch[71]/127.f:active_page==14?local_patch[83]/127.f:.5f;
    sym=constrain(sym,.001f,.999f);
    for(unsigned j=0;j<129;j++) {
      float t=j/128.f, y=0.f;
      if(sh==0) {float sn=-cosf(6.28318530718f*t);if(sym<.5f){float tr=t<.5f?-1.f+4.f*t:3.f-4.f*t;float m=(.5f-sym)*2.f;y=sn+m*(tr-sn);}else{float k=(sym-.5f)*60.f;y=sn*(1.f+k)/(1.f+k*fabsf(sn));}}
      else if(sh==1)y=t<sym?-1.f+2.f*t/sym:1.f-2.f*(t-sym)/(1.f-sym);
      else if(sh==2)y=1.f-2.f*t;
      else if(sh==3)y=t<.5f?1.f:-1.f;
      else if(sh==4)y=t<.33f?-.6f:t<.66f?.7f:-.2f;
      else if(sh==5)y=t<.5f?-.7f+2.8f*t:.7f-2.f*(t-.5f);
      else {const float *w=sy_hyb_lfow[constrain((int)sh-6,0,61)];float x=t*64.f;int k=(int)x;y=w[k&63]+(x-k)*(w[(k+1)&63]-w[k&63]);}
      wave_points[j]={(lv_coord_t)j,(lv_coord_t)(17.f-15.f*constrain(y,-1.f,1.f))};
    }
    lv_obj_add_flag(footer,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(wave_status,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(preview,LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(wave_status,sh==4||sh==5?"LFO | RANDOM EXAMPLE":"LFO | SHAPE PREVIEW");
    lv_obj_set_style_text_color(wave_status,lv_color_hex(0x8ee4b0),0);lv_obj_set_style_line_color(preview,lv_color_hex(0x8ee4b0),0);lv_line_set_points(preview,wave_points,129);lv_obj_invalidate(preview);shown_page=-1;return;
  }
  if(!osc) {lv_obj_add_flag(preview,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(wave_status,LV_OBJ_FLAG_HIDDEN);lv_obj_clear_flag(footer,LV_OBJ_FLAG_HIDDEN);lv_label_set_text(footer,active_page==8?(local_patch[160]?"F2 CUTOFF = LINKED OFFSET":"F2 CUTOFF = ABSOLUTE"):active_page==9?"FILTER ROUTING  |  NATIVE ENGINE":active_page==18?"UNISON | 6 TOTAL DSP VOICES":active_page==20?"2A / 2B SHARE ONE SOURCE":active_page==21?"3A / 3B / 3C SHARE ONE SOURCE":active_page==17?"VOICE | TEMPO 63-190 BPM":active_page==23?(!local_patch[112]?"FX OFF | SEND STILL AFFECTS DRY":fx_reverb()?"REVERB | SHARED FX MEMORY":"DELAY | SHARED FX MEMORY"):active_page==28?"DRY / SEND | NATIVE MIX LAW":active_page==29?(local_patch[132]?"ARP HOLD ON | NEW CHORD REPLACES":"ARP | 62 RHYTHM PATTERNS"):active_page>=24?"FX | NATIVE ENGINE":active_page>=19?"MATRIX | -- = UNUSED":current_name);return;}
  lv_obj_add_flag(footer,LV_OBJ_FLAG_HIDDEN);
  lv_obj_clear_flag(wave_status,LV_OBJ_FLAG_HIDDEN);
  int wave=constrain((int)local_patch[active_page==1?19:24],0,active_page==1?64:63), shape=local_patch[active_page==1?17:22];
  unsigned ack=(waves_applied.load(std::memory_order_acquire)>>(active_page==1?0:8))&255u;
  if(!force && shown_wave==wave && shown_shape==shape && shown_page==(int)active_page && shown_ack==ack && shown_ready==ready) return;
  bool redraw=force || shown_wave!=wave || shown_page!=(int)active_page || shown_ready!=ready;
  shown_wave=wave;shown_shape=shape;shown_page=active_page;shown_ack=ack;shown_ready=ready;
  unsigned share=shape>=64?0:ready?shape_percent[shape]:(unsigned)((64-shape)*100/64);
  // Dim via colours, not whole-object opacity (avoids an extra LVGL layer).
  lv_obj_set_style_text_color(labels[1],lv_color_hex(shape>=64?0x71808b:0xffffff),0);
  lv_obj_set_style_text_color(values[1],lv_color_hex(shape>=64?0x71808b:0x8edcff),0);
  for(auto *o:step_btn[1]) lv_obj_set_style_bg_color(o,lv_color_hex(shape>=64?0x344453:0x246b90),0);
  lv_label_set_text_fmt(wave_status,"WAVE %u%%  |  %s",share,!ready?"STARTING":ack!=(unsigned)wave?"PENDING":shape>=64?"APPLIED / INACTIVE":"APPLIED");
  lv_obj_set_style_text_color(wave_status,lv_color_hex(!ready||ack!=(unsigned)wave?0xffc36a:shape>=64?0x9aabb8:0x8ee4b0),0);
  if(wave>=2 && wave<=63 && (!ready || !rtal_factory_wave_cache)) {lv_obj_add_flag(preview,LV_OBJ_FLAG_HIDDEN);return;}
  lv_obj_clear_flag(preview,LV_OBJ_FLAG_HIDDEN);lv_obj_set_style_line_color(preview,lv_color_hex(shape>=64?0x71808b:0x8edcff),0);
  if(!redraw)return;
  float sample[129],pk=.001f;
  for(unsigned j=0;j<129;j++) {
    float t=j/128.f,y;
    if(wave==0)y=sinf(6.28318530718f*t);
    else if(wave==1)y=t<.25f?4*t:t<.75f?2-4*t:4*t-4;
    else if(wave==64)y=(t>=.98f && t<1.f)?1.f:-.12f;
    else y=rtal_factory_wave_cache[wave-2].tab[0][j*2];
    sample[j]=y; if(fabsf(y)>pk)pk=fabsf(y);
  }
  for(unsigned j=0;j<129;j++) {wave_points[j].x=j;wave_points[j].y=(lv_coord_t)(17.f-15.f*sample[j]/pk);}
  lv_line_set_points(preview,wave_points,129);lv_obj_invalidate(preview);
}
static void sync_mix_controls() {
  ui_sync=true;
  for(unsigned i=0;i<SLOT_COUNT;i++) {
    const Param d=active_param(i);
    if(!d.name || d.id!=33)continue;
    int v=get_value(d);
    lv_slider_set_value(sliders[i],v,LV_ANIM_OFF);show_value(i,v);
  }
  ui_sync=false;
}
static void sync_controls() {
  ui_sync=true;
  for(unsigned i=0;i<SLOT_COUNT;i++) {
    const Param d=active_param(i);
    bool step=d.name && is_step(d);
    for(auto *o:{labels[i],values[i]}) {if(d.name)lv_obj_clear_flag(o,LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);}
    if(d.name && !step)lv_obj_clear_flag(sliders[i],LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(sliders[i],LV_OBJ_FLAG_HIDDEN);
    for(unsigned j=0;j<2;j++) {auto *o=step_btn[i][j];if(step && (!is_toggle(d)||j==0))lv_obj_clear_flag(o,LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);
      lv_obj_set_width(o,is_toggle(d)&&j==0?103:48);lv_label_set_text(step_text[i][j],j?">":"<");lv_obj_center(step_text[i][j]);}
    if(!d.name) continue;
    bool idle=(d.kind==PK_TRANSPORT && (!tx_clock_enable.load()||clock_source.load())) || (d.kind==PK_SWING && (local_patch[130]!=0||local_patch[145]>6)) || ((d.kind==PK_MPORT||d.kind==PK_TXPORT) && !RTAL_USB_MIDI) || fx_inactive(d.id) || (d.kind==PK_BPM && clock_source.load()) || (d.kind==PK_ACTION && d.id==2 && preset_bank!=2);
    for(auto *o:{sliders[i],step_btn[i][0],step_btn[i][1]}) {if(idle)lv_obj_add_state(o,LV_STATE_DISABLED);else lv_obj_clear_state(o,LV_STATE_DISABLED);}
    lv_label_set_text(labels[i],d.name);
    lv_obj_set_style_text_color(values[i],lv_color_hex(0x8edcff),0);
    for(auto *o:step_btn[i])lv_obj_set_style_bg_color(o,lv_color_hex(group_color[nav_bank]),0);
    lv_obj_set_style_bg_color(sliders[i],lv_color_hex(group_color[nav_bank]),LV_PART_INDICATOR);
    lv_obj_set_style_text_color(labels[i],lv_color_hex(d.kind==PK_LEVEL1||d.kind==PK_LEVEL2||d.kind==PK_PERCENT?0x8ee4b0:0xffffff),0);
    if(idle) {lv_obj_set_style_text_color(labels[i],lv_color_hex(0x71808b),0);lv_obj_set_style_text_color(values[i],lv_color_hex(0x71808b),0);}
    int v=constrain(get_value(d),(int)d.lo,(int)d.hi);
    if(!step) {lv_slider_set_range(sliders[i],d.lo,d.hi);lv_slider_set_value(sliders[i],v,LV_ANIM_OFF);}
    show_value(i,v);
  }
  ui_sync=false;
  refresh_wave(true);
}
static void sync_page(unsigned p) {
  if(p>=PAGE_COUNT)return;
  active_page=p;nav_bank=group_for(p);bank_page[nav_bank]=p;sync_controls();
  for(unsigned q=0;q<NAV_COUNT;q++){unsigned pg=group_at(nav_bank,q);
    if(q<group_count[nav_bank]){lv_obj_clear_flag(nav[q],LV_OBJ_FLAG_HIDDEN);lv_label_set_text(nav_text[q],tabs[pg]);lv_obj_center(nav_text[q]);lv_obj_set_style_bg_color(nav[q],lv_color_hex(pg==p?group_color[nav_bank]:0x344453),0);}
    else lv_obj_add_flag(nav[q],LV_OBJ_FLAG_HIDDEN);}
  for(unsigned g=0;g<4;g++)lv_obj_set_style_bg_color(group_btn[g],lv_color_hex(g==nav_bank?group_color[g]:0x293746),0);
}
static void nav_cb(lv_event_t *e){unsigned q=(unsigned)(uintptr_t)lv_event_get_user_data(e);if(preset_busy||q>=group_count[nav_bank])return;unsigned p=group_at(nav_bank,q);if(p==active_page)return;sync_page(p);if(p==30)preset_info();}
static void bank_cb(lv_event_t *e){unsigned g=(unsigned)(uintptr_t)lv_event_get_user_data(e);if(!preset_busy && g<4){sync_page(bank_page[g]);if(active_page==30)preset_info();}}

static void preset_path(char *b,size_t n){snprintf(b,n,"/RTAL_ERREGER/%c/P%03u.rtd",preset_bank==0?'A':preset_bank==1?'B':'U',preset_slot);}
static void preset_msg(const char *msg){snprintf(preset_status,sizeof(preset_status),"%s | %s",current_name,msg);if(active_page==30)lv_label_set_text(footer,preset_status);RTAL_LOG_PRINTF("PRESET %s\n",preset_status);}
static bool read_preset_file(const char *path,RtalPreset &r){File f=SD.open(path,FILE_READ);if(!f)return false;uint8_t b[PRESET_SIZE];size_t n=f.size();bool ok=(n==256||n==267||n==PRESET_SIZE)&&f.read(b,n)==n&&preset_decode(r,b,n);f.close();return ok;}
static bool read_slot(RtalPreset &r){if((!audio_ready.load() && !boot_reading) || !Board::sdReady())return false;char path[40];preset_path(path,sizeof(path));if(read_preset_file(path,r))return true;if(preset_bank!=2)return false;char backup[48];snprintf(backup,sizeof(backup),"%s.bak",path);return read_preset_file(backup,r);}

static void preset_info(){RtalPreset r;char name[11];if(read_slot(r)){for(unsigned i=0;i<10;i++)name[i]=r.patch[240+i]>=32 && r.patch[240+i]<127?r.patch[240+i]:' ';name[10]=0;char b[30];snprintf(b,sizeof(b),"%c%03u %s",preset_bank==0?'A':preset_bank==1?'B':'U',preset_slot+1,name);preset_msg(b);}else preset_msg(Board::sdReady()?"EMPTY / INVALID":"NO SD");}
static bool write_slot(const RtalPreset &r){if(!Board::sdReady()||preset_bank!=2)return false;SD.mkdir("/RTAL_ERREGER");SD.mkdir("/RTAL_ERREGER/U");char path[40],tmp[48],bak[48];preset_path(path,sizeof(path));snprintf(tmp,sizeof(tmp),"%s.tmp",path);snprintf(bak,sizeof(bak),"%s.bak",path);SD.remove(tmp);File f=SD.open(tmp,FILE_WRITE);if(!f)return false;uint8_t b[PRESET_SIZE];preset_encode(r,b);bool ok=f.write(b,sizeof(b))==sizeof(b);f.flush();f.close();if(!ok){SD.remove(tmp);return false;}File check=SD.open(tmp,FILE_READ);uint8_t v[PRESET_SIZE];ok=check && check.size()==sizeof(v) && check.read(v,sizeof(v))==sizeof(v) && !memcmp(v,b,sizeof(v));check.close();if(!ok){SD.remove(tmp);return false;}if(SD.exists(path)){RtalPreset previous;if(read_preset_file(path,previous)){SD.remove(bak);if(!SD.rename(path,bak)){SD.remove(tmp);return false;}}else if(!SD.remove(path)){SD.remove(tmp);return false;}}if(!SD.rename(tmp,path)){if(!SD.exists(path)&&SD.exists(bak))SD.rename(bak,path);return false;}return true;}
static bool submit_preset(PresetCommand &c,unsigned op){if(!audio_ready.load()||preset_busy||xQueueSend(preset_req,&c,0)!=pdTRUE){preset_msg("BUSY / NOT READY");return false;}preset_busy=true;preset_op=op;preset_msg(op==2?"SAVING...":"APPLYING...");return true;}
// All coordinates are in the 480 x 272 content area. No implicit theme padding.
static lv_obj_t *modal_create(){lv_obj_t *o=lv_obj_create(lv_scr_act());lv_obj_remove_style_all(o);lv_obj_set_size(o,480,272);lv_obj_set_pos(o,0,0);lv_obj_set_style_bg_color(o,lv_color_hex(0x101923),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);lv_obj_add_flag(o,LV_OBJ_FLAG_CLICKABLE);lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE);return o;}
static lv_obj_t *modal_label(lv_obj_t *p,const char *t,int x,int y){auto *o=lv_label_create(p);lv_label_set_text(o,t);lv_obj_set_pos(o,x,y);lv_obj_set_style_text_color(o,lv_color_hex(0xe5f2ff),0);return o;}
static lv_obj_t *modal_button(lv_obj_t *p,const char *t,int x,int y,int w,int h,lv_event_cb_t cb,unsigned id){auto *o=lv_btn_create(p);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);lv_obj_set_style_pad_all(o,0,0);lv_obj_set_style_shadow_width(o,0,0);lv_obj_set_style_bg_color(o,lv_color_hex(0x344d63),0);auto *l=lv_label_create(o);lv_label_set_text(l,t);lv_obj_set_style_text_color(l,lv_color_hex(0xffffff),0);lv_obj_set_style_text_font(l,&lv_font_montserrat_12,0);lv_obj_center(l);lv_obj_add_event_cb(o,cb,LV_EVENT_CLICKED,(void*)(uintptr_t)id);return o;}
static const char *rename_upper[]={"1","2","3","4","5","6","7","8","9","0","\n","Q","W","E","R","T","Y","U","I","O","P","\n","A","S","D","F","G","H","J","K","L","-","\n","Z","X","C","V","B","N","M","_",".","+",""};
static const char *rename_small[]={"1","2","3","4","5","6","7","8","9","0","\n","q","w","e","r","t","y","u","i","o","p","\n","a","s","d","f","g","h","j","k","l","-","\n","z","x","c","v","b","n","m","_",".","+",""};
static void rename_key_cb(lv_event_t *e){if(!rename_text)return;auto *o=static_cast<lv_obj_t*>(lv_event_get_target(e));const char *key=lv_btnmatrix_get_btn_text(o,lv_btnmatrix_get_selected_btn(o));if(key)lv_textarea_add_text(rename_text,key);}
static void rename_footer_cb(lv_event_t *e){if(!rename_box)return;unsigned id=(unsigned)(uintptr_t)lv_event_get_user_data(e);
  if(id==0){rename_lower=!rename_lower;lv_btnmatrix_set_map(rename_keys,rename_lower?rename_small:rename_upper);lv_btnmatrix_set_btn_ctrl_all(rename_keys,LV_BTNMATRIX_CTRL_CLICK_TRIG|LV_BTNMATRIX_CTRL_NO_REPEAT);return;}
  if(id==1){lv_textarea_add_text(rename_text," ");return;}if(id==2){lv_textarea_del_char(rename_text);return;}if(id==5){lv_textarea_set_text(rename_text,"");return;}
  if(id==4){PresetCommand c={};c.op=3;const char *n=lv_textarea_get_text(rename_text);unsigned len=strlen(n);for(unsigned i=0;i<10;i++)c.data.patch[240+i]=i<len && (unsigned char)n[i]>=32 && (unsigned char)n[i]<127?n[i]:32;if(!submit_preset(c,3))return;}
  lv_obj_del_async(rename_box);rename_box=nullptr;rename_text=nullptr;rename_keys=nullptr;Board::suppressTouchUntilReleased();}
static void open_rename(){if(rename_box||browser_box||help_box)return;rename_lower=false;rename_box=modal_create();modal_label(rename_box,"RENAME PRESET  |  MAX 10 CHARACTERS",12,7);rename_text=lv_textarea_create(rename_box);lv_obj_set_pos(rename_text,8,28);lv_obj_set_size(rename_text,464,40);lv_obj_set_style_pad_all(rename_text,5,0);lv_textarea_set_one_line(rename_text,true);lv_obj_set_size(rename_text,464,40);lv_textarea_set_max_length(rename_text,10);char initial[11];memcpy(initial,current_name,11);for(int j=9;j>=0 && initial[j]==' ';--j)initial[j]=0;lv_textarea_set_text(rename_text,initial);lv_textarea_set_cursor_pos(rename_text,LV_TEXTAREA_CURSOR_LAST);
  rename_keys=lv_btnmatrix_create(rename_box);lv_obj_set_pos(rename_keys,8,76);lv_obj_set_size(rename_keys,464,144);lv_obj_set_style_pad_all(rename_keys,2,0);lv_obj_set_style_pad_row(rename_keys,3,0);lv_obj_set_style_pad_column(rename_keys,3,0);lv_obj_set_style_bg_color(rename_keys,lv_color_hex(0x172635),0);lv_obj_set_style_bg_color(rename_keys,lv_color_hex(0x344d63),LV_PART_ITEMS);lv_obj_set_style_text_color(rename_keys,lv_color_hex(0xffffff),LV_PART_ITEMS);lv_obj_set_style_text_font(rename_keys,&lv_font_montserrat_14,LV_PART_ITEMS);lv_btnmatrix_set_map(rename_keys,rename_upper);lv_btnmatrix_set_btn_ctrl_all(rename_keys,LV_BTNMATRIX_CTRL_CLICK_TRIG|LV_BTNMATRIX_CTRL_NO_REPEAT);lv_obj_add_event_cb(rename_keys,rename_key_cb,LV_EVENT_VALUE_CHANGED,nullptr);
  const char *names[]={"ABC/abc","SPACE","DEL","CLEAR","CANCEL","OK"};const unsigned ids[]={0,1,2,5,3,4};for(unsigned i=0;i<6;i++)modal_button(rename_box,names[i],8+i*78,228,74,36,rename_footer_cb,ids[i]);Board::suppressTouchUntilReleased();}
static void preset_action(unsigned op){if(preset_busy)return;PresetCommand c={};if(op==1){if(!read_slot(c.data)){preset_msg("LOAD FAILED");return;}c.op=1;submit_preset(c,1);}else if(op==2){if(preset_bank!=2){preset_msg("FACTORY READ ONLY");return;}if(!Board::sdReady()){preset_msg("NO SD");return;}static unsigned lastslot=999;static uint32_t confirm=0;char path[40];preset_path(path,sizeof(path));char backup[48];snprintf(backup,sizeof(backup),"%s.bak",path);if((SD.exists(path)||SD.exists(backup)) && (lastslot!=preset_slot || millis()-confirm>3000)){lastslot=preset_slot;confirm=millis();preset_msg("TAP SAVE AGAIN");return;}lastslot=999;c.op=2;submit_preset(c,2);}else if(op==3){c.op=1;memcpy(c.data.patch,INIT_PATCH,256);submit_preset(c,4);}else if(op==4)open_rename();else if(op==5)open_browser();}
// Browse eight entries, no DSP or SD access from audio task. Selection loads only on explicit row tap.
static unsigned browser_first=0;
static lv_obj_t *browser_rows[8],*browser_title;
static void browser_cb(lv_event_t *e){if(!browser_box)return;unsigned id=(unsigned)(uintptr_t)lv_event_get_user_data(e);if(id==8||id==9){browser_first=(browser_first+(id==8?120:8))%128;refresh_browser();return;}if(id==11){preset_bank=(preset_bank+1)%3;refresh_browser();return;}lv_obj_del_async(browser_box);browser_box=nullptr;Board::suppressTouchUntilReleased();if(id<8){preset_slot=browser_first+id;sync_controls();preset_action(1);}else {sync_controls();preset_info();}}
static void refresh_browser(){char title[64];snprintf(title,sizeof(title),"BROWSE %s | %03u-%03u",preset_bank==0?"FACTORY A":preset_bank==1?"FACTORY B":"USER",browser_first+1,browser_first+8);lv_label_set_text(browser_title,title);unsigned slot=preset_slot;
  for(unsigned i=0;i<8;i++){preset_slot=browser_first+i;RtalPreset r;bool ok=read_slot(r);char n[11]={};if(ok){for(unsigned j=0;j<10;j++)n[j]=r.patch[240+j]>=32&&r.patch[240+j]<127?r.patch[240+j]:' ';}char b[40];snprintf(b,sizeof(b),"%03u  %s",preset_slot+1,ok?n:"EMPTY / INVALID");lv_label_set_text(lv_obj_get_child(browser_rows[i],0),b);if(ok)lv_obj_clear_state(browser_rows[i],LV_STATE_DISABLED);else lv_obj_add_state(browser_rows[i],LV_STATE_DISABLED);}
  preset_slot=slot;}
static void open_browser(){if(rename_box||browser_box||help_box||!audio_ready.load())return;browser_box=modal_create();browser_first=(preset_slot/8)*8;browser_title=modal_label(browser_box,"BROWSE",12,8);for(unsigned i=0;i<8;i++)browser_rows[i]=modal_button(browser_box,"",8+(i%2)*236,36+(i/2)*45,228,39,browser_cb,i);modal_button(browser_box,"< 8",8,228,110,36,browser_cb,8);modal_button(browser_box,"8 >",126,228,110,36,browser_cb,9);modal_button(browser_box,"BANK",244,228,110,36,browser_cb,11);modal_button(browser_box,"CLOSE",362,228,110,36,browser_cb,10);refresh_browser();Board::suppressTouchUntilReleased();}
static void help_close_cb(lv_event_t *){if(help_box){lv_obj_del_async(help_box);help_box=nullptr;Board::suppressTouchUntilReleased();}}
static const char *help_text_for(unsigned page,unsigned i,const Param &d){(void)i;
  if(d.kind==PK_POLY)return "Maximum physical DSP voices, 1 to 6 including unison. Applied only when voices and arp keys are idle. SAVE GLOBAL persists.";
  if(d.kind==PK_TUNE)return "Global oscillator tuning, A4 430 to 450 Hz. Save Global to keep it. Independent of patch.";
  if(d.kind==PK_TRANSPOSE)return "Global oscillator pitch shift, -24 to +24 semitones. Does not change incoming MIDI note numbers or ARP OUT notes.";
  if(d.kind==PK_MOUT)return "DIN GPIO18: OFF, THRU (selected input/channel plus selected clock), or generated ARP notes. Avoid MIDI feedback loops. SAVE GLOBAL persists mode.";
  if(d.kind==PK_GLOBAL_ACTION && d.id==1)return "Restore global defaults in RAM. SAVE GLOBAL to persist. Does not erase presets or MIDI Learn.";
  if(d.kind==PK_HEADROOM)return "Attenuation before final clip or soft clip. Does not undo distortion earlier in the signal path. SAVE GLOBAL persists it.";
  if(page==34){static const char *h[]={"Shimmer feedback amount. Zero bypasses; only reverb modes, not delay. Maximum decay disables the pitch loop.","Pitch interval combinations in semitones.","Grain length 20 to 200 ms.","Lowpass colour of the pitch feedback.","Pitch modulation depth.","Dynamic stereo width of the hall tail.","LIMITED reduces feedback as the tail fades; FREE uses the bounded energy governor.","Feedback swell after onset, up to 4 seconds."};return h[i];}
  if(d.kind==PK_MASTER)return "Global output attenuation after synthesis and effects. 100% preserves the existing output level; 0% mutes. SAVE GLOBAL stores the value independently of presets.";
  if(d.kind==PK_GLOBAL_ACTION)return "Stores the current master level in internal flash once voices are idle. Preset data and MIDI mapping are not changed.";
  if(d.kind==PK_SHAPE)return "0 = selected wave; 64 = saw; 127 = square. The wave contribution falls to zero at 64. Modulation can change the effective shape.";
  if(d.kind==PK_WAVE)return "Select with arrows. The selected wave is audible when SHAPE is below 64. APPLIED confirms engine acknowledgement.";
  if(d.kind==PK_LEVEL1||d.kind==PK_LEVEL2)return "Independent oscillator gain. Changing LEVEL enables FREE mix; changing OSC BAL restores the original balance law.";
  if(d.kind==PK_SWING)return "50% = straight. Up to 67% delays alternate steps. Applies only to regular ARP pattern and straight clock divisions, not triplets or stored rhythm patterns.";
  if(d.kind==PK_BPM)return "Internal tempo in INT mode. EXT displays the incoming clock tempo and disables this control.";
  if(d.kind==PK_CLKSRC)return "INT uses the preset tempo. EXT follows the selected MIDI clock input, including START/STOP and clock timeout.";
  if(d.kind==PK_ARPCLOCK||d.kind==PK_CLOCK)return "Clock division. TRI indicates a triplet. OFF is free-running for LFO/FX, AUTO 1/8 for ARP.";
  if((page==29||page==33)&&d.id==132)return "HOLD keeps the chord playing after key release. A new chord replaces it on the running grid, without a transport reset; OFF releases unheld notes.";
  if(d.kind==PK_ACTION)return d.id==5?"Browse eight named entries at a time. Tap a valid entry to load it.":d.id==4?"Edit the current patch name, then SAVE to a USER slot.":d.id==2?"Save to USER only. Overwrite requires a second tap.":d.id==3?"Load the initialized sound; stored programs are not modified.":"Load the selected bank and slot.";
  if(d.kind==PK_MACTION){switch(d.id){case 1:return "Arm MIDI Learn for TARGET, then move an unreserved CC. The learned mapping takes priority over the default.";case 2:return "Remove the mapping of the selected TARGET. Use SAVE MIDI to keep the change.";case 3:return "Save MIDI channel, input, clock port and CC mappings to SD.";default:return "Enable original CCs not claimed by a custom mapping. OFF retains learned and default CCs.";}}
  if(d.kind==PK_TXPORT)return "Choose DIN or native USB Device for outgoing ARP, CC and clock. USB requires TinyUSB. THRU never echoes USB back to USB.";
  if(d.kind==PK_TXCHAN)return "Generated ARP and GUI CC send channel. FOLLOW RX preserves old behavior. THRU preserves received channel.";
  if(d.kind==PK_TXCLOCK)return "Enable outgoing 24 PPQN clock in INT mode. START or CONTINUE begins; STOP ends. No automatic clock at boot.";
  if(d.kind==PK_TXCC)return "Send mapped CC on touch parameter changes only, max 40 messages per second. Off by default. No incoming CC echo.";
  if(d.kind==PK_TRANSPORT)return "INT transport and local ARP share clock phase. START resets to step 1, STOP gates off, CONTINUE resumes. No effect in EXT mode or with CLOCK OUT off.";
  if(d.kind==PK_MCHAN)return "MIDI receive channel, 1 through 16. Clock and transport are channel independent.";
  if(d.kind==PK_MPORT)return d.id?"Select one physical input for external MIDI clock. Avoids duplicate clock ticks.":"Choose DIN, USB or both for notes and controller events. USB requires TinyUSB device mode.";
  if(d.kind==PK_MTARGET)return "Select a parameter for MIDI Learn. Editing a synth control also selects its target.";
  if(d.kind==PK_BANK)return "Select Factory A, Factory B or USER. Factory banks are read-only. CC32 selects the bank for Program Change.";
  if(d.kind==PK_SLOT)return "Select one of 128 slots in this bank. LOAD applies the selected sound.";
  if(page==23){switch(d.id){case 112:return "Choose delay, reverb, feedback reverb or a rhythmic delay. Delay and reverb share memory.";case 113:return "Effect send. Sets the balance of direct signal and the shared delay/reverb path.";case 114:return fx_reverb()?"Pre-delay before the hall network. Clock sync overrides the manual setting.":"Manual delay time. Clock sync or a rhythmic mode may override it.";case 115:return "Feedback of the delay or reverb feedback echo. High settings can sustain long tails.";case 116:return fx_reverb()?"Hall decay time. Maximum holds the decay. The calibrated network uses the 32 kHz sample rate.":"Speed of delay modulation.";case 117:return fx_reverb()?"Choose one of four room sizes. Changes the internal delay network.":"Depth of delay modulation.";case 118:return "Delay modulation waveform. Inactive for reverb.";}}
  switch(d.id){
  case 10:return "Stereo panorama of the patch. Center is 0; negative moves left, positive right.";
  case 5:return "Portamento time for sliding from one note to another.";
  case 18:case 23:return "Pulse width of the oscillator. Most audible with a square or pulse wave.";
  case 20:case 25:case 171:return "Oscillator pitch offset in semitones relative to its nominal pitch.";
  case 21:case 31:return "Oscillator key tracking: changes how its pitch follows the played note.";
  case 26:case 172:case 98:return "Detune changes the relative pitch and beating between oscillators or unison voices.";
  case 27:return "Frequency modulation intensity; FM MODE selects the modulation source and law.";
  case 28:return "Hard sync resets the slave oscillator phase from the master oscillator.";
  case 29:case 30:return "Filter envelope modulation of oscillator pitch or FM intensity, respectively.";
  case 33:return "Original oscillator balance curve. Editing it exits independent FREE level mode.";
  case 34:return "Sub oscillator level. SUB SHAPE selects its waveform.";
  case 35:return "Sub oscillator waveform control.";
  case 36:return "Original shared oscillator gain and filter drive; independent LEVEL is available separately.";
  case 37:return "Noise generator level.";
  case 38:return "Ring modulation contribution from the oscillator signals.";
  case 39:return "Noise colour; changes the spectral balance of the noise generator.";
  case 40:return "Filter 1 cutoff. Its audible effect depends on TYPE, ROUTING and modulation.";
  case 42:case 43:return "Filter resonance emphasizes the cutoff region. High values may create very strong peaks.";
  case 44:case 45:return "Amount of filter envelope modulation. ENV POL selects the direction.";
  case 46:case 47:return "Filter cutoff tracking relative to the keyboard reference note.";
  case 48:return "Balance between the filter paths; effect depends on the selected routing.";
  case 49:return "Select nonlinear processing inside the filter section.";
  case 54:case 59:return "Attack: time from note start to peak envelope level.";
  case 55:case 60:return "Decay: time from peak to sustain level.";
  case 56:case 61:return "Sustain level while the note remains held.";
  case 57:case 62:return "Sustain slope: rise or fall of the envelope during a held note.";
  case 58:case 63:return "Release time after note-off.";
  case 67:case 79:case 135:return "LFO speed in free-running mode. CLOCK overrides the free speed when synchronized.";
  case 69:case 81:return "LFO envelope mode: runs the selected waveform as an envelope instead of repeating.";
  case 71:case 83:return "LFO symmetry changes the relative lengths of the waveform portions.";
  case 72:case 84:case 138:return "LFO keyboard tracking changes rate with played pitch.";
  case 73:case 85:return "Controls LFO retrigger on note start.";
  case 91:return "Preset output level, independent of global MASTER VOLUME.";
  case 93:return "Keyboard transpose in native signed patch units.";
  case 94:return "Choose polyphonic or monophonic keyboard modes, or keyboard hold.";
  case 99:return "Stereo spread of unison voices.";
  case 100:return "Relative LFO phase spread of unison voices.";
  case 105:return "Chorus mix; zero bypasses the audible chorus contribution.";
  case 106:case 214:return "Modulation speed of chorus or phaser.";
  case 107:case 215:return "Modulation depth of chorus or phaser.";
  case 108:return "Base chorus delay.";
  case 109:case 217:return "Bipolar feedback of chorus or phaser.";
  case 113:return "Send level to the shared delay/reverb path.";
  case 119:return "Colour filter of delay/reverb: center flat, lower lowpass, higher highpass.";
  case 129:return "Choose the arpeggiator note order; OFF disables the arpeggiator.";
  case 130:return "Select regular steps or one of the original rhythmic patterns.";
  case 131:return "Number of octaves covered by the arpeggiator.";
  case 133:return "Arpeggiated note length; maximum selects legato.";
  case 139:return "LFO 3 destination. Starred codes are reserved or not implemented in this engine.";
  case 140:return "LFO 3 modulation amount.";
  case 141:return "Time for LFO 3 modulation to fade in.";
  case 153:return "Pitch smoothing mode (step or glide).";
  case 154:case 155:return "Pitch bend range in the corresponding direction.";
  case 160:return "Link Filter 2 cutoff to Filter 1; F2 cutoff becomes an offset.";
  case 161:return "Reference note for filter keyboard tracking.";
  case 162:return "Select frequency modulation algorithm. INPUT needs an audio ADC, not fitted on this board.";
  case 163:return "Initial oscillator phase at note start.";
  case 164:return "Punch shapes the oscillator transient at the beginning of a note.";
  case 169:return "Select OSC 3 mode: off, mirrored detune, built-in or wavetable waveform.";
  case 170:return "OSC 3 level.";
  case 173:case 174:case 221:return "Frequency of the selected EQ band.";
  case 186:return "Direct signal level, independent of the global master attenuation.";
  case 212:return "Phaser stage setting.";
  case 213:return "Phaser mix; zero disables the audible phaser contribution.";
  case 216:return "Phaser center frequency.";
  case 218:return "Phaser stereo spread.";
  case 220:case 223:case 224:return "EQ band gain; negative cuts, positive boosts. Values are native units, not dB.";
  case 222:return "Mid EQ bandwidth (Q).";
  case 225:return "Additional output boost.";
  case 226:return "Boost frequency tuning.";
  case 228:return "Post-filter distortion type; OFF bypasses it.";
  case 229:return "Distortion intensity.";
  default:break;}
  if((d.id>=175&&d.id<=189))return "Velocity modulation depth. Center is neutral; opposite sides reverse the modulation direction.";
  if((page>=19&&page<=22)||page==13||page==15){if(d.kind==PK_BIPOLAR)return "Bipolar modulation depth for this route. Center is neutral; reverse the sign to invert the modulation.";}

  if(d.kind==PK_FILTER)return "Select filter type. Filter 1 has additional analog and bypass modes.";
  if(d.kind==PK_ROUTE)return "Choose serial, parallel or split filter routing.";
  if(d.kind==PK_CUT2)return "Filter 2 cutoff; with CUT LINK it is an offset from Filter 1.";
  if(d.kind==PK_MXSRC||d.kind==PK_MXDST)return "Select the matrix source or destination. Unused destination codes have no implemented route.";
  if(d.kind==PK_UNISON)return "Unison uses the same six DSP voice slots as polyphony.";
  if(d.kind==PK_BIPOLAR)return "Bipolar setting. 0 is the center of the displayed signed range; negative and positive values act in opposite directions.";
  if(d.kind==PK_SWITCH||d.kind==PK_POLARITY)return "Tap to switch the displayed mode. The engine takes the new value at a block boundary.";
  if(d.kind==PK_PERCENT)return "Continuous intensity or level. 0-100% is the normalized parameter, not a calibrated dB value.";
  if(is_step(d))return "Tap arrows to select a value; hold for repeat where enabled. The displayed selection is sent to the engine.";
  return "Continuous parameter. Move the filled bar to adjust. Values are native patch units unless otherwise indicated.";
}
static void help_cb(lv_event_t *e){unsigned i=(unsigned)(uintptr_t)lv_event_get_user_data(e);if(i>=SLOT_COUNT||preset_busy||rename_box||browser_box||help_box)return;Param d=active_param(i);if(!d.name)return;help_box=modal_create();char h[64];snprintf(h,sizeof(h),"%s | %s",tabs[active_page],d.name);modal_label(help_box,h,12,12);auto *body=modal_label(help_box,help_text_for(active_page,i,d),12,47);lv_obj_set_width(body,456);lv_label_set_long_mode(body,LV_LABEL_LONG_WRAP);lv_obj_set_style_text_font(body,&lv_font_montserrat_16,0);modal_button(help_box,"CLOSE",348,228,124,36,help_close_cb,0);Board::suppressTouchUntilReleased();}

static void service_preset(){if(!preset_busy)return;RtalPreset r;if(xQueueReceive(preset_reply,&r,0)!=pdTRUE)return;memcpy(local_patch,r.patch,256);memcpy(local_patch+258,r.shimmer,8);native_balance(local_patch[33]);if(r.free_mix){free_mix=true;levels[0]=r.l1;levels[1]=r.l2;}for(unsigned i=0;i<10;i++)current_name[i]=r.patch[240+i]>=32&&r.patch[240+i]<127?r.patch[240+i]:' ';current_name[10]=0;unsigned op=preset_op;preset_busy=false;preset_sync_at=millis();sync_controls();if(op==2)preset_msg(write_slot(r)?"SAVED":"SAVE FAILED");else {if(op==1)remember_slot();preset_msg(op==3?"RENAMED - SAVE USER":op==4?"INIT":"LOADED");}}
static void update_bpm(){unsigned source=clock_source.load();unsigned ext=ext_display100.load();if(!source||!ext)display_bpm=0;else if(!display_bpm||abs((int)ext-display_bpm*100)>=75)display_bpm=(ext+50)/100;char b[24];if(!source)snprintf(b,sizeof(b),"INT %u BPM",local_patch[144]+63);else if(display_bpm)snprintf(b,sizeof(b),"EXT %d BPM",display_bpm);else snprintf(b,sizeof(b),"EXT WAIT");if(strcmp(lv_label_get_text(bpm_label),b))lv_label_set_text(bpm_label,b);if(active_page==17||active_page==29){unsigned i=active_page==17?6:5;char v[24];if(!source)snprintf(v,sizeof(v),"INT %u",local_patch[144]+63);else if(display_bpm)snprintf(v,sizeof(v),"EXT %d",display_bpm);else snprintf(v,sizeof(v),"EXT WAIT");if(strcmp(lv_label_get_text(values[i]),v))lv_label_set_text(values[i],v);}}

static void midi_footer(){
  if(active_page!=31)return;
  unsigned id=targets[selected_target].id, cc=256;for(unsigned i=0;i<128;i++)if(midi_map[i].load()==id){cc=i;break;}
  char b[96];char map[16];if(cc<128)snprintf(map,sizeof(map),"CC%u",cc);else strcpy(map,"UNMAPPED");
  unsigned last=last_cc.load();char recent[16];if(last<128)snprintf(recent,sizeof(recent),"RX CC%u",last);else strcpy(recent,"RX --");
  snprintf(b,sizeof(b),"%s %s | %s | %s",targets[selected_target].page,map,recent,midi_msg);if(strcmp(lv_label_get_text(footer),b))lv_label_set_text(footer,b);
}
static bool read_midi_config(const char *path,MidiSettings &cfg){File f=SD.open(path,FILE_READ);if(!f)return false;uint8_t b[MIDI_CFG_SIZE];bool ok=f.size()==sizeof(b)&&f.read(b,sizeof(b))==sizeof(b)&&midi_decode(cfg,b,sizeof(b),targets,target_count);f.close();return ok;}
static void load_midi_settings(){MidiSettings cfg;if(!Board::sdReady()||(!read_midi_config("/RTAL_ERREGER/MIDI.bin",cfg)&&!read_midi_config("/RTAL_ERREGER/MIDI.bak",cfg)))return;
  midi_channel.store(cfg.channel);midi_input.store(RTAL_USB_MIDI?cfg.input:0);clock_port.store(RTAL_USB_MIDI?cfg.clock:0);native_cc.store(cfg.native);if(cfg.legacy)merge_default_ccs(cfg.map,MIDI_NONE);for(unsigned i=0;i<128;i++)midi_map[i].store(cfg.map[i]);}
static bool save_midi_settings(){if(!Board::sdReady())return false;MidiSettings cfg;cfg.channel=midi_channel.load();cfg.input=midi_input.load();cfg.clock=clock_port.load();cfg.native=native_cc.load();for(unsigned i=0;i<128;i++)cfg.map[i]=midi_map[i].load();uint8_t b[MIDI_CFG_SIZE];midi_encode(cfg,b);SD.mkdir("/RTAL_ERREGER");const char *tmp="/RTAL_ERREGER/MIDI.tmp",*path="/RTAL_ERREGER/MIDI.bin",*bak="/RTAL_ERREGER/MIDI.bak";SD.remove(tmp);File f=SD.open(tmp,FILE_WRITE);if(!f)return false;bool ok=f.write(b,sizeof(b))==sizeof(b);f.flush();f.close();MidiSettings verify;if(!ok||!read_midi_config(tmp,verify)){SD.remove(tmp);return false;}if(SD.exists(path)){SD.remove(bak);if(!SD.rename(path,bak)){SD.remove(tmp);return false;}}if(!SD.rename(tmp,path)){if(SD.exists(bak))SD.rename(bak,path);return false;}return true;}
static void midi_action(unsigned op){if(op==1){unsigned old=learn_target.exchange(0);if(!old){learn_target.store(targets[selected_target].id+1);strcpy(midi_msg,"MOVE CC");}else strcpy(midi_msg,"CANCELLED");}else if(op==2){learn_target.store(0);unsigned id=targets[selected_target].id;for(auto &m:midi_map){unsigned expected=id;m.compare_exchange_strong(expected,MIDI_NONE);}strcpy(midi_msg,"CLEARED");}else if(op==3){learn_target.store(0);strcpy(midi_msg,!audio_ready.load()?"NOT READY":save_midi_settings()?"SAVED":"SAVE FAILED");}else if(op==4){native_cc.store(!native_cc.load());strcpy(midi_msg,"NATIVE CC CHANGED");}sync_controls();}
static void service_program_change(){if(!preset_busy && !rename_box && !browser_box && !help_box){unsigned req=pc_request.exchange(0);if(req){--req;preset_bank=req/128;preset_slot=req%128;preset_action(1);if(active_page==30)sync_controls();}}}
static void service_midi_ui(){
  if(midi_ui_dirty.exchange(false)){strcpy(midi_msg,"CC LEARNED");if(active_page==31)sync_controls();}
  if(active_page==31)midi_footer();
  // Engine snapshots are produced only by audio; GUI never accesses live DSP memory.
  if(preset_busy||rename_box||browser_box||help_box||millis()-preset_sync_at<200)return;
  for(unsigned i=0;i<SLOT_COUNT;i++)if(lv_obj_has_state(sliders[i],LV_STATE_PRESSED)||lv_obj_has_state(step_btn[i][0],LV_STATE_PRESSED)||lv_obj_has_state(step_btn[i][1],LV_STATE_PRESSED))return;
  RtalPreset r;if(xQueueReceive(ui_snapshot,&r,0)!=pdTRUE)return;
  bool changed=false;uint32_t now=millis();
  for(unsigned id=0;id<240;id++){if(id==33||gui_pending[id].load()||now-gui_changed_at[id]<200)continue;if(local_patch[id]!=r.patch[id]){local_patch[id]=r.patch[id];for(unsigned i=0;i<SLOT_COUNT;i++){Param d=active_param(i);if(d.name&&midi_target_param(d)&&d.id==id)changed=true;
          if(active_page==34 && (id==112||id==116))changed=true;}}}
  for(unsigned id=258;id<266;id++){if(gui_pending[id].load()||now-gui_changed_at[id]<200)continue;if(local_patch[id]!=r.shimmer[id-258]){local_patch[id]=r.shimmer[id-258];if(active_page==34)changed=true;}}
  if(!mix_pending.load()&&now-mix_requested_at>=300){unsigned b=r.patch[33],a=r.free_mix?r.l1:(unsigned)(rtal_balance_gain(0,b)*127.f+.5f),c=r.free_mix?r.l2:(unsigned)(rtal_balance_gain(1,b)*127.f+.5f);if(b!=local_patch[33]||a!=levels[0]||c!=levels[1]||free_mix!=bool(r.free_mix)){local_patch[33]=b;levels[0]=a;levels[1]=c;free_mix=r.free_mix;for(unsigned i=0;i<SLOT_COUNT;i++)if(midi_target_param(active_param(i))&&active_param(i).id==33)changed=true;}}
  if(changed)sync_controls();
}

static void make_ui() {
  memcpy(local_patch,boot_recalled?boot_preset.patch:INIT_PATCH,256); if(boot_recalled)memcpy(local_patch+258,boot_preset.shimmer,8); native_balance(local_patch[33]);
  if(boot_recalled){if(boot_preset.free_mix){free_mix=true;levels[0]=boot_preset.l1;levels[1]=boot_preset.l2;}
    for(unsigned i=0;i<10;i++)current_name[i]=local_patch[240+i]>=32&&local_patch[240+i]<127?local_patch[240+i]:' ';current_name[10]=0;
    snprintf(preset_status,sizeof(preset_status),"%s | LAST PRESET",current_name);
  }
  lv_obj_t *scr=lv_scr_act(); lv_obj_clear_flag(scr,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(scr,lv_color_hex(0x101923),0);
  lv_obj_t *title=lv_label_create(scr); lv_label_set_text(title,"RealTimeAudioLab Erreger");
  lv_obj_set_style_text_color(title,lv_color_hex(0x8edcff),0); lv_obj_set_pos(title,12,6);
  bpm_label=lv_label_create(scr);lv_obj_set_pos(bpm_label,355,6);lv_obj_set_style_text_font(bpm_label,&lv_font_montserrat_12,0);lv_obj_set_style_text_color(bpm_label,lv_color_hex(0x8edcff),0);lv_label_set_text(bpm_label,"INT 120 BPM");
  const char *groups[]={"SYNTH","MOD","FX / ARP","PRESET / GLOBAL"};
  for(unsigned g=0;g<4;g++)group_btn[g]=modal_button(scr,groups[g],3+g*119,25,115,23,bank_cb,g);
  for(unsigned p=0;p<NAV_COUNT;p++) {
    nav[p]=lv_btn_create(scr); lv_obj_set_size(nav[p],76,21); lv_obj_set_pos(nav[p],3+(p%6)*79,51+(p/6)*23);
    lv_obj_set_style_shadow_width(nav[p],0,LV_PART_MAIN); lv_obj_set_style_pad_all(nav[p],0,0);
    lv_obj_t *nt=nav_text[p]=lv_label_create(nav[p]); lv_label_set_text(nt,tabs[p]); lv_obj_set_style_text_font(nt,&lv_font_montserrat_12,0); lv_obj_center(nt);
    lv_obj_add_event_cb(nav[p],nav_cb,LV_EVENT_CLICKED,(void*)(uintptr_t)p);
  }
  panel=lv_obj_create(scr); lv_obj_set_size(panel,480,128); lv_obj_set_pos(panel,0,98);
  lv_obj_set_style_pad_all(panel,0,0); lv_obj_set_style_border_width(panel,0,0); lv_obj_set_style_radius(panel,0,0);
  lv_obj_set_style_bg_color(panel,lv_color_hex(0x101923),0); lv_obj_clear_flag(panel,LV_OBJ_FLAG_SCROLLABLE);
  for(unsigned i=0;i<SLOT_COUNT;i++) {
    int x=12+(i%4)*117,y=2+(i/4)*63;
    labels[i]=lv_label_create(panel); lv_obj_set_pos(labels[i],x,y);
    lv_obj_set_style_text_color(labels[i],lv_color_hex(0xffffff),0);
    lv_obj_set_style_text_font(labels[i],&lv_font_montserrat_12,0);lv_obj_set_size(labels[i],113,17);lv_label_set_long_mode(labels[i],LV_LABEL_LONG_CLIP);lv_obj_add_flag(labels[i],LV_OBJ_FLAG_CLICKABLE);lv_obj_add_event_cb(labels[i],help_cb,LV_EVENT_LONG_PRESSED,(void*)(uintptr_t)i);
    sliders[i]=lv_slider_create(panel); lv_obj_set_size(sliders[i],96,16); lv_obj_set_pos(sliders[i],x+4,y+21);
    lv_obj_set_style_shadow_width(sliders[i],0,LV_PART_KNOB); lv_obj_set_style_pad_all(sliders[i],0,LV_PART_KNOB); lv_obj_set_style_bg_opa(sliders[i],LV_OPA_TRANSP,LV_PART_KNOB | LV_STATE_DEFAULT);lv_obj_set_style_bg_opa(sliders[i],LV_OPA_TRANSP,LV_PART_KNOB | LV_STATE_PRESSED); lv_obj_set_style_border_width(sliders[i],0,LV_PART_KNOB); lv_obj_set_style_outline_width(sliders[i],0,LV_PART_KNOB); lv_obj_set_style_anim_time(sliders[i],0,LV_PART_MAIN);
    values[i]=lv_label_create(panel); lv_obj_set_pos(values[i],x+8,y+46); lv_obj_set_style_text_color(values[i],lv_color_hex(0x8edcff),0);
    lv_obj_add_event_cb(sliders[i],slider_cb,LV_EVENT_VALUE_CHANGED,(void*)(uintptr_t)i);
    for(unsigned j=0;j<2;j++) {
      auto *b=step_btn[i][j]=lv_btn_create(panel);
      lv_obj_set_size(b,48,24);lv_obj_set_pos(b,x+j*55,y+17);
      lv_obj_set_style_bg_color(b,lv_color_hex(0x246b90),0);lv_obj_set_style_shadow_width(b,0,0);
      lv_obj_t *t=step_text[i][j]=lv_label_create(b);lv_label_set_text(t,j?">":"<");lv_obj_center(t);
      lv_obj_add_event_cb(b,step_cb,LV_EVENT_PRESSED,(void*)(uintptr_t)(i*2+j));
      lv_obj_add_event_cb(b,step_cb,LV_EVENT_LONG_PRESSED_REPEAT,(void*)(uintptr_t)(i*2+j));
    }
    lv_obj_set_pos(values[i],x+5,y+43);lv_obj_set_width(values[i],110);lv_obj_set_style_text_font(values[i],&lv_font_montserrat_12,0);lv_label_set_long_mode(values[i],LV_LABEL_LONG_CLIP);
  }
  footer=lv_label_create(scr); lv_label_set_text(footer,"INIT SAW   |   6 VOICES"); lv_obj_set_pos(footer,12,238);lv_obj_set_width(footer,456);lv_label_set_long_mode(footer,LV_LABEL_LONG_CLIP); lv_obj_set_style_text_color(footer,lv_color_hex(0xffffff),0);
  wave_status=lv_label_create(scr);lv_obj_set_pos(wave_status,8,239);lv_obj_set_style_text_font(wave_status,&lv_font_montserrat_12,0);
  preview=lv_line_create(scr);lv_obj_set_pos(preview,335,231);lv_obj_set_style_line_width(preview,2,0);lv_obj_set_style_line_color(preview,lv_color_hex(0x8edcff),0);
  for(unsigned k=0;k<2;k++){level_label[k]=lv_label_create(scr);lv_obj_set_pos(level_label[k],8,242+k*14);lv_obj_set_style_text_font(level_label[k],&lv_font_montserrat_12,0);lv_obj_set_width(level_label[k],86);lv_label_set_text(level_label[k],k?"R -inf":"L -inf");level_bar[k]=lv_bar_create(scr);lv_obj_set_pos(level_bar[k],94,244+k*14);lv_obj_set_size(level_bar[k],272,9);lv_bar_set_range(level_bar[k],0,60);lv_obj_set_style_bg_color(level_bar[k],lv_color_hex(0x36bf82),LV_PART_INDICATOR);lv_bar_set_value(level_bar[k],0,LV_ANIM_OFF);}
  clip_label=lv_label_create(scr);lv_obj_set_pos(clip_label,376,246);lv_obj_set_style_text_font(clip_label,&lv_font_montserrat_12,0);lv_label_set_text(clip_label,"CLIP --");
  info_label=lv_label_create(scr);lv_obj_set_pos(info_label,12,104);lv_obj_set_width(info_label,456);lv_label_set_long_mode(info_label,LV_LABEL_LONG_WRAP);lv_label_set_text(info_label,"RealTimeAudioLab Erreger V1.0.1\n32 kHz | 256 frames | 6 voices | dual core\nDIN RX17 / TX18 | USB Device RX/TX optional\nBased on InfeKt-FM1 by J0KERPACK\nGPL-3.0-only | SD /RTAL_ERREGER/");
  sync_page(0);
}
static void update_meter(){
  static uint32_t hold[2]={},since[2]={},clip_since=0;static bool clipped=false;
  uint32_t now=millis(), pk[]={meter_l.exchange(0),meter_r.exchange(0)};
  if(meter_clip.exchange(0)){clipped=true;clip_since=now;}if(clipped&&now-clip_since>=2000)clipped=false;
  for(unsigned k=0;k<2;k++){if(pk[k]>=hold[k]||now-since[k]>=1000){hold[k]=pk[k];since[k]=now;}}
  if(active_page!=32)return;
  show_value(7,poly_limit.load());
  for(unsigned k=0;k<2;k++){int db=pk[k]?(int)floorf(20.f*log10f(pk[k]/1000000.f)):-60;int hd=hold[k]?(int)floorf(20.f*log10f(hold[k]/1000000.f)):-60;lv_bar_set_value(level_bar[k],constrain(db+60,0,60),LV_ANIM_OFF);if(hold[k])lv_label_set_text_fmt(level_label[k],"%c %d dB",k?'R':'L',constrain(hd,-60,0));else lv_label_set_text(level_label[k],k?"R -inf":"L -inf");}
  lv_label_set_text(clip_label,clipped?"CLIP !":"CLIP --");lv_obj_set_style_text_color(clip_label,lv_color_hex(clipped?0xff5454:0x8ee4b0),0);
}
static void gui_task(void *) {while(splash_shown && millis()-splash_since<2000)vTaskDelay(pdMS_TO_TICKS(20));
  Board::suppressTouchUntilReleased();
  uint32_t last=0,bpm_last=0;for(;;){Board::serviceLVGL();service_preset();service_program_change();service_gui_cc();service_recall();bool saving=global_save_pending;service_global();if(saving&&!global_save_pending&&(active_page==32||active_page==36))sync_controls();if(millis()-bpm_last>=250){bpm_last=millis();update_bpm();}if(millis()-last>=100){last=millis();update_meter();service_midi_ui();if(active_page==1||active_page==2||active_page==36)refresh_wave(false);}vTaskDelay(pdMS_TO_TICKS(10));}}

static bool start_i2s() {
  i2s_chan_config_t ch = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  ch.dma_desc_num=5;
  ch.dma_frame_num=SY_BLOCK;
  if (i2s_new_channel(&ch, &tx_chan, nullptr) != ESP_OK) return false;
  i2s_std_config_t cfg = {};
  cfg.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(RTAL_SAMPLE_RATE);
  cfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO);
  cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
  cfg.gpio_cfg.bclk = (gpio_num_t)RTAL_I2S_BCLK;
  cfg.gpio_cfg.ws = (gpio_num_t)RTAL_I2S_LRCK;
  cfg.gpio_cfg.dout = (gpio_num_t)RTAL_I2S_DOUT;
  cfg.gpio_cfg.din = I2S_GPIO_UNUSED;
  cfg.gpio_cfg.invert_flags = {false,false,false};
  return i2s_channel_init_std_mode(tx_chan, &cfg)==ESP_OK && i2s_channel_enable(tx_chan)==ESP_OK;
}

static void load_sd_waves(){unsigned n=0;if(Board::sdReady())for(unsigned id=2;id<=10;id++){char path[40];snprintf(path,sizeof(path),"/RTAL_ERREGER/WAVES/W%02u.bin",id);File f=SD.open(path,FILE_READ);if(!f)continue;uint8_t b[SY_UWAVE_LEN+4];bool ok=f.size()==sizeof(b)&&f.read(b,sizeof(b))==sizeof(b);f.close();if(!ok)continue;uint32_t c=0;for(unsigned j=0;j<4;j++)c|=(uint32_t)b[SY_UWAVE_LEN+j]<<(8*j);if(c!=preset_crc(b,SY_UWAVE_LEN))continue;memcpy(wave_records[id-2],b,SY_UWAVE_LEN);wave_present[id-2]=true;n++;}sy_user_wave=sd_wave;RTAL_LOG_PRINTF("SD WAVES=%u/9\n",n);}
static void audio_task(void *) {
  constexpr size_t delayBytes = SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float);
  constexpr size_t reverbBytes = 32768/32*HYB_RV_BITS*sizeof(float);
  constexpr size_t spaceBytes = delayBytes > reverbBytes ? delayBytes : reverbBytes;
  void *space=heap_caps_calloc(1,spaceBytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  synth=(sy_synth*)heap_caps_calloc(1,sizeof(sy_synth),MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  bool internal = synth != nullptr;
  if (internal && heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<32768) { free(synth); synth=nullptr; internal=false; }
  if (!synth) synth=(sy_synth*)heap_caps_calloc(1,sizeof(sy_synth),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if (!synth || !space) { free(synth); free(space); RTAL_LOG_PRINTLN("ERR: synth/space allocation"); vTaskDelete(nullptr); return; }
  synth->dl_buf=(int16_t*)space; synth->rvx_ring=(float*)space;
  RTAL_LOG_PRINTF("DSP STATE=%s bytes=%u FX PSRAM=%u internal free=%u\n",internal?"SRAM":"PSRAM",(unsigned)sizeof(sy_synth),(unsigned)spaceBytes,(unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
  #if RTAL_DSP_PROFILING
  sy_prof_clock=profile_clock;
  #endif
  sy_init(synth,(float)RTAL_SAMPLE_RATE);
  for(unsigned i=0;i<128;i++) shape_percent[i]=i>=64?0:(uint8_t)((1.f-synth->tables[T_SHAPE_A][i])*100.f+.5f);
  load_sd_waves();
  auto *bank=(sy_wtab_t*)heap_caps_calloc(62,sizeof(sy_wtab_t),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  if(bank) {
    for(int id=2;id<=63;id++) { sy_waves_build(&bank[id-2],id); vTaskDelay(1); }
    rtal_factory_wave_cache=bank;
    sy_user_wave=nullptr; // cached tables include SD overrides; never rebuild them in the audio loop
    RTAL_LOG_PRINTF("FACTORY WAVES=62 CACHE PSRAM=%u\n",(unsigned)(62*sizeof(sy_wtab_t)));
  } else RTAL_LOG_PRINTLN("WARN: factory wave cache allocation failed; live build may exceed deadline");
  sy_load_patch(synth,boot_recalled?boot_preset.patch:INIT_PATCH);
  if(boot_recalled){synth->rtal_mix_free=boot_preset.free_mix;synth->rtal_levels[0]=boot_preset.l1;synth->rtal_levels[1]=boot_preset.l2;memcpy(synth->rtal_shimmer,boot_preset.shimmer,8);}
  synth->max_voices=SY_MAX_VOICES;
  if (rtal_cpu2_init()) { sy_set_cpu2(rtal_cpu2_run,rtal_cpu2_wait); RTAL_LOG_PRINTLN("CPU2 READY"); }
  else RTAL_LOG_PRINTLN("WARN: CPU2 unavailable; single-core fallback");
  static int32_t samples[SY_BLOCK*2];
  float master_gain=master_volume.load()*.01f, pre_gain=headroom_gain[headroom.load()];
  waves_applied.store((uint32_t)synth->patch[19]|((uint32_t)synth->patch[24]<<8),std::memory_order_release);
  mix_applied.store((uint32_t)synth->patch[33]|((uint32_t)(synth->rtal_mix_free?synth->rtal_levels[0]:(unsigned)(rtal_balance_gain(0,synth->patch[33])*127.f+.5f))<<8)|((uint32_t)(synth->rtal_mix_free?synth->rtal_levels[1]:(unsigned)(rtal_balance_gain(1,synth->patch[33])*127.f+.5f))<<16)|((uint32_t)synth->rtal_mix_free<<24),std::memory_order_release);
  synth->rtal_clock_mode=1;
  audio_ready.store(true,std::memory_order_release);
  for (;;) {
    const uint32_t t=micros();
    static uint64_t phase_seen=0;static uint32_t reset_seen=0,flags_seen=0;
    synth->rtal_clock_mode=clock_source.load()?2:1;
    synth->rtal_clock_bpm=ext_bpm100.load()*.01f;
    uint32_t seq=phase_seq.load();uint64_t pos=(uint64_t)phase_hi.load()<<32;pos|=phase_pos.load();uint32_t flags=phase_flags.load(),reset=phase_reset.load();
    synth->rtal_clock_dt=0.f;
    if(!(seq&1u)&&seq==phase_seq.load()) {
      bool fresh=reset!=reset_seen || ((flags^flags_seen)&1u);
      if(fresh && (flags&1u))synth->rtal_clock_reset=1;
      unsigned bpm100=synth->rtal_clock_mode==2&&ext_bpm100.load()?ext_bpm100.load():(synth->patch[144]+63)*100u;
      uint64_t delta=pos-phase_seen;
      if(!fresh && (flags&2u) && (flags_seen&2u) && delta<4u*65536u)
        synth->rtal_clock_dt=(float)delta*(6000.f/(24.f*65536.f*(float)bpm100));
      synth->rtal_clock_phase=pos;phase_seen=pos;flags_seen=flags;reset_seen=reset;
    }
    synth->rtal_clock_sync=flags_seen&1u;
    synth->rtal_clock_run=(flags_seen&2u)!=0;
    if(!synth->rtal_clock_sync && synth->rtal_clock_mode==2)synth->rtal_clock_run=ext_running.load()&&synth->rtal_clock_bpm>0.f;
    unsigned lim=poly_limit.load();if(synth->max_voices!=(int)lim && !sy_voices_active(synth) && !synth->arp_n){synth->max_voices=lim;poly_applied.store(lim);}
    MidiEvent ev;
    if(panic.exchange(false)) { xQueueReset(midi_queue); synth->ev_r=synth->ev_w; sy_all_off(synth); synth->sustain_hold=0; }
    for(unsigned n=0;n<32 && synth->ev_w-synth->ev_r<SY_EVQ && xQueueReceive(midi_queue,&ev,0)==pdTRUE;n++) {
      sy_midi(synth,ev.st,ev.d1,ev.d2);
    }
    // Paired levels are one ordered event; never expose a half-updated pair.
    static uint32_t last_mix_block=0;
    if(blocks-last_mix_block>=RTAL_GUI_PARAM_BLOCKS && synth->ev_w-synth->ev_r<SY_EVQ && uxQueueMessagesWaiting(midi_queue)==0) {
      uint32_t m=mix_pending.exchange(0,std::memory_order_acq_rel);
      if(m) {
        if(m&0x10000u)sy_midi(synth,RTAL_EV_LEVELS,(m>>8)&127u,m&127u);
        else sy_midi(synth,SY_EV_PARAM,33,m&127u);
        last_mix_block=blocks;
      }
    }
    // MIDI first; at most one additional coalesced GUI update per block, each ID <=25 Hz.
    if(gui_dirty.exchange(false,std::memory_order_acq_rel)) {
      bool remain=false;
      if(synth->ev_w-synth->ev_r<SY_EVQ && uxQueueMessagesWaiting(midi_queue)==0) {
      for(unsigned n=0;n<266;n++) {
        unsigned id=(gui_cursor+n)%266;
        if(!gui_pending[id].load(std::memory_order_relaxed)) continue;
        if(blocks-gui_last_block[id]<RTAL_GUI_PARAM_BLOCKS) { remain=true; continue; }
        uint32_t v=gui_pending[id].exchange(0,std::memory_order_acq_rel);
        if(v) { if(id>=258)sy_midi(synth,RTAL_EV_SHIMMER,id-258,v-1);else if(id<256)sy_midi(synth,SY_EV_PARAM,id,v-1); gui_last_block[id]=blocks; gui_cursor=(id+1)%266; remain=true; break; }
      }
    }
      else remain=true;
      if(remain) gui_dirty.store(true,std::memory_order_release);
    }
    PresetCommand cmd; bool answer=false;
    if(uxQueueMessagesWaiting(midi_queue)==0 && synth->ev_w==synth->ev_r && !gui_dirty.load() && !mix_pending.load() && xQueueReceive(preset_req,&cmd,0)==pdTRUE){
      if(cmd.op==1){sy_all_off(synth);synth->sustain_hold=0;synth->arp_on=0;synth->arp_note=-1;synth->arp_pc=0;synth->arp_chord=0;synth->arp_t=1e9f; synth->arp_po=-1; sy_load_patch(synth,cmd.data.patch);synth->rtal_mix_free=cmd.data.free_mix;synth->rtal_levels[0]=cmd.data.l1;synth->rtal_levels[1]=cmd.data.l2;memcpy(synth->rtal_shimmer,cmd.data.shimmer,8);}
      else if(cmd.op==3){memcpy(synth->patch+240,cmd.data.patch+240,10);}
      answer=true;
    }
    float target_gain=master_volume.load()*.01f, target_pre=headroom_gain[headroom.load()];
    static const float tune_semi[21]={-0.398002367f,-0.357787853f,-0.317666536f,-0.277637986f,-0.237701773f,-0.197857473f,-0.158104665f,-0.118442928f,-0.078871847f,-0.039391008f,0.000000000f,0.039301584f,0.078514150f,0.117638100f,0.156673834f,0.195621748f,0.234482237f,0.273255692f,0.311942502f,0.350543055f,0.389057732f};
    synth->rtal_pitch_offset=tune_semi[master_tune.load()]+(int)master_transpose.load()-24;
    rtal_meter_t m; sy_render_i24_meter(synth,samples,2147483392.f,pre_gain,target_pre,master_gain,target_gain,&m);
    update_peak(meter_l,(uint32_t)(m.left*1000000.f)); update_peak(meter_r,(uint32_t)(m.right*1000000.f)); if(m.clips)meter_clip.fetch_add(m.clips);
    pre_gain=target_pre;master_gain=target_gain;tx_bpm.store(synth->patch[144]+63);
    waves_applied.store((uint32_t)synth->patch[19] | ((uint32_t)synth->patch[24]<<8),std::memory_order_release);
    unsigned bal=synth->patch[33];
    unsigned l1=synth->rtal_mix_free?synth->rtal_levels[0]:(unsigned)(rtal_balance_gain(0,bal)*127.f+.5f);
    unsigned l2=synth->rtal_mix_free?synth->rtal_levels[1]:(unsigned)(rtal_balance_gain(1,bal)*127.f+.5f);
    mix_applied.store(bal|(l1<<8)|(l2<<16)|((uint32_t)synth->rtal_mix_free<<24),std::memory_order_release);
    if((blocks.load()&3u)==0){RtalPreset r;memcpy(r.patch,synth->patch,256);r.free_mix=synth->rtal_mix_free;r.l1=synth->rtal_levels[0];r.l2=synth->rtal_levels[1];memcpy(r.shimmer,synth->rtal_shimmer,8);xQueueOverwrite(ui_snapshot,&r);}
    if(answer){RtalPreset r;memcpy(r.patch,synth->patch,256);r.free_mix=synth->rtal_mix_free;r.l1=synth->rtal_levels[0];r.l2=synth->rtal_levels[1];memcpy(r.shimmer,synth->rtal_shimmer,8);xQueueOverwrite(preset_reply,&r);}
    const uint32_t voices=sy_voices_active(synth);
    active_voices.store(voices,std::memory_order_relaxed);
    #if RTAL_DSP_PROFILING
    update_peak(active_peak,voices);
    for(unsigned i=0;i<7;i++) update_peak(stage_peak[i],sy_prof[i]);
    split_snapshot.store(voices ? ((sy_split[0]<<16)|sy_split[1]) : 0,std::memory_order_relaxed);
    v6_snapshot.store(synth->v6,std::memory_order_relaxed);
    #endif
    const uint32_t elapsed=micros()-t;
    #if RTAL_SERIAL_DEBUG
    uint32_t oldPeak=peak_us.load(std::memory_order_relaxed);
    while(elapsed>oldPeak && !peak_us.compare_exchange_weak(oldPeak,elapsed,std::memory_order_relaxed)) {}
    #endif
    if (elapsed > RTAL_BLOCK_US) ++deadline_misses;
    blocks++;
    size_t written=0;
    if (i2s_channel_write(tx_chan,samples,sizeof(samples),&written,portMAX_DELAY)!=ESP_OK || written!=sizeof(samples)) i2s_errors++;
  }
}

// MIDI task: separate transport parsers, one selected clock input, no SD/LVGL.
static RtalClock midi_clock;
static MidiParser din_parser;
static unsigned selected_midi_bank=0;
static void arp_tx_hook(unsigned st,unsigned a,unsigned b){if(midi_out_mode.load()!=2)return;if(!st){tx_epoch.fetch_add(1);return;}tx_enqueue(st|tx_channel_value(),a,b);}
static void dispatch_midi(unsigned port,uint8_t st,uint8_t a,uint8_t b){
  if(st>=0xf8){if(port!=clock_port.load())return;if(midi_out_mode.load()==1&&!(port==1&&tx_port.load()==1)&&!(tx_clock_enable.load()&&!clock_source.load())&&(st==0xf8||st==0xfa||st==0xfb||st==0xfc))tx_enqueue(st,0,0);uint32_t now=micros();if(st==0xf8){midi_clock.tick(now);if(!ext_transport_seen&&!ext_phase.running){ext_phase.start(now,true);ext_restart.fetch_add(1);}ext_phase.tick(now);}else if(st==0xfa){ext_transport_seen=true;midi_clock.stopped=false;ext_phase.start(now,true);ext_restart.fetch_add(1);}else if(st==0xfb){ext_transport_seen=true;midi_clock.stopped=false;ext_phase.resume(now,true);}else if(st==0xfc){ext_transport_seen=true;midi_clock.stopped=true;ext_phase.stop();}return;}
  unsigned input=midi_input.load();if(input!=2&&port!=input)return;
  if(st>=0xf0||(st&15)!=midi_channel.load())return;unsigned type=st&0xf0;
  if(midi_out_mode.load()==1&&!(port==1&&tx_port.load()==1))tx_enqueue(st,a,b);
  if(type==0xc0){pc_request.store(1+selected_midi_bank*128+a);return;}
  if(type==0xb0){last_cc.store(a);if(a==0)return; // bank MSB reserved, CC32 selects A/B/U
    if(a==32){if(b<3)selected_midi_bank=b;return;}
    if(!midi_reserved(a)){
      unsigned pending=learn_target.exchange(0);if(pending){unsigned id=pending-1;for(auto &m:midi_map){unsigned expected=id;m.compare_exchange_strong(expected,MIDI_NONE);}midi_map[a].store(id);midi_ui_dirty.store(true);return;}
      unsigned id=midi_map[a].load();if(id<MIDI_NONE&&target_index[id]>=0){unsigned value=midi_scaled(targets[target_index[id]],default_cc_input(a,id,b));if(id>=258)enqueue(RTAL_EV_SHIMMER,id-258,value);else if(id>=256)enqueue(RTAL_EV_SINGLE_LEVEL,id-256,value);else enqueue(SY_EV_PARAM,id,value);return;}
      if(!native_cc.load())return;
    }
    if(a>=120&&a!=120&&a!=123)return;
  }
  if(type==0x80||type==0x90||type==0xb0||type==0xd0||type==0xe0)enqueue(type,a,b);
}
static void midi_task(void *) {
  while(!audio_ready.load(std::memory_order_acquire))vTaskDelay(1);
  Serial1.setRxBufferSize(2048);Serial1.setTxBufferSize(256);Serial1.begin(31250,SERIAL_8N1,RTAL_MIDI_RX,RTAL_MIDI_TX);
  uint32_t tx_seen=tx_epoch.load();unsigned tx_mode=midi_out_mode.load(),tx_sink=tx_port.load(),rx_ch=midi_channel.load(),gen_ch=tx_channel_value();
  static bool held[16][128]={}; static bool touched[16]={};
  TxEvent pending={};bool pending_valid=false,flushing=false;unsigned flush_ch=0,flush_note=0;uint32_t pending_since=0;
  RtalTxClock out_clock;RtalPhaseClock int_phase;unsigned int_reset=0,phase_serial=0,prev_mode=99,prev_reset=0;bool stop_pending=false;unsigned clock_sink=tx_sink;
  auto send_bytes=[](unsigned port,uint8_t st,uint8_t a,uint8_t b){
#if RTAL_USB_MIDI
    if(port==1){midiEventPacket_t p={(uint8_t)(st>=0xf8?15:st>>4),st,(uint8_t)(st>=0xf8?0:a),(uint8_t)(st>=0xf8||(st&0xf0)==0xc0||(st&0xf0)==0xd0?0:b)};return usbMidi.writePacket(&p);}
#endif
    if(port!=0)return false;uint8_t data[]={st,a,b};unsigned n=st>=0xf8?1:((st&0xf0)==0xc0||(st&0xf0)==0xd0)?2:3;if(Serial1.availableForWrite()<(int)n)return false;return Serial1.write(data,n)==n;};
  unsigned clock_seen=clock_generation.load();
  for(;;){unsigned gen=clock_generation.load();if(gen!=clock_seen){clock_seen=gen;midi_clock.reset();midi_clock.stopped=false;ext_phase.stop();ext_transport_seen=false;ext_restart.fetch_add(1);}
    for(unsigned n=0;n<256&&Serial1.available();n++)din_parser.feed(Serial1.read(),[](uint8_t st,uint8_t a,uint8_t b){dispatch_midi(0,st,a,b);});
#if RTAL_USB_MIDI
    midiEventPacket_t packet;for(unsigned n=0;n<64&&usbMidi.readPacket(&packet);n++){unsigned cin=packet.header&15;if(cin>=8&&cin<=14&&packet.byte1>=0x80&&packet.byte1<0xf0&&(packet.byte1>>4)==cin&&packet.byte2<128&&(cin==12||cin==13||packet.byte3<128))dispatch_midi(1,packet.byte1,packet.byte2,packet.byte3);else if(cin==15&&packet.byte1>=0xf8)dispatch_midi(1,packet.byte1,0,0);}
#endif
    uint32_t epoch=tx_epoch.load();unsigned mode=midi_out_mode.load(),port=tx_port.load(),rc=midi_channel.load(),gc=tx_channel_value();
    if(epoch!=tx_seen||mode!=tx_mode||port!=tx_sink||rc!=rx_ch||gc!=gen_ch){
      if(!flushing){flushing=true;flush_ch=flush_note=0;}pending_valid=false;tx_seen=epoch;
    }
    // Keep old destination during cleanup. USB disconnect may refuse writes; bound retry time so DIN remains available.
    static uint32_t flush_since=0;static bool flush_timer=false;
    if(flushing){if(!flush_timer){flush_since=millis();flush_timer=true;}
      while(flush_ch<16){if(!touched[flush_ch]){flush_ch++;flush_note=0;continue;}
        while(flush_note<128){if(held[flush_ch][flush_note]&&!send_bytes(tx_sink,0x80|flush_ch,flush_note,0))break;held[flush_ch][flush_note++]=false;}
        if(flush_note<128)break;
        if(!send_bytes(tx_sink,0xb0|flush_ch,64,0)||!send_bytes(tx_sink,0xb0|flush_ch,123,0))break;
        touched[flush_ch]=false;flush_ch++;flush_note=0;
      }
      if(flush_ch==16||millis()-flush_since>=250){if(flush_ch!=16){++tx_dropped;memset(held,0,sizeof held);memset(touched,0,sizeof touched);}flushing=false;flush_timer=false;tx_mode=mode;tx_sink=port;rx_ch=rc;gen_ch=gc;}
    }
    // Clock is independent of note mode. Never generate in EXT; port changes stop old clock.
    bool enabled=tx_clock_enable.load()&&!clock_source.load();unsigned cmd=tx_transport.exchange(0);uint32_t now=micros();
    if(out_clock.running&&(!enabled||port!=clock_sink||cmd==3)){out_clock.stop();int_phase.stop();stop_pending=true;}
    if(stop_pending){if(!send_bytes(clock_sink,0xfc,0,0))++tx_clock_missed;stop_pending=false;}
    if(enabled&&(cmd==1||cmd==2)){clock_sink=port;if(send_bytes(clock_sink,cmd==1?0xfa:0xfb,0,0)){
      if(cmd==1){int_phase.start(now,false);++int_reset;out_clock.start(now);if(!send_bytes(clock_sink,0xf8,0,0))++tx_clock_missed;}
      else {int_phase.resume(now,false);out_clock.resume(now);}
    }else ++tx_clock_missed;}
    unsigned clock_bpm=tx_bpm.load();unsigned due=out_clock.advance(now,clock_bpm);if(due){if(due>1)tx_clock_missed.fetch_add(due-1);if(!send_bytes(clock_sink,0xf8,0,0))++tx_clock_missed;}
    tx_clock_running.store(out_clock.running);
    int_phase.advance(now,clock_bpm*100u);
    unsigned ext_rate=midi_clock.valid()?(unsigned)(midi_clock.bpm()*100.f+.5f):tx_bpm.load()*100u;
    ext_phase.interpolate(now,ext_rate);
    if(!midi_clock.seen && !ext_phase.await_edge && ext_phase.running){ext_phase.stop();}
    unsigned pm=clock_source.load()?2u:enabled?1u:0u,pr=pm==2?ext_restart.load():int_reset;
    if(pm!=prev_mode||pr!=prev_reset){++phase_serial;prev_mode=pm;prev_reset=pr;}
    publish_phase(pm==2?ext_phase.phase:int_phase.phase,pm?(1u|((pm==2?ext_phase.running:int_phase.running)?2u:0u)):0u,phase_serial);
    if(!flushing){for(unsigned n=0;n<64;n++){if(tx_epoch.load()!=tx_seen)break;if(!pending_valid){if(xQueueReceive(tx_queue,&pending,0)!=pdTRUE)break;pending_valid=true;pending_since=millis();}if(pending.epoch!=tx_seen){pending_valid=false;continue;}if(millis()-pending_since>=250){++tx_dropped;tx_epoch.fetch_add(1);pending_valid=false;break;}
      unsigned type=pending.st&0xf0,ch=pending.st&15;
      if(pending.st>=0xf8&&tx_clock_enable.load()&&!clock_source.load()){pending_valid=false;continue;}
      if(mode==2&&type==0x90&&pending.b&&held[ch][pending.a]){if(!send_bytes(tx_sink,0x80|ch,pending.a,0))break;held[ch][pending.a]=false;}
      if(!send_bytes(tx_sink,pending.st,pending.a,pending.b))break;
      if(type==0x90||type==0x80){held[ch][pending.a]=type==0x90&&pending.b;touched[ch]=true;}else if(type==0xb0&&pending.a==64)touched[ch]=true;
      pending_valid=false;}}
    midi_clock.expire(micros());ext_bpm100.store(midi_clock.valid()?(unsigned)(midi_clock.bpm()*100.f+.5f):0);ext_display100.store(midi_clock.valid()?(unsigned)(midi_clock.display*100.f+.5f):0);ext_running.store(!midi_clock.stopped);vTaskDelay(1);
  }
}
void setup() {
  RTAL_LOG_BEGIN(115200);
#if RTAL_USB_MIDI
  usbMidi.begin();USB.begin();
#endif
  delay(500);init_midi_targets();
  RTAL_LOG_PRINTLN("RealTimeAudioLab Erreger V1.0.1");
  RTAL_LOG_PRINTF("RELEASE CONFIG serial=%u dsp_profiling=%u\n",(unsigned)RTAL_SERIAL_DEBUG,(unsigned)RTAL_DSP_PROFILING);
  RTAL_LOG_PRINTF("RATE=%u BLOCK=%u BUDGET_US=%u DMA=5 SPLIT=STATIC\n",(unsigned)RTAL_SAMPLE_RATE,(unsigned)SY_BLOCK,(unsigned)RTAL_BLOCK_US);
  if(RTAL_I2S_BCLK<0 || RTAL_I2S_LRCK<0 || RTAL_I2S_DOUT<0) {
    RTAL_LOG_PRINTLN("STOP: define verified PCM5102A I2S pins"); return;
  }
  if(!psramFound()) { RTAL_LOG_PRINTLN("STOP: PSRAM required"); return; }
  midi_queue=xQueueCreate(256,sizeof(MidiEvent));
  tx_queue=xQueueCreate(256,sizeof(TxEvent));rtal_arp_midi_out=arp_tx_hook;
  ui_snapshot=xQueueCreate(1,sizeof(RtalPreset));
  RTAL_LOG_PRINTF("USB MIDI=%s TARGETS=%u\n",RTAL_USB_MIDI?"DEVICE":"DISABLED (DIN)",target_count);
  preset_req=xQueueCreate(1,sizeof(PresetCommand));preset_reply=xQueueCreate(1,sizeof(RtalPreset));
  if(!ui_snapshot || !midi_queue || !tx_queue || !preset_req || !preset_reply || !start_i2s()) { RTAL_LOG_PRINTLN("STOP: queue/I2S init failed"); return; }
  if(Board::begin()) {
    splash_shown=Board::showSplashRGB565(erreger_splash,480,272);splash_since=millis();
    load_midi_settings();
    recall_available=recall_nvs.begin("rtal-erreger",false);
    if(recall_available){master_saved=constrain((unsigned)recall_nvs.getUChar("master",100),0u,100u);master_volume.store(master_saved);headroom_saved=constrain((unsigned)recall_nvs.getUChar("headroom",3),0u,4u);headroom.store(headroom_saved);tune_saved=constrain((unsigned)recall_nvs.getUChar("tune",10),0u,20u);master_tune.store(tune_saved);transpose_saved=constrain((unsigned)recall_nvs.getUChar("transpose",24),0u,48u);master_transpose.store(transpose_saved);out_saved=constrain((unsigned)recall_nvs.getUChar("mout",0),0u,2u);midi_out_mode.store(out_saved);poly_saved=constrain((unsigned)recall_nvs.getUChar("poly",6),1u,6u);poly_limit.store(poly_saved);tx_port_saved=recall_nvs.getUChar("txport",0);tx_port.store(RTAL_USB_MIDI?constrain(tx_port_saved,0u,1u):0u);tx_chan_saved=constrain((unsigned)recall_nvs.getUChar("txchan",16),0u,16u);tx_chan_setting.store(tx_chan_saved);tx_clock_saved=constrain((unsigned)recall_nvs.getUChar("txclock",0),0u,1u);tx_clock_enable.store(tx_clock_saved);tx_cc_saved=constrain((unsigned)recall_nvs.getUChar("txcc",0),0u,1u);tx_cc_enable.store(tx_cc_saved);recall_saved=recall_nvs.getUShort("last",NO_RECALL);if(recall_saved<384){
      preset_bank=recall_saved/128;preset_slot=recall_saved%128;
      boot_reading=true;boot_recalled=read_slot(boot_preset);boot_reading=false;
      if(boot_recalled)RTAL_LOG_PRINTF("LAST PRESET RESTORED bank=%u slot=%u\n",preset_bank,preset_slot);
      else {RTAL_LOG_PRINTLN("LAST PRESET MISSING/INVALID - INIT");preset_bank=preset_slot=0;}
    }}else RTAL_LOG_PRINTLN("WARN: LAST PRESET NVS UNAVAILABLE");
    make_ui();
    if(xTaskCreatePinnedToCore(gui_task,"erreger_gui",16384,nullptr,4,nullptr,0)!=pdPASS) RTAL_LOG_PRINTLN("WARN: GUI task failed");
  } else RTAL_LOG_PRINTLN("WARN: display init failed; audio only");
  if(xTaskCreatePinnedToCore(audio_task,"erreger_audio",16384,nullptr,configMAX_PRIORITIES-3,&audio_task_handle,1)!=pdPASS)
    RTAL_LOG_PRINTLN("STOP: audio task failed");
  else if(RTAL_MIDI_RX>=0 && xTaskCreatePinnedToCore(midi_task,"erreger_midi",6144,nullptr,5,nullptr,0)!=pdPASS) RTAL_LOG_PRINTLN("WARN: MIDI task failed");
}
void loop() {
#if RTAL_SERIAL_DEBUG
  static uint32_t last=0;
  if(millis()-last>=1000) {last=millis(); RTAL_LOG_PRINTF("blocks=%lu render_peak_us=%lu cpu2_jobs=%lu cpu2_late=%lu i2s_errors=%lu deadline_misses=%lu midi_dropped=%lu midi_tx_dropped=%u clock_out_missed=%u voices=%lu\n",(unsigned long)blocks,(unsigned long)peak_us.exchange(0),(unsigned long)rtal_cpu2_jobs(),(unsigned long)rtal_cpu2_overruns(),(unsigned long)i2s_errors,(unsigned long)deadline_misses,(unsigned long)dropped.load(),tx_dropped.load(),tx_clock_missed.load(),(unsigned long)active_voices.load());
    #if RTAL_DSP_PROFILING
    unsigned sp=split_snapshot.load();
    RTAL_LOG_PRINTF("DSP peaks_us event=%u ctl=%u voice=%u wait=%u mix=%u fx=%u out=%u voices_peak=%u split_last=%u/%u v6=%u\n",
      (unsigned)stage_peak[0].exchange(0),(unsigned)stage_peak[1].exchange(0),(unsigned)stage_peak[2].exchange(0),
      (unsigned)stage_peak[3].exchange(0),(unsigned)stage_peak[4].exchange(0),(unsigned)stage_peak[5].exchange(0),
      (unsigned)stage_peak[6].exchange(0),(unsigned)active_peak.exchange(0),sp>>16,sp&65535u,(unsigned)v6_snapshot.load());
    #endif
  }
#endif
  delay(1);
}
