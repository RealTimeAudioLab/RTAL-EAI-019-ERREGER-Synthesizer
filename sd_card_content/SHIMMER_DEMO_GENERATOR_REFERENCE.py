from pathlib import Path
import re, zlib, struct, csv
root=Path(__file__).resolve().parent; p=root.parent/'firmware'/'RTAL_ERREGER_V1_0_0_FINAL'
s=(p/'init_patch.h').read_text().split('INIT_PATCH[256] = {')[1].split('}')[0]; init=bytes(map(int,re.findall(r'\d+',s)));assert len(init)==256
# name, independent patch adjustments, shimmer 8 bytes. start with RTAL's upstream INIT, no factory sound design reuse.
patches=[
('Halo Pad',{17:0,19:0,22:64,33:45,26:40,40:88,59:83,60:75,61:100,63:90,91:82,112:2,113:80,116:104,117:3,119:68},[80,0,90,68,25,85,0,58]),
('Glass Keys',{17:0,19:0,22:0,24:0,27:63,162:2,25:76,33:0,59:4,60:55,61:30,63:63,91:76,112:2,113:86,116:94,117:2,119:75},[78,2,50,96,12,42,0,0]),
('Fifth Sky',{17:0,19:1,22:0,24:0,33:55,25:71,40:104,59:72,60:75,61:90,63:92,91:82,112:2,113:92,116:108,117:3,119:70},[100,4,95,76,35,96,0,65]),
('Deep Aura',{17:0,19:0,22:64,33:32,34:25,40:76,59:80,60:80,61:105,63:97,91:74,112:2,113:80,116:108,117:3,119:64},[89,3,112,48,32,70,0,70]),
('Star Bells',{17:0,19:0,22:0,24:0,27:82,162:2,25:83,33:0,40:115,59:0,60:48,61:0,63:67,91:75,112:2,113:94,116:96,117:2,119:80},[85,1,39,100,18,62,0,0]),
('Orbit Arp',{17:64,22:0,24:1,33:45,25:76,40:92,59:0,60:35,61:40,63:35,91:80,112:2,113:66,116:97,117:2,129:1,130:0,131:1,145:4,133:64,144:57},[72,0,52,75,15,40,0,0]),
('Moon Choir',{17:0,19:12,22:0,24:1,33:56,26:38,40:90,59:95,60:70,61:102,63:100,91:78,112:2,113:94,116:114,117:3,119:65,139:8,140:38,135:48},[91,1,100,72,37,115,0,82]),
('Ice Drone',{17:0,19:0,22:0,24:0,33:30,25:76,27:42,162:2,59:100,60:80,61:115,63:105,91:72,112:2,113:100,116:117,117:3,119:77},[109,2,115,85,21,100,1,90]),
('Soft Lead',{17:65,22:64,33:10,40:92,59:18,60:72,61:100,63:54,91:80,112:2,113:68,116:85,117:1,119:68,139:1,140:24},[64,0,60,64,30,65,0,30]),
('Nebula FM',{17:0,19:0,22:0,24:0,27:70,162:2,25:71,33:25,40:98,59:64,60:70,61:85,63:90,91:72,112:2,113:88,116:112,117:3,119:75,192:3,193:120,194:90},[98,3,110,72,45,110,0,60]),]
out=root/'SHIMMER_DEMOS_GENERATED';u=out/'RTAL_ERREGER'/'U';u.mkdir(parents=True,exist_ok=True)
for i,(name,updates,shim) in enumerate(patches,118):
 b=bytearray(init)
 for k,v in updates.items():b[k]=v
 b[240:250]=name.encode().ljust(10,b' ')
 data=b'ERR2'+b+bytes([0,0,0])+bytes(shim);data+=struct.pack('<I',zlib.crc32(data));assert len(data)==275
 (u/f'P{i:03}.rtd').write_bytes(data)
with (out/'SHIMMER_PRESETS.csv').open('w') as f:
 w=csv.writer(f,delimiter=';');w.writerow(['PC','Display slot','Name','Amount','Layers','Grain','Tone','Modulation','Width','Tail','Swell']);
 for i,(name,_,shim) in enumerate(patches,118):w.writerow([i,i+1,name,*shim])
(out/'README.txt').write_text('RealTimeAudioLab Erreger STAGE 9 – 10 RTAL Shimmer demonstration presets\nUSER PC118–127 (GUI 119–128). BACK UP your SD card first. Copy only into empty slots, or rename Pxxx.rtd to an unused slot. Do not overwrite existing user sounds. Requires STAGE 9 (ERR2). These are newly designed variations of the upstream INIT patch, not third-party factory presets. Host-rendered, not listening-tested on hardware. For audition select USER (CC32=2) then PC118–127. Suggested GLOBAL HEADROOM -6 dB if needed.\n')
