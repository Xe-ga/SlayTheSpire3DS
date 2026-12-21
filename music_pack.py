"""Build independent 1024-byte IMA blocks for streamed NDSP music."""
from pathlib import Path
from zipfile import ZipFile
import subprocess,struct,sys
tracks=['MenuTheme_NewMix_v1','Level1_NewMix_v1','Level2_NewMix_v1','Level3_v2','Act4_BGM_v2',
        'Boss1_NewMix_v1','Boss2_NewMix_v1','Boss3_NewMix_v1','Boss4_v6','EliteBoss_NewMix_v1',
        'Merchant_NewMix_v1','Shrine_NewMix_v1','Credits_v5','Logo']
if __name__=='__main__':
    dst=Path('romfs/music')
    dst.mkdir(exist_ok=True)
    with ZipFile('../desktop-1.0.jar') as jar:
        for i,key in enumerate(tracks):
            if '--intro' in sys.argv and i<12:continue
            raw=jar.read('audio/sound/SOTE_Logo_Echoing_ShortTail.ogg' if key=='Logo' else 'audio/music/STS_'+key+'.ogg')
            padding=['-af','apad=whole_dur=5'] if key=='Logo' else []
            wav=subprocess.check_output(['ffmpeg','-v','error','-i','pipe:0',*padding,'-ac','1','-ar','22050','-c:a','adpcm_ima_wav','-block_size','1024','-f','wav','pipe:1'],input=raw)
            assert wav[:4]==b'RIFF' and struct.unpack_from('<HHI',wav,20)==(17,1,22050)
            assert struct.unpack_from('<H',wav,32)[0]==1024
            pcm=wav[wav.index(b'data')+8:]
            assert len(pcm)%1024==0 and len(pcm)>8192 and max(pcm[2::1024])<=88
            (dst/f'{i}.ima').write_bytes(pcm)
            print(i,key,len(pcm))
