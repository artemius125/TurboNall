import statistics as s,sys
for path in sys.argv[1:]:
 a={}
 for l in open(path):
  if len(l.split())!=5 or not l.split()[0].isdigit(): continue
  r,m,i,t,c=map(float,l.split());a.setdefault((int(r),int(m)),[]).append((t,c))
 for k,v in sorted(a.items()):
  t,c=zip(*v);print(k,*[round(x,3) for x in (min(t),s.median(t),max(t),s.median(c))])
