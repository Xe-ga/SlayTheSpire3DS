import sys,io,zipfile,re
sys.path.insert(0,'.testlibs')
from jawa.cf import ClassFile
jar=zipfile.ZipFile('../desktop-1.0.jar')
def code(cf,m):
 a=[]
 for i in m.code.disassemble():
    op=i.mnemonic
    if i.operands and op.startswith(('get','put','invoke','ldc','new','checkcast')):
        c=cf.constants[i.operands[0].value]
        if hasattr(c,'name_and_type'):op=('=' if op.startswith('put') else '')+c.name_and_type.name.value
        elif hasattr(c,'string'):op=c.string.value
        elif hasattr(c,'value'):op=str(c.value)
        else:op=c.name.value.split('/')[-1]
    elif i.operands:op+=':'+str(getattr(i.operands[0],'value',''))
    if op not in ('aload_0','dup','return'):a.append(op.replace('iconst_','').replace('bipush:','').replace('fconst_',''))
 return a
def scan(color="red"):
 for path in jar.namelist():
    if ('/cards/'+color+'/' not in path and not (color=='green' and path.endswith('/Shiv.class'))) or not path.endswith('.class') or '$' in path:continue
    cf=ClassFile(io.BytesIO(jar.read(path)))
    methods={m.name.value:code(cf,m) for m in cf.methods if m.code}
    yield path.split('/')[-1][:-6],methods
if __name__=='__main__':
 for name,m in scan():
    c=m['<init>'];u=m['upgrade']
    print(name,' '.join(c[c.index('<init>')+1:]),'|',' '.join(u[3:]))
