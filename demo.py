#!/opt/local/bin/python3.12
import base64,zlib,math,sys,colorsys
def at(y,x,s):print(f'\033[{y};{x}H'+s,end='')
print('\033[2J\033[H',end='')
at(2,5,'\033[1mTurboNall   \033[0m\033[38;2;122;214;201mSnow Leopard   /   Проверка отображения\033[0m')
at(4,5,'Полноцветный режим    24 бита RGB')
for i in range(110):
 r,g,b=colorsys.hsv_to_rgb(i/110,.62,.95)
 at(5,5+i,f'\033[48;2;{int(r*255)};{int(g*255)};{int(b*255)}m ')
at(7,5,'\033[0m┌─────────────────────────────┐    ╭──────────────────────────────────────────────╮')
at(8,5,'│                       │    │  Привет, мир!    ░▒▓█    ▁▂▃▄▅▆▇█   ✓  →  λ  │')
at(9,5,'└─────────────────────────────┘    ╰──────────────────────────────────────────────╯')
at(11,5,'Kitty  /  RGB + zlib')
at(11,49,'Sixel  /  Палитра RGB')
w,h=324,180
buf=bytearray()
for y in range(h):
 for x in range(w):
  t=math.hypot(x-162,y-90)
  f=(math.cos(t/6+math.sin(x/16)*2+y/15)+1)/2
  buf.extend((int(40+140*f),int(100+145*y/h),int(145+100*x/w)))
s=base64.b64encode(zlib.compress(buf)).decode()
for i in range(0,len(s),4096):
 part=s[i:i+4096]
 at(13,5,'\033_G'+(f'a=T,f=24,s={w},v={h},o=z,q=2,' if not i else '')+f'm={int(i+4096<len(s))};'+part+'\033\\')
pal=''.join(f'#{j};2;{10+j*5};{90-j*3};{80+j}' for j in range(16))
out=''
for y in range(30):
 for x in range(27):
  out+=f'#{int(7.5+7*math.sin(x*.29+y*.24))}!12~'
 out+='-'
at(13,49,'\033Pq'+pal+out+'\033\\')
at(24,5,'\033[38;2;122;214;201m●\033[0m  xterm-256color   ·   UTF-8   ·   JetBrains Mono Nerd Font')
at(26,5,'');sys.stdout.flush()
input()
