"""Append selection, exhaust, sentry, acquisition and orb cues to the base sound bank."""
import struct,subprocess,zipfile
from pathlib import Path
path=Path("romfs/sfx.bin")
data=path.read_bytes()
p=0
for _ in range(15):
    size=struct.unpack_from('<I',data,p)[0]
    assert 0<size<=65536
    p+=size+4
data=data[:p]
with zipfile.ZipFile('../desktop-1.0.jar') as jar:
    for cue in ("SOTE_SFX_HeavyAtk_v2","STS_SFX_DaggerThrow_2","SOTE_SFX_SlowMagic_BeamShort_v1","SOTE_SFX_ExhaustCard","SOTE_SFX_ThunderclapCard_v1","SOTE_SFX_ObtainCard_v2",
                'orb/STS_SFX_LightningOrb_Channel_v1',
                'orb/STS_SFX_FrostOrb_Channel_v1',
                'orb/STS_SFX_DarkOrb_Channel_v1',
                'orb/STS_SFX_PlasmaOrb_Channel_v1',
                'orb/STS_SFX_LightningOrb_Evoke_v1',
                'orb/STS_SFX_FrostOrb_Evoke_v1',
                'orb/STS_SFX_DarkOrb_Evoke_v1',
                'orb/STS_SFX_PlasmaOrb_Evoke_v1',
                'orb/STS_SFX_LightningOrb_Passive_v1',
                'orb/STS_SFX_FrostOrb_GainDefense_1_v1',
                'orb/STS_SFX_FrostOrb_GainDefense_2_v1',
                'orb/STS_SFX_FrostOrb_GainDefense_3_v1',
                'orb/STS_SFX_GainSlot_v1','SOTE_SFX_Map_1_v3','SOTE_SFX_MapHover_1_v1',
                'SOTE_SFX_MapSelect_1_v1','SOTE_SFX_ShopRugOpen_v1','SOTE_SFX_ShopRugClose_v1',
                'vo/STS_VO_Merchant_2a','vo/STS_VO_Merchant_Kekeke_a','SOTE_SFX_Victory_v1',
                'STS_SFX_BattleStart_1_v1','STS_SFX_BattleStart_Boss_v1',
                'SOTE_SFX_UpgradeCard_v1','vo/STS_VO_Neow_1a','vo/STS_VO_Neow_2a',
                'vo/STS_VO_Neow_3a','STS_DeathStinger_v4_SFX',
                'STS_SFX_AwakenedOnePounce_v2','STS_SFX_AwakenedOne3Atk_v1',
                'vo/STS_VO_AwakenedOne_1_v2','vo/STS_VO_AwakenedOne_3_v2',
                'STS_SFX_DarklingRegrow_v2','STS_SFX_DarklingRegrow_2_v2',
                'watcher/STS_SFX_Watcher-Select_v2','watcher/STS_SFX_Watcher-Calm_v2',
                'watcher/STS_SFX_Watcher-Wrath_v2','watcher/STS_SFX_Watcher-Divinity_v3','watcher/STS_SFX_Watcher-Mantra_v3'):
        raw=jar.read("audio/sound/"+cue+".ogg")
        pcm=subprocess.run(["ffmpeg","-v","error","-i","pipe:0","-af","afade=t=out:st=1.3:d=0.17","-t","1.48","-ar","22050","-ac","1","-f","s16le","pipe:1"],input=raw,capture_output=True,check=True).stdout
        print(cue,len(pcm))
        assert 0<len(pcm)<=65536
        data+=struct.pack("<I",len(pcm))+pcm
path.write_bytes(data)
