import subprocess, json, time, os
KEY=os.path.expanduser('~/.ssh/qnx_ed25519')
SSH=['ssh','-p','2222','-i',KEY,'-o','StrictHostKeyChecking=no','-o','UserKnownHostsFile=/dev/null','-o','IdentitiesOnly=yes','-o','BatchMode=yes','-o','LogLevel=ERROR','root@localhost']
def run(cmd):
    t=time.time(); p=subprocess.run(SSH+[cmd],capture_output=True,text=True); return p.stdout+p.stderr, time.time()-t
steps=[
 ("uname -a", "uname -a"),
 ("slay pumpd 2>/dev/null; cd /tmp; (./pumpd >/tmp/pumpd.log 2>&1 &) ; sleep 1; pidin -p pumpd; ls -l /dev/pump", "cd /tmp && ./pumpd &   # start the resource manager"),
 ("cd /tmp; ./pumpctl rate 100 | head -1", "./pumpctl rate 100"),
 ("cd /tmp; ./pumpctl start | head -1", "./pumpctl start"),
 ("cd /tmp; sleep 2; ./pumpctl status | head -1", "sleep 2; ./pumpctl status"),
 ("cd /tmp; ./pumpctl pressure 200 | head -1; sleep 1; ./pumpctl status | head -1", "./pumpctl pressure 200; sleep 1; ./pumpctl status   # over-pressure"),
 ("cd /tmp; ./pumpctl clear | head -1", "./pumpctl clear"),
 ("cd /tmp; ./pumpctl stop | head -1", "./pumpctl stop"),
 ("cd /tmp; slay pumpd; ./jitter_probe -p 1000 -n 3000 > v_idle.csv && wc -l v_idle.csv", "./jitter_probe -p 1000 -n 3000 > v_idle.csv   # idle, 1 ms period"),
 ("cd /tmp; ./jitter_probe -p 1000 -n 3000 -l 4 > v_load4.csv && wc -l v_load4.csv", "./jitter_probe -p 1000 -n 3000 -l 4 > v_load4.csv   # 4 busy threads"),
]
out=[]
for cmd,shown in steps:
    o,d=run(cmd); out.append(dict(shown=shown,out=o,dur=d)); print(shown,round(d,1)); print(o)
json.dump(out,open('session.json','w'),indent=1)
