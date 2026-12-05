import json, os, re, subprocess
from PIL import Image, ImageDraw, ImageFont
W,H=1920,1080
FONT=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf',21)
BIG=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',44) if os.path.exists('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf') else FONT
MID=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf',28)
CW=FONT.getlength('M'); LH=28
BG=(18,20,26); FG=(214,219,228); GREEN=(120,220,140); RED=(255,110,110); YEL=(240,200,100); BLUE=(120,170,255); GREY=(130,138,150)
os.makedirs('frames',exist_ok=True)
frames=[]  # (png,duration)
n=0
def save(img,dur):
    global n
    p=f'frames/f{n:05d}.png'; img.save(p); frames.append((p,dur)); n+=1
def colour(line):
    if 'ALARM' in line or 'OCCLUSION' in line: return RED
    if 'RUNNING' in line or 'misses=0' in line and 'state=RUNNING' in line: return GREEN
    if line.startswith('state=IDLE'): return BLUE
    return FG
def screen(lines,caption,title='QNX 8.0.0 guest "pumpguard" (x86_64, QEMU+KVM)   |   ssh root@localhost -p 2222',cursor=False):
    img=Image.new('RGB',(W,H),BG); d=ImageDraw.Draw(img)
    d.rectangle([0,0,W,46],fill=(32,36,46)); d.text((20,10),title,font=MID if False else FONT,fill=GREY)
    y=70
    for ln,col in lines:
        d.text((40,y),ln,font=FONT,fill=col); y+=LH
    if cursor and lines:
        last=lines[-1][0]; d.rectangle([40+CW*len(last),y-LH+3,40+CW*len(last)+CW*0.9,y-6],fill=FG)
    d.rectangle([0,H-110,W,H],fill=(28,32,42)); d.text((40,H-85),caption,font=MID,fill=YEL)
    d.text((40,H-40),"Real output captured from the running QNX guest. QEMU is nested-virtualised: timings are not representative of bare-metal QNX.",font=FONT,fill=GREY)
    return img
def card(title,body,dur,col=FG):
    img=Image.new('RGB',(W,H),BG); d=ImageDraw.Draw(img); d.text((100,150),title,font=BIG,fill=GREEN)
    y=300
    for b in body:
        d.text((100,y),b,font=MID,fill=col); y+=48
    save(img,dur)
sess=json.load(open('session.json'))
# intro
card('PumpGuard',["A fail-safe infusion-pump supervisor for QNX 8.0 (simulated pump, no medical use)",
 "",
 "- pumpd: QNX resource manager /dev/pump + SCHED_FIFO control thread, 1 ms timer pulse",
 "- fail-safe core: rate ceiling, occlusion detection, deadline monitor -> rate 0 + latched ALARM",
 "- built with qcc 12.2.0 (QNX SDP 8.0.0) | target: QEMU x86_64 | category: Robotics & Medical",
 "",
 "This video: real terminal output from a QNX 8.0.0 guest."],6)
# boot excerpt
boot=[l.rstrip() for l in open('/workspace/contests/qnx/pumpguard/docs/proof/serial-boot-kvm.log') if l.strip() and 'warning' not in l and 'iPXE' not in l and 'Ctrl-B' not in l]
boot=[b.replace('cSeaBIOS','SeaBIOS') for b in boot]
lines=[("# QEMU serial console (QNX 8.0.0 image built with mkqnximage)",GREY)]
for b in boot:
    lines.append((b,FG)); 
    save(screen(lines,"1/5  Booting the QNX 8.0.0 image in QEMU (serial console)"),0.28)
save(screen(lines,"1/5  Booting the QNX 8.0.0 image in QEMU (serial console)"),2.0)
sections=[(0,2,"2/5  uname, then start pumpd: a QNX resource manager; control thread runs SCHED_FIFO (10f)"),
          (2,5,"3/5  Configure and run the pump: state=RUNNING, misses=0 (no control-deadline misses)"),
          (5,6,"4/5  Inject over-pressure: fail-safe latches ALARM / OCCLUSION and forces rate 0"),
          (6,8,"4/5  Operator clears the alarm: back to IDLE (rate stays 0 until restarted)"),
          (8,10,"5/5  jitter_probe: 3000 x 1 ms wake-ups, idle vs 4 busy threads (real run, ~3 s each)")]
for a,b,cap in sections:
    lines=[]
    for s in sess[a:b]:
        prompt='# '+('' )+'qnx:/tmp> '
        cmd=prompt+s['shown']
        lines.append((prompt,GREEN))
        # typing
        full=s['shown']; step=max(1,len(full)//14)
        for i in range(step,len(full)+step,step):
            lines[-1]=(prompt+full[:i],GREEN); save(screen(lines,cap,cursor=True),0.07)
        lines[-1]=(cmd,GREEN)
        save(screen(lines,cap,cursor=True),max(0.4,min(s['dur'],3.3)))
        for o in s['out'].splitlines():
            if o.strip()=='' : continue
            if o.startswith('hist='): continue
            lines.append((o,colour(o)))
        save(screen(lines,cap),3.2)
    if b==10:
        pass
    save(screen(lines,cap),1.0)
# jitter summary card
rep=open('jitter_video.txt').read().splitlines()
card('Results (this run, real numbers)',rep+["",
 "Host: QEMU 10.0 on a nested-virtualised cloud VM (KVM, Haswell model).",
 "These latencies reflect the emulation environment, not bare-metal QNX.",
 "No QNX-vs-Linux claim is made from these numbers.","",
 "License: Apache-2.0"],9)
with open('concat.txt','w') as f:
    for p,dur in frames: f.write(f"file '{p}'\nduration {dur}\n")
    f.write(f"file '{frames[-1][0]}'\n")
print(len(frames),sum(d for _,d in frames))
