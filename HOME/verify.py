"""Read packaged data back. No console or converter is needed to run this."""
from pathlib import Path
import re,struct,math,json,hashlib,wave
BASE=Path(__file__).resolve().parent
def read32(b,o):return struct.unpack_from('<I',b,o)[0]
def ptr(b,o):return o+struct.unpack_from('<i',b,o)[0]
def string(b,o):
    a=ptr(b,o)
    return b[a:b.index(b'\0',a)].decode()

def unlz(b):
    assert b[0]==17
    count=int.from_bytes(b[1:4],'little')
    assert 0<count<=0x80000
    out=bytearray()
    p=4
    while len(out)<count:
        control=b[p];p+=1
        for shift in reversed(range(8)):
            if len(out)==count:break
            if not control&(1<<shift):
                out.append(b[p]);p+=1
                continue
            k=b[p]>>4
            length,extra=(3,17) if k==0 else (4,273) if k==1 else (2,1)
            packed=int.from_bytes(b[p:p+length],'big')
            p+=length
            span=extra+((packed>>12)&((1<<(length*8-16))-1) if length>2 else k)
            dist=(packed&4095)+1
            assert dist<=len(out) and len(out)+span<=count
            for _ in range(span):out.append(out[-dist])
    return bytes(out)

def check_buffers(b,strict=True):
    """Walk the actual CGFX pointers, including shared buffers in the four cards."""
    assert b[:4]==b'CGFX' and read32(b,12)==len(b)<=0x80000
    assert read32(b,16)==2 and b[20:24]==b'DATA'
    imag=20+read32(b,24)
    assert b[imag:imag+4]==b'IMAG'
    if strict:
        assert (imag+8)%128==0, 'Misaligned IMAG. Rebuild with python HOME/build_banner.py --aligned'
        assert imag+read32(b,imag+4)==len(b), 'IMAG size must include the 8-byte header'

    def single_dict(off):
        assert read32(b,off)==1
        d=ptr(b,off+4)
        assert b[d:d+4]==b'DICT' and read32(b,d+8)==1
        return ptr(b,d+40)

    def entries(off):
        table=ptr(b,off+4)
        return [ptr(b,table+i*4) for i in range(read32(b,off))]

    blocks={}
    def buffer(length_field):
        addr=ptr(b,length_field+4)
        size=read32(b,length_field)
        assert size and imag+8<=addr<addr+size<=len(b)
        if strict:
            assert addr%128==0, f'Misaligned IMAG buffer at {addr}'
        blocks[length_field+4]=b[addr:addr+size]
        return blocks[length_field+4]

    tex=single_dict(36)
    assert b[tex+4:tex+8]==b'TXOB' and read32(b,tex+52)==4
    img=ptr(b,tex+56)
    assert struct.unpack_from('<II',b,img)==(256,256)
    assert len(buffer(img+8))==256*256*2
    table=single_dict(44)
    assert b[table+4:table+8]==b'LUTS'
    buffer(single_dict(table+24)+12)

    cmd=single_dict(28)
    assert b[cmd+4:cmd+8]==b'CMDL'
    for shape in entries(cmd+196):
        assert read32(b,shape)==0x10000001
        ps,=entries(shape+44)
        prim,=entries(ps+12)
        index,=entries(prim)
        assert read32(b,index)==0x1403
        idx=buffer(index+8)
        assert len(idx)%6==0
        streams={}
        for v in entries(shape+56):
            assert read32(b,v)==0x40000001 and read32(b,v+36)==0x1406
            kind=read32(b,v+4)
            width=read32(b,v+40)
            data=buffer(v+20)
            assert width=={0:3,1:3,4:2}[kind] and len(data)%(4*width)==0
            streams[kind]=len(data)//(4*width)
        assert set(streams)=={0,1,4} and len(set(streams.values()))==1
        assert max(i for i, in struct.iter_unpack('<H',idx))<streams[0]
    if strict:
        spans=sorted(set((ptr(b,p),len(buf)) for p,buf in blocks.items()))
        cur=imag+8
        for start,size in spans:
            assert start==cur
            cur=start+size+(-size%128)
            assert not any(b[start+size:cur])
        assert cur==len(b)
        print('IMAG',len(spans),'buffers aligned to 128, texture offset',ptr(b,img+12))
    return blocks

