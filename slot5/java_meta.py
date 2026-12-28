"""Read constant fields and straight-line constructor instructions, never load JVM code."""
from struct import unpack_from
from pathlib import Path
import os,zipfile,json,re
z=zipfile.ZipFile(Path(os.environ['DOWNFALL'])/'package/EvilWithin-modded.jar')
def meta(kind,lang='eng'):
    return json.loads(z.read('hermitResources/localization/'+lang+'/'+kind+'Strings.json').decode('utf-8-sig'))
def read(key,owners=False):
    data=z.read('hermit/'+key+'.class')
    p=8
    def take(n):
        nonlocal p
        x=data[p:p+n];p+=n
        return x
    def u(n=2):return int.from_bytes(take(n),'big')
    cp=[None];n=u()
    while len(cp)<n:
        t=u(1)
        if t==1:v=take(u()).decode('utf-8','replace')
        elif t==3:v=int.from_bytes(take(4),'big',signed=True)
        elif t==4:v=unpack_from('>f',take(4))[0]
        elif t in [5,6]:cp.append(None);v=take(8)
        elif t in [7,8,16,19,20]:v=(u(),)
        elif t in [9,10,11,12,17,18]:v=(u(),u()) if t!=12 else (u(),u(),0)
        elif t==15:v=(u(1),u())
        else:raise ValueError(t)
        cp.append(v)
    def s(i):
        v=cp[i]
        if not isinstance(v,tuple):return v
        if owners and len(v)==2:return str(s(v[0]))+"."+str(s(v[1]))
        return s(v[1] if len(v)==2 else v[0])
    take(6);take(2*u())
    fields={}; methods={}
    for k in range(2):
        for _ in range(u()):
            take(2);name=s(u());take(2)
            for a in range(u()):
                attr=s(u());buf=take(u(4))
                if attr=='ConstantValue':fields[name]=s(int.from_bytes(buf,'big'))
                if attr!='Code':continue
                code=buf[8:8+unpack_from('>I',buf,4)[0]];i=0;ops=[]
                while i<len(code):
                    op=code[i];i+=1
                    length=1 if op in [16,18,169,188] or 21<=op<=25 or 54<=op<=58 else 2 if op in [17,19,20,132,187,189,192,193,198,199] or 153<=op<=168 or 178<=op<=184 else 4 if op in [185,186,200,201] else 3 if op==197 else 0
                    if op in [170,171,196]:break
                    arg=int.from_bytes(code[i:i+length],'big',signed=op in [16,17])
                    if 2<=op<=8:ops.append(op-3)
                    elif op in [16,17]:ops.append(arg)
                    elif op in [18,19,20,187,189,192,193] or 178<=op<=185:
                        val=s(arg if length<=2 else arg>>16)
                        ops.append(('=' if op in (179,181) else '')+str(val) if op>=178 else val)
                    elif op==96:ops.append('+')
                    i+=length
                methods[name]=ops
    return fields,methods
if __name__=='__main__':
    import sys
    f,m=read(sys.argv[1]);print(f)
    for name in sys.argv[2:]:print(name,*m.get(name,[]))
