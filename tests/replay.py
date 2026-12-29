#!/opt/local/bin/python3.12
import struct,time,os,sys,tty
os.chdir(os.path.dirname(os.path.abspath(__file__)))
tty.setraw(0)
f=open('oc.dat','rb')
packets=[]
while d:=f.read(4):packets.append(f.read(struct.unpack('<I',d)[0]))
def send(b):os.write(1,b)
time.sleep(.6)
for b in packets:send(b);time.sleep(.077)
time.sleep(3)
send(b'\033[?25l\033[48;2;10;10;10m\033[2J')
for r in range(1,28):send((f'\033[{r};4H\033[38;2;124;178;236m  {r:02}   \033[38;2;219;226;240mAirTerm   Привет, мир!    Build     ─────────   running   %     0123456789').encode())
time.sleep(.4)
for i in range(180):
 send(f'\033[1;99H{i:03}\033[27;99H{i:03}'.encode());time.sleep(.05)
time.sleep(3)