def compare_layout(old,new):
    """Ignore only padding, buffer pointers and section lengths."""
    def normalized(b,strict):
        buffers=check_buffers(b,strict)
        header=bytearray(b[:20+read32(b,24)])
        for pos in (12,24,*buffers):
            struct.pack_into('<I',header,pos,0)
        return header.rstrip(b'\0'),buffers
    assert normalized(old,False)==normalized(new,True)
    print('All scene data unchanged apart from buffer layout')

def check_orbit(tracks):
    assert len(tracks)==10
    for name,frames in tracks.items():
        if name.endswith('Form'):
            # Card faces also spin locally. Verify the direction of travel in XZ.
            angles=[math.atan2(p[0],p[2]) for p,_,_ in frames]
        else:
            angles=[r[1] for _,r,_ in frames]
        turns=-1 if name=='TheSpire' else 3 if name=='SunCrown' else 2
        delta=[math.remainder(y-x,math.tau) for x,y in zip(angles,angles[1:])]
        assert all(d*turns>0 for d in delta),name
        assert math.isclose(sum(delta),turns*math.tau,abs_tol=1e-5),name
        assert all(s==[1,1,1] for _,_,s in frames)
        assert all(abs(x-y)<1e-5 for x,y in zip(frames[0][0],frames[-1][0]))

def check_rig(b,folder):
    orbit=folder.resolve()==BASE/'Orbit'
    ticks=1680 if orbit else 960
    assert b[:4]==b'CGFX' and read32(b,12)==len(b)<=0x80000
    assert b.count(b'CMDL')==b.count(b'CANM')==1
    cmd=b.index(b'CMDL')-4
    can=b.index(b'CANM')-4
    assert string(b,cmd+12)==string(b,can+12)=='COMMON'
    assert read32(b,can+20)==1 and struct.unpack_from('<f',b,can+24)[0]==ticks
    tracks=json.loads((folder/'motion.json').read_text())
    static=set()
    if orbit:
        check_orbit(tracks)
    elif folder!=BASE:
        static={'TheSpire'}
        assert 'StormFront' in tracks and 'TheSpire' not in tracks
        doc=json.loads((folder/'Spire.gltf').read_text())
        i=next(i for i,node in enumerate(doc['nodes']) if node['name']=='TheSpire')
        assert not any(ch['target']['node']==i for anim in doc['animations'] for ch in anim['channels'])
        assert not {'translation','rotation','scale','matrix'}.intersection(doc['nodes'][i])
        assert all(frame[2]==[1,1,1] for frames in tracks.values() for frame in frames)
    assert len(tracks)==read32(b,can+28)==(10 if orbit else 9)
    names=[]
    count=0
    for match in re.finditer(b'SOBJ',b):
        p=match.start()-4
        if read32(b,p)==0x1000000:
            name=string(b,p+112)
            assert string(b,p+12)==name+'_Ember'
            names.append(name)
        elif read32(b,p)==0x10000001:
            assert read32(b,p+44)==1
            ps=ptr(b,ptr(b,p+48))
            assert read32(b,ps)==1 and read32(b,ps+8)==0
            assert read32(b,p+56)==3
            count+=1
    assert count==len(names) and set(names)==set(tracks)|static and len(names)==len(set(names))
    d=ptr(b,can+32)
    assert b[d:d+4]==b'DICT'
    members=set()
    assert read32(b,d+8)==len(tracks)
    for i in range(len(tracks)):
        q=d+28+i*16
        name=string(b,q+8)
        m=ptr(b,q+12)
        assert name==string(b,m+4) and read32(b,m+16)==5
        members.add(name)
        for channel,off in [(0,48),(1,32),(2,20)]:
            for j in range(3):
                vals=[key[channel][j] for key in tracks[name]]
                addr=m+off+j*4
                if read32(b,addr)==0:
                    assert len(set(vals))==1
                    continue
                cr=ptr(b,addr)
                assert struct.unpack_from('<ff',b,cr)==(0.,ticks)
                assert read32(b,cr+16)==1
                seg=ptr(b,cr+20)
                assert read32(b,seg+12)==len(vals)
                for n,value in enumerate(vals):
                    tick,v=struct.unpack_from('<ff',b,seg+20+n*8)
                    assert tick==n*ticks/(len(vals)-1) and abs(v-value)<.00001
                diff=vals[-1]-vals[0]
                assert abs(math.remainder(diff,math.tau) if channel==1 else diff)<.00001
    assert members==set(tracks)
    print('CGFX',len(b),'bytes,',len(tracks),'rigid animated parts, COMMON,',ticks,'ticks, loop verified')

