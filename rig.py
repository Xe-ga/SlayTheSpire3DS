"""Build per-actor animation and texture pages for the 3DS."""
from spine_source import Path,read,atlas,transform,json,np,Image
from motion import RIGS as ACTORS,CLIPS,rig_folder
import subprocess,struct,io,zlib,os
root=Path("build/rigs")
root.mkdir(parents=True,exist_ok=True)
models=[]
manifest=[]
for i,name in enumerate(ACTORS):
    folder=rig_folder(i,name)
    stem=folder.name if folder.parent.name=='byrd' else 'skeleton'
    if stem!='skeleton':folder=folder.parent
    raw=read(folder/(stem+'.json'))
    j=json.loads(raw)
    (root/f'{i}.json').write_bytes(raw)
    lookup={k.lower():k for k in j['animations']}
    clips={k:next(lookup[a] for a in group if a in lookup) for k,group in enumerate(CLIPS) if any(a in lookup for a in group)}
    if i>=45:
        for key,alts in enumerate([['idle_closed'],['hurt','damaged'],['attack_1','explode','speak'],['idle_open'],['sumon']]):
            for a in alts:
                if a in lookup:clips.setdefault(key,lookup[a])
        clips=dict(sorted(clips.items()))
    assert 0 in clips,name
    models.append((folder,stem,j,clips))
    manifest.append('|'.join([str(i),*clips.values()]))
(root/'list.txt').write_text(chr(10).join(manifest))
jar='../desktop-1.0.jar'
if not os.environ.get('STS_STEAM_JAVA'):
    subprocess.run(['javac','-proc:none','-cp',jar,'-d',str(root),'RigSampler.java'],check=True)
subprocess.run([os.environ.get('STS_STEAM_JAVA','java'),'-cp',str(root)+os.pathsep+jar,'RigSampler'],check=True)

def sample(i,j,clips):
    f=io.BytesIO((root/f'{i}.raw').read_bytes())
    def integer():return struct.unpack('>i',f.read(4))[0]
    result={}
    for c in clips:
        frames=[]
        for _ in range(integer()):
            mat=np.frombuffer(f.read(24*len(j['bones'])),dtype='>f4').reshape(-1,2,3)
            assert np.isfinite(mat).all()
            order=[]
            while (sid:=integer())>=0:
                name=f.read(int.from_bytes(f.read(2),'big')).decode()
                color=integer()&0xffffffff
                delta=np.frombuffer(f.read(4*integer()),dtype='>f4')
                if name.split('/')[-1].lower().startswith('shadow') or name=='images/netshadow':continue
                order.append(((sid,name),color,delta))
            frames.append((mat,order))
        result[c]=frames
    assert not f.read()
    return result

from rig_format import compile_actor
chunks=[]
for i,args in enumerate(models):
    chunks.append(compile_actor(i,*args,sample))
with open('build/rig.new','wb') as f:
    f.write(struct.pack('<4sI',b'RIG3',len(chunks)))
    f.write(bytes(24*len(chunks)))
    entries=[]
    for parts in chunks:
        for data in parts:
            compressed=zlib.compress(data,6)
            assert len(compressed)<=524288
            entries.append((f.tell(),len(compressed),len(data)))
            f.write(compressed)
    f.seek(8)
    for e in entries:f.write(struct.pack('<III',*e))
print('clips',sum(len(m[3]) for m in models),'limits',max(e[1] for e in entries),max(e[2] for e in entries))
Path('build/rig.new').replace('romfs/rig.bin')

with open('source/extra_motion.h','w') as f:
    print('static const unsigned short extraTicks[][5]={',file=f)
    for data,_ in chunks[45:]:
        keys=struct.unpack_from('<5I',data,44)
        print('{'+','.join(str(round(2.5*struct.unpack_from('<I',data,k)[0])) if k else '0' for k in keys)+'},',file=f)
    print('};',file=f)
