"""Emit aligned scenery for live rooms. Static menu renders keep the flattened assets."""
from pathlib import Path
from PIL import Image, ImageFilter, ImageOps
from spine_source import atlas

def scenes():
    layers = {
        "DUNGEON": ("bottom", "midWall mg ceiling"),
        "CITY": ("city", "bg1 mg1 floor ceiling"),
        "COURT": ("city", "bg1 mg1 floor wall chains chainsGlow throne throneGlow ceiling"),
        "BEYOND": ("beyond", "bg1 c2 i1 floor ceiling"),
    }
    fronts={}
    for key,(folder,parts) in layers.items():
        sheet=atlas(Path(folder+"Scene"),"scene")
        back=sheet["bg"].copy()
        def place(canvas,part):
            layer=sheet["mod/"+part]
            canvas.alpha_composite(layer,(0,canvas.height-layer.height))
        for part in parts.split():place(back,part)
        def fit(canvas):
            return ImageOps.fit(canvas,(400,240),Image.Resampling.BICUBIC if folder=="beyond" else Image.Resampling.LANCZOS)
        if folder not in fronts:
            front=Image.new("RGBA",back.size)
            place(front,"fg")
            front=fit(front)
            top=front.getbbox()[1]
            fronts[folder]=front.crop((0,top,400,240))
        rear=fit(back)
        if key=="DUNGEON":
            rear=rear.filter(ImageFilter.UnsharpMask(radius=1.1,percent=58,threshold=3))
        yield "REAR_"+key,rear
    with Path("source/depth_sizes.h").open("w") as out:
        for folder,front in fronts.items():
            name="FRONT_"+folder.upper()
            print("#define",name+"_H",front.height,file=out)
            yield name,front

def refresh():
    # Reuse existing compressed entries unchanged, including the boot region.
    import re,zlib
    from artpack import HEADER,ENTRY,gpu_texture
    header=Path("source/art_ids.h")
    text=header.read_text()
    first=int(re.search(r"ROOM_ORB_OPEN=(\d+)",text)[1])+1
    source=Path("romfs/art.bin")
    data=source.read_bytes()
    magic,count,total,boot=HEADER.unpack_from(data)
    assert magic==b"ART7" and total==len(data) and count>=first
    from power_assets import icons,LEGACY
    layers=list(scenes())
    assert len(layers)==7
    layers+=list(icons())[len(LEGACY):]
    shift=(first+len(layers)-count)*ENTRY.size
    entries=[]
    end=0
    for i in range(first):
        offset,n,*dims=ENTRY.unpack_from(data,HEADER.size+i*ENTRY.size)
        end=max(end,offset+(n&0x7fffffff))
        entries.append(ENTRY.pack(offset+shift,n,*dims))
    chunks=[data[HEADER.size+count*ENTRY.size:end]]
    offset=end+shift
    text=text[:text.index("    ROOM_ORB_OPEN=")].rstrip()+"\n    ROOM_ORB_OPEN="+str(first-1)+",\n"
    for name,im in layers:
        _,(w,h,W,H,pix)=gpu_texture(im,*im.size)
        chunk=zlib.compress(pix,6)
        assert len(chunk)<=600000
        text+="    "+name+"="+str(len(entries))+",\n"
        entries.append(ENTRY.pack(offset,len(chunk),w,h,W,H))
        chunks.append(chunk)
        print(name,w,h,len(chunk))
        offset+=len(chunk)
    blob=HEADER.pack(magic,len(entries),offset,boot+shift)+b"".join(entries+chunks)
    assert len(blob)==offset
    tmp=Path("build/depth.new")
    tmp.write_bytes(blob)
    tmp.replace(source)
    header.write_text(text+"    ART_COUNT="+str(len(entries))+"\n};\n")

if __name__=="__main__":refresh()