def check_matte(smdh):
    if __package__:
        from .icon_sky import sky565
    else:
        from icon_sky import sky565
    for n,offset in [(24,0x2040),(48,0x24c0)]:
        rows=[set() for _ in range(n)]
        for i in range(n*n):
            x=i//64%(n//8)*8+(i&1)+((i>>1)&2)+((i>>2)&4)
            y=i//(n*8)*8+((i>>1)&1)+((i>>2)&2)+((i>>3)&4)
            if struct.unpack_from('<H',smdh,offset+2*i)[0]!=sky565(x,y,n):
                rows[y].add(x)
        assert all(row=={n-1-x for x in row} for row in rows)
        occupied=[i for i,row in enumerate(rows) if row]
        assert min(occupied)==n-1-max(occupied)==n//24
        assert min(set.union(*rows))==n//12
    print('Both RGB565 silhouettes centered, woven neutral background')

def check_flat(model,folder):
    """Check the stock CGFX and all texels packed in its 8x8 Morton tiles."""
    from PIL import Image
    assert model[:4]==b'CGFX' and read32(model,12)==len(model)<=0x80000
    assert b'CANM' not in model and model.count(b'CMDL')==1
    assert string(model,model.index(b'CMDL')+8)=='COMMON'
    tx=model.rindex(b'TXOB')-4
    assert struct.unpack_from('<II',model,tx+24)==(128,256)
    assert read32(model,tx+68)==256*128*2
    start=ptr(model,tx+72)
    with Image.open(folder/'panel.png') as panel:
        assert panel.size==(256,128) and panel.mode=='RGB'
        rgb=panel.load()
        for i in range(256*128):
            x=i//64%32*8+(i&1)+((i>>1)&2)+((i>>2)&4)
            y=i//2048*8+((i>>1)&1)+((i>>2)&2)+((i>>3)&4)
            r,g,b=rgb[x,y]
            rgba4=(r>>4)<<12 | (g>>4)<<8 | (b>>4)<<4 | 15
            assert struct.unpack_from('<H',model,start+i*2)[0]==rgba4,(x,y)
    print('Stock CGFX',len(model),'bytes, 256x128 RGBA4 verified, no animation')

def check_resources(folder=BASE,require_alignment=False):
    classic=folder.resolve()==BASE/'Classic'
    aligned=folder.resolve()==BASE/'Aligned'
    orbit=folder.resolve()==BASE/'Orbit'
    smdh=(folder/'Spire.smdh').read_bytes()
    assert smdh[:4]==b'SMDH' and len(smdh)==0x36c0 and read32(smdh,0x2028)==(0x105 if classic else 0x125)
    for n in range(16):
        s=8+0x200*n
        title=[smdh[s+x:s+y].decode('utf-16le').rstrip('\0') for x,y in ((0,128),(128,384),(384,512))]
        assert title==['Slay the Spire','Slay the Spire','Mega Crit']
    for icon in (smdh[0x2040:0x24c0],smdh[0x24c0:]):
        assert len(set(icon))>16
    if orbit:check_matte(smdh)
    b=(folder/'Spire.bnr').read_bytes()
    assert b.startswith(b'CBMD') and read32(b,8)==0x88
    sound=read32(b,0x84)
    model=unlz(b[136:sound])
    if classic:
        assert not any(b[12:0x84])
        check_flat(model,folder)
    else:
        assert model==(folder/'Spire.cgfx').read_bytes()
        check_rig(model,BASE/'Universal' if aligned else folder)
        if aligned or orbit or require_alignment:
            check_buffers(model)
    a=b[sound:]
    assert a[:4]==b'CWAV' and len(a)==read32(a,12)
    info=read32(a,24)
    assert a[info:info+4]==b'INFO' and a[info+8]==1
    rate,_,samples,_,channels=struct.unpack_from('<5I',a,info+12)
    assert rate==(22050 if classic else 44100) and channels==2 and 0<samples<=3*rate
    with wave.open(str(folder/'Spire.wav'),'rb') as w:
        assert (w.getnchannels(),w.getsampwidth(),w.getframerate(),w.getnframes())==(2,2,rate,samples)
        pcm=w.readframes(samples)
    raw=read32(a,36)
    assert a[raw:raw+4]==b'DATA'
    for i in range(channels):
        block=info+28+read32(a,info+36+i*8)
        start=raw+8+read32(a,block+4)
        expected=bytearray(samples*2)
        expected[::2]=pcm[2*i::4]
        expected[1::2]=pcm[2*i+1::4]
        assert a[start:start+2*samples]==expected
    print('SMDH 16 titles, 24/48 icons, CWAV stereo',rate,'Hz',samples/rate,'s')

