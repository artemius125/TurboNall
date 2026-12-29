#!/opt/local/bin/python3.12
import sys,time
def at(r,c,s):print(f'\033[{r};{c}H'+s,end='')
at(1,1,'\033[2J\033[?25l\033]2;build.example.org\007')
mint='\033[38;2;104;225;199m'
blue='\033[38;2;128;178;252m'
faint='\033[38;2;145;163;186m'
plain='\033[0m'
at(2,5,mint+'dev@build'+plain+'   ~/src/turbonall   '+blue+' main')
at(4,5,faint+'$ '+plain+'make check')
at(6,5,'\033[1mTurboNall    '+plain+faint+'Mac OS X 10.6.8    /    Intel Core 2 Duo')
at(8,5,faint+'╭'+'─'*72+'╮')
for j,(name,msg) in enumerate([('UTF-8','Привет, мир!    →    東京'),('Nerd Font','                '),('Core Text','Аа Бб Вв    λ    Ω    ∑'),('Blocks','▁▂▃▄▅▆▇█    ░▒▓█')]):
 at(9+j,5,faint+'│   '+plain+name.ljust(17)+blue+msg)
 at(9+j,69,mint+'✓  OK    '+faint+'│')
at(13,5,faint+'╰'+'─'*72+'╯')
at(15,5,plain+'True Color    '+faint+'24-bit RGB')
for i in range(74):
 t=i/73
 a,b=((95,219,191),(107,154,250)) if t<=.5 else ((107,154,250),(210,147,244))
 q=t*2 if t<=.5 else t*2-1
 rgb=';'.join(str(round(x+(y-x)*q)) for x,y in zip(a,b))
 at(16,5+i,'\033[48;2;'+rgb+'m ')
at(18,5,plain+mint+'✓  '+plain+'Проверка завершена')
at(20,5,mint+'dev@build'+plain+'   ~/src/turbonall   $ \033[?25h')
sys.stdout.flush()
input()
