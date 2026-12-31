from pathlib import Path
from struct import unpack_from
def read(p):
 b=Path(p).read_bytes()
 def u(fmt,at):return unpack_from('<'+fmt,b,at)
 pe=u('I',60)[0]
 cnt=u('H',pe+6)[0]
 off=pe+24
 sect=off+u('H',pe+20)[0]
 def rva(v):
  for s in range(sect,sect+40*cnt,40):
   sz,r,len1,f=u('IIII',s+8)
   if r<=v<r+max(sz,len1):return f+v-r
  raise ValueError(v)
 ed=rva(u('I',off+(112 if u('H',off)[0]==523 else 96))[0])
 base,n,nm,func,names,ords=u('IIIIII',ed+16)
 assert n==nm
 out={}
 for i in range(n):
  at=rva(u('I',rva(names)+4*i)[0])
  out[b[at:b.index(b'\0',at)].decode()]=base+u('H',rva(ords)+2*i)[0]
 return out
if __name__=='__main__':
 for arch in ('System32','SysWOW64'):
  r=read(Path('C:/Windows')/arch/'opengl32.dll')
  print(arch,len(r),[(k,v) for k,v in r.items() if not k.startswith('gl')])
