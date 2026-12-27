"""Compile the user's desktop resources for PICA200. Run from the project root."""
import io, json, math, struct, zipfile
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageOps

root = Path('..').resolve()
if not (root/'desktop-1.0.jar').is_file() and (root.parent/'desktop-1.0.jar').is_file():
    root = root.parent  # Project's DLC/<checkout> layout
jar = zipfile.ZipFile(root/'desktop-1.0.jar')
def read(name):
    p = root/name
    return p.read_bytes() if p.exists() else jar.read(str(name).replace('\\','/'))
def pic(name):
    return Image.open(io.BytesIO(read(name))).convert('RGBA')

from functools import lru_cache
@lru_cache(maxsize=2)
def atlas(folder, name):
    result = {}
    for page in read(folder/(name+'.atlas')).decode().strip().split('\n\n'):
        lines = page.splitlines()
        sheet = pic(folder/lines[0])
        for i,line in enumerate(lines):
            if i==0 or ':' in line: continue
            def pair(n): return map(int,lines[i+n].split(':')[1].split(','))
            x,y=pair(2)
            w,h=pair(3)
            rot='true' in lines[i+1]
            part=sheet.crop((x,y,x+(h if rot else w),y+(w if rot else h)))
            if rot: part=part.transpose(Image.Transpose.ROTATE_270)
            out=Image.new('RGBA',tuple(pair(4)))
            dx,dy=pair(5)
            out.paste(part,(dx,out.height-h-dy))
            result[line]=out
    return result

def transform(b):
    a=math.radians(b.get('rotation',0))
    c,s=math.cos(a),math.sin(a)
    return np.array([[c,-s,b.get('x',0)],[s,c,b.get('y',0)],[0,0,1]]) @ np.diag([b.get('scaleX',1),b.get('scaleY',1),1])

from functools import lru_cache
atlas=lru_cache(None)(atlas)

def tween(track,t,key,base=0):
    if t<track[0]['time']:return base
    for a,b in zip(track,track[1:]):
        if t>=b['time']:continue
        q=(t-a['time'])/(b['time']-a['time'])
        c=a.get('curve')
        if c=='stepped': q=0
        if isinstance(c,list):
            def bez(x,a,b):return 3*x*(1-x)*((1-x)*a+x*b)+x**3
            lo,hi=0,1
            for _ in range(10):
                u=(lo+hi)/2
                if bez(u,c[0],c[2])<q:lo=u
                else:hi=u
            q=bez(u,c[1],c[3])
        start=a.get(key,base)
        delta=b.get(key,base)-start
        if key=='angle':delta=(delta+180)%360-180
        return start+q*delta
    return track[-1].get(key,base)

def spine(folder,phase=0,pose=None):
    stem='skeleton'
    if folder.parent.name=='byrd':stem,folder=folder.name,folder.parent
    j=json.loads(read(folder/(stem+'.json')))
    parts=atlas(folder,stem)
    anim=next((v for k,v in j['animations'].items() if k.lower() in ('idle','idle_2','waving','animation')),None)
    if pose:anim=j['animations'][pose]
    duration=max(track[-1].get('time',0) for b in anim['bones'].values() for track in b.values())
    t=duration*phase
    world={}
    for b in j['bones']:
        for typ,track in anim['bones'].get(b['name'],{}).items():
            if typ=='rotate':b['rotation']=b.get('rotation',0)+tween(track,t,'angle')
            for k in 'xy':
                if typ=='translate':b[k]=b.get(k,0)+tween(track,t,k)
                if typ=='scale':
                    axis='scale'+k.upper()
                    b[axis]=b.get(axis,1)*tween(track,t,k,1)
        world[b['name']]=world.get(b.get('parent'),np.eye(3)) @ transform(b)
    bones=list(world.values())
    canvas=Image.new('RGBA',(1600,1800))
    view=np.array([[1,0,800],[0,-1,1400],[0,0,1]])
    for slot in j['slots']:
        key=slot.get('attachment')
        tracks=anim.get('slots',{}).get(slot['name'],{})
        for f in tracks.get('attachment',[]):
            if f['time']<=t:key=f.get('name')
        for f in tracks.get('color',[]):
            if f['time']<=t:slot['color']=f.get('color','ffffffff')

        a=j['skins']['default'].get(slot['name'],{}).get(key)
        if not a or a.get('type')=='path' or slot.get('color','').endswith('00'): continue
        src=parts[a.get('path',a.get('name',key))]
        w,h=src.size
        bone=world[slot['bone']]
        if 'uvs' not in a:
            local=np.array([[a['width']/w,0,-a['width']/2],[0,-a['height']/h,a['height']/2],[0,0,1]])
            affine=view @ bone @ transform(a) @ local
            if abs(np.linalg.det(affine))<1e-6:continue
            corners=(affine @ [[0,w,w,0],[0,0,h,h],[1]*4])[:2]
            offset=np.floor(corners.min(1)).astype(int)
            size=tuple(np.ceil(corners.max(1)).astype(int)-offset+1)
            affine[:2,2]-=offset
            mat=np.linalg.inv(affine)
            canvas.alpha_composite(src.transform(size,Image.Transform.AFFINE,mat[:2].flatten(),Image.Resampling.BILINEAR),tuple(offset))
            continue
        uv=np.array(a['uvs']).reshape(-1,2)*[w,h]
        verts=a['vertices']
        weighted=len(verts)!=len(a['uvs'])
        track=anim.get('deform',{}).get('default',{}).get(slot['name'],{}).get(key,[])
        def delta(i):
            if not track:return 0
            frames=[]
            for f in track:
                seq=f.get('vertices',[])
                n=i-f.get('offset',0)
                frames.append(dict(f,value=seq[n] if 0<=n<len(seq) else 0))
            return tween(frames,t,'value')
        v=iter(verts)
        idx=0
        def xy():
            nonlocal idx
            idx+=2
            return [next(v)+delta(idx-2),next(v)+delta(idx-1),1]
        points=[]
        for _ in uv:
            if len(a['vertices'])==len(a['uvs']):
                p=bone @ xy()
            else:
                p=sum((bones[next(v)] @ xy())*next(v) for _ in range(next(v)))
            points.append((view @ p)[:2])
        layer=Image.new('RGBA',canvas.size)
        for ids in np.array(a['triangles']).reshape(-1,3):
            xy=np.array(points)[ids]
            lo=np.floor(xy.min(0)).astype(int)
            size=tuple(np.ceil(xy.max(0)).astype(int)-lo+1)
            xy-=lo
            mat=np.linalg.lstsq(np.c_[xy,np.ones(3)],uv[ids],rcond=None)[0].T
            mask=Image.new('L',size)
            ImageDraw.Draw(mask).polygon(list(map(tuple,xy)),fill=255)
            layer.paste(src.transform(size,Image.Transform.AFFINE,mat.flatten(),Image.Resampling.BILINEAR),tuple(lo),mask)
        canvas.alpha_composite(layer)
    return canvas,duration