def check_launch(rom,files):
    assert hashlib.sha256(rom[0x200:0x600]).digest()==rom[0x160:0x180]
    for offset,digest in ((0x1a0,0x1c0),(0x1b0,0x1e0)):
        start,size,count=struct.unpack_from('<III',rom,offset)
        assert 0<count<=size and (start+size)*512<=len(rom)
        assert hashlib.sha256(rom[start*512:(start+count)*512]).digest()==rom[digest:digest+32]
    assert rom[0x20d]&2, 'Missing SD application flag'
    for aci in (0x400,0x800):
        assert rom[aci+0x48]&0x80, 'Missing sdmc:/ permission'
    services={rom[p:p+8].rstrip(b'\0') for p in range(0x450,0x570,8)}
    assert {b'APT:U',b'cfg:u',b'fs:USER',b'gsp::Gpu',b'hid:USER',b'dsp::DSP',b'ptm:u'}<=services
    assert len(files.get('logo',b''))==8192 and any(files['logo'])
    assert read32(rom,0x1b4)>0
    print('SD application, DirectSdmc, services, RomFS and ExeFS launch logo verified')

def check_exefs(rom,folder=BASE):
    assert rom[0x100:0x104]==b'NCCH'
    start=read32(rom,0x1a0)*512
    exe=rom[start:start+read32(rom,0x1a4)*512]
    files={}
    for i in range(10):
        n,pos,size=struct.unpack_from('<8sII',exe,i*16)
        if not size:continue
        key=n.rstrip(b'\0').decode()
        data=exe[512+pos:512+pos+size]
        assert len(data)==size and hashlib.sha256(data).digest()==exe[480-i*32:512-i*32]
        files[key]=data
    assert files['banner']==(folder/'Spire.bnr').read_bytes()
    assert files['icon']==(folder/'Spire.smdh').read_bytes()
    assert files['.code']
    print('ExeFS',[(k,len(v)) for k,v in files.items()])
    return files

def content(f):
    b=Path(f).read_bytes()
    h,_,_,a,t,c,_,size=struct.unpack_from('<IHHIIIIQ',b)
    off=sum((v+63)&~63 for v in (h,a,t,c))
    return b[off:off+size]
if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser()
    variant=parser.add_mutually_exclusive_group()
    variant.add_argument('--universal',action='store_true')
    variant.add_argument('--classic',action='store_true')
    variant.add_argument('--aligned',action='store_true')
    variant.add_argument('--orbit',action='store_true')
    parser.add_argument('cia',nargs='?')
    parser.add_argument('original',nargs='?')
    args=parser.parse_args()
    home=BASE/'Orbit' if args.orbit else BASE/'Classic' if args.classic else BASE/'Aligned' if args.aligned else BASE/'Universal' if args.universal else BASE
    check_resources(home)
    if args.cia:
        rom=content(args.cia)
        files=check_exefs(rom,home)
        if args.orbit:check_launch(rom,files)
        if args.original:
            old=content(args.original)
            def section(r,offset):
                start,n=struct.unpack_from('<II',r,offset)
                return r[start*512:(start+n)*512]
            assert section(rom,0x1b0)==section(old,0x1b0)
            assert files['.code'] in section(old,0x1a0)
            assert old[0x118:0x120]==rom[0x118:0x120]
            print('Game binary, RomFS and title ID match previous build')
            if args.orbit:
                before=check_exefs(old,BASE/'Aligned')['banner']
                after=files['banner']
                assert before[read32(before,0x84):]==after[read32(after,0x84):]
            if args.aligned:
                prior=check_exefs(old,BASE/'Universal')
                before,after=prior['banner'],files['banner']
                assert prior['icon']==files['icon']
                assert before[read32(before,0x84):]==after[read32(after,0x84):]
                compare_layout(unlz(before[136:]),unlz(after[136:]))
