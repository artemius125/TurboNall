from pathlib import Path
import statistics as st
p=Path(__file__).parent
samples={}
results=[]
for line in (p/'run.log').read_text().splitlines():
 if line.startswith("TEST "):
  key=line.split()[1]; data=[]
 if line.startswith('B0AV'):
  a=line.split()
  mv,ma=int(a[2]),int(a[5])
  ma=ma-65536 if ma>32767 else ma
  data.append(-ma*mv/1e6)
 if line.startswith("done "):
  _,m,r,ms,cpu,_=line.split()
  assert key==m+':'+r and len(data)==8
  samples.setdefault(key,[]).append(data)
  results.append([key,len(samples[key]),float(ms),float(cpu),st.mean(data),st.mean(data[2:]),*data])
print('all | excluding first 2 | median | runs')
for key,v in samples.items():
 a=sum(v,[]);b=sum([x[2:] for x in v],[])
 print(key,round(st.mean(a),3),round(st.mean(b),3),round(st.median(b),3),[round(st.mean(x[2:]),2) for x in v])
