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

def page(images):
    for factor in (1,.88,.8,.72,.65,.58,.5,.45,.4,.35,.3):
        pos={}
        x=y=row=0
        for name,img in sorted(images.items(),key=lambda t:-t[1].height):
            w,h=[max(1,round(factor*k)) for k in img.size]
            if x+w+4>512:x=0;y+=row;row=0
            if w+4>512 or y+h+4>512:break
            pos[name]=(x+2,y+2,w,h)
            x+=w+4;row=max(row,h+4)
        else:break
    assert len(pos)==len(images)
    W,H=[max(8,1<<(max(p[k]+p[k+2]+2 for p in pos.values())-1).bit_length()) for k in (0,1)]
    sheet=Image.new('RGBA',(W,H))
    for name,(x,y,w,h) in pos.items():
        sheet.paste(images[name].resize((w,h),Image.Resampling.LANCZOS),(x,y))
    y,x=np.indices((H,W))
    idx=((y//8)*(W//8)+x//8)*64
    for k in range(3):idx+=((x>>k&1)+2*(y>>k&1))<<(2*k)
    pixels=np.empty((W*H,4),np.uint8)
    pixels[idx]=np.asarray(sheet)[:,:,::-1]
    return pos,W,H,pixels

def compile_actor(i,folder,stem,j,clips):
    frames=sample(i,j,clips)
    ids={b['name']:k for k,b in enumerate(j['bones'])}
    keys=sorted({key for seq in frames.values() for _,order in seq for key,_,_ in order})
    parts=atlas(folder,stem)
    shapes={};images={}
    for sid,name in keys:
        slot=j['slots'][sid]
        group=j['skins']['default'][slot['name']]
        a=next(a for key,a in group.items() if a.get('name',key)==name)
        path=a.get('path',name)
        images[path]=parts[path]
        shapes[sid,name]=a,path,ids[slot['bone']]
    pos,W,H,pixels=page(images)
    weights=[];points=[];indices=[];bounds={};boneids={}
    # Keep particle emitters even when no mesh vertex is bound to them.
    sockets={39:['fireslot','lefteyefireslot','righteyefireslot'],40:['fireslot'],
             55:['eye0','eye1','eye2'],59:['Eye','Hips']}
    for name in sockets.get(i,[]):boneids[ids[name]]=len(boneids)
    for key,(a,path,bone) in shapes.items():
        x,y,w,h=pos[path]
        first=len(points);begin=len(weights)
        if 'uvs' in a:
            uv=np.array(a['uvs']).reshape(-1,2)
            it=iter(a['vertices'])
            weighted=len(a['vertices'])!=len(a['uvs'])
            faces=a['triangles']
        else:
            uv=np.array([[0,0],[0,1],[1,1],[1,0]])
            faces=[0,1,2,0,2,3]
            local=(uv-.5)*[a['width'],-a['height']]
            it=iter((np.c_[local,np.ones(4)]@transform(a).T)[:,:2].flatten())
            weighted=False
        for u,v in uv:
            start=len(weights)
            for _ in range(next(it) if weighted else 1):
                b=next(it) if weighted else bone
                weights.append((boneids.setdefault(b,len(boneids)),next(it),next(it),next(it) if weighted else 1))
            points.append(((x+u*w)/W,1-(y+v*h)/H,start,len(weights)-start))
        assert next(it,None) is None
        bounds[key]=begin,len(weights),first,len(points),len(indices),len(faces)
        indices.extend(first+k for k in faces)
    assert len(indices)%3==0
    # Each frame holds bone transforms, sparse deformation channels and ordered draw spans.
    bonecols=list(boneids)
    spans=max(len(order) for seq in frames.values() for _,order in seq)
    blob=bytearray(64)
    for w in weights:blob.extend(struct.pack('<I3f',*w))
    for p in points:blob.extend(struct.pack('<ffHH',*p))
    blob.extend(np.asarray(indices,dtype='<u2').tobytes())
    def align():blob.extend(bytes(-len(blob)%4))
    offsets=[0]*5
    refs=[]
    for c,seq in frames.items():
        align()
        offsets[c]=len(blob)
        deform=np.zeros((len(seq),len(weights)*2),np.float32)
        draws=bytearray()
        mats=np.array([m[bonecols] for m,_ in seq],dtype='<f4')
        for t,(m,order) in enumerate(seq):
            for key,color,d in order:
                begin,end,first,last,idx,num=bounds[key]
                if len(d):
                    assert len(d)==(end-begin)*2,(i,key,len(d),end-begin)
                    deform[t,2*begin:2*end]=d
                draws.extend(struct.pack('<HHI',idx,num,color))
            draws.extend(bytes((spans-len(order))*8))
            if c or t%4==0:
                a=np.array(weights)
                local=np.c_[a[:,1:3]+deform[t].reshape(-1,2),np.ones(len(a))]
                xy=np.einsum('nij,nj->ni',mats[t,a[:,0].astype(int)],local)*a[:,3,None]
                xy=np.add.reduceat(xy,[p[2] for p in points])
                visible=np.concatenate([xy[bounds[k][2]:bounds[k][3]] for k,col,_ in order if col>>24>100])
                lo=visible.min(0);hi=visible.max(0)
                if c==0:
                    refs.append([*lo,*hi])
                elif c!=3:
                    # Bound full-body lunges to the smaller 3DS battlefield.
                    left,floor=np.min(refs,0)[:2];right,top=np.max(refs,0)[2:]
                    dx=(lo[0]+hi[0]-left-right)*.5
                    limit=(right-left)*(.30 if c==2 else .23)
                    mats[t,:,0,2]+=np.clip(dx,-limit,limit)-dx
                    if i not in (8,25,27):
                        mats[t,:,1,2]+=max(0,floor-lo[1]-(top-floor)*.04)
        cols=np.flatnonzero(np.any(deform,axis=0))
        blob.extend(struct.pack('<II',len(seq)-1,len(cols)))
        blob.extend(np.asarray(cols,dtype='<u2').tobytes());align()
        blob.extend(mats.tobytes())
        blob.extend(draws)
        blob.extend(deform[:,cols].astype('<f4').tobytes())
    x0,y0=np.min(refs,0)[:2];x1,y1=np.max(refs,0)[2:]
    ref=[(x0+x1)/2,y0,x1-x0,y1-y0]
    if i==24:ref=[-67,-11,304,231]
    if i==2:ref=[22,14,269,290]
    assert len(bonecols)<=192 and len(weights)<=3584 and len(points)<=960 and len(indices)<=3600
    assert len(blob)<=1048576 and all(np.isfinite(ref)) and min(ref[2:])>0
    struct.pack_into('<HxB6I4f5I',blob,0,len(bonecols),len(sockets.get(i,[])),len(points),len(weights),len(indices),spans,W,H,*ref,*offsets)
    print(i,len(points),len(weights),len(indices),len(blob),[round(v) for v in ref])
    return bytes(blob),pixels.tobytes()

chunks=[]
for i,args in enumerate(models):
    chunks.append(compile_actor(i,*args))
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
