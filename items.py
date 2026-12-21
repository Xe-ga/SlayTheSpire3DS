from card_source import jar,io,code,ClassFile
import json,re
from pathlib import Path
def parse(kind,data):
    lang=json.loads(jar.read('localization/rus/'+kind+'.json').decode('utf-8-sig'))
    result=[]
    for line in data.strip().splitlines():
        name,desc=line.split(' ',1)
        cf=ClassFile(io.BytesIO(jar.read('com/megacrit/cardcrawl/'+kind+'/'+name+'.class')))
        c=code(cf,next(m for m in cf.methods if m.name.value=='<init>'))
        if kind=='relics':key,file,tier=c[:3]
        else:key,tier,file=c[2:5]
        result.append((name,lang[key]['NAME'],desc,tier,file))
    return result
relics=parse('relics',"""
BurningBlood После победы +6 ОЗ.
Vajra В начале боя +1 сила.
BagOfPreparation В начале боя взять 2 карты.
Anchor В начале боя 10 блока.
MercuryHourglass Каждый ход 3 урона всем.
GremlinHorn За убийство +1 энергия и карта.
Lantern В начале боя +1 энергия.
BloodVial В начале боя +2 ОЗ.
BagOfMarbles В начале боя 1 уязвимости всем.
Strawberry +7 макс. ОЗ.
Pear +10 макс. ОЗ.
Pantograph Перед боссом +25 ОЗ.
Mango +14 макс. ОЗ.
OldCoin +300 золота.
Ginger Защита от слабости.
HornCleat 14 блока на втором ходу.
Akabeko Первая атака наносит на 8 урона больше.
AncientTeaSet После привала +2 энергии в начале боя.
ArtOfWar Если не было атак, +1 энергия на следующий ход.
Boot Атаки с уроном от 1 до 4 по ОЗ наносят 5.
BronzeScales Возвращает 3 урона за удар.
CentennialPuzzle Потеряв ОЗ впервые за бой, взять 3 карты.
CeramicFish +9 золота за каждую карту, добавленную в колоду.
DreamCatcher После отдыха можно выбрать карту.
HappyFlower Каждый третий ход +1 энергия.
JuzuBracelet Не встретить обычный бой в комнате с вопросом.
MawBank +12 золота за этаж до первой траты в лавке.
MealTicket При входе в лавку +15 ОЗ.
Nunchaku За каждые 10 атак +1 энергия.
OddlySmoothStone В начале боя +1 ловкости.
Orichalcum Если в конце хода нет блока, получить 6.
PenNib Каждая десятая атака наносит двойной урон.
PotionBelt Два дополнительных слота для зелий.
PreservedInsect У элитных врагов на 25% меньше ОЗ.
RedSkull При половине ОЗ или ниже +3 силы.
RegalPillow Дополнительно 15 ОЗ при отдыхе.
SmilingMask Удаление карты всегда стоит 50 золота.
TinyChest Каждая четвёртая комната с вопросом даёт сундук.
ToyOrnithopter +5 ОЗ при использовании зелья.
WarPaint Улучшает 2 случайных навыка.
Whetstone Улучшает 2 случайные атаки.
Courier В лавке скидка 20%. Покупки заменяются товарами.
EternalFeather У костра +3 ОЗ за каждые 5 карт колоды.
FrozenEgg2 Новые таланты улучшены.
InkBottle За каждые 10 сыгранных карт взять карту.
Kunai За каждые 3 атаки в один ход +1 ловкости.
LetterOpener За каждые 3 навыка в один ход 5 урона всем.
Matryoshka В двух следующих сундуках ещё одна реликвия.
MeatOnTheBone После боя при половине ОЗ или ниже +12 ОЗ.
MoltenEgg2 Новые атаки улучшены.
MummifiedHand Талант обнуляет цену случайной карты в руке на ход.
OrnamentalFan За каждые 3 атаки в один ход 4 блока.
PaperFrog Атаки наносят уязвимым врагам на 75% больше урона.
QuestionCard В каждой награде на выбор на одну карту больше.
SelfFormingClay Потеряв ОЗ, получить 3 блока в следующий ход.
Shuriken За каждые 3 атаки в один ход +1 сила.
SingingBowl Вместо карты в награде можно взять +2 макс. ОЗ.
StrikeDummy Карты с меткой Удар наносят на 3 урона больше.
Sundial За каждые 3 перемешивания +2 энергии.
ToxicEgg2 Новые навыки улучшены.
WhiteBeast После боя всегда выпадает зелье.
BirdFacedUrn +2 ОЗ при розыгрыше таланта.
Calipers В начале хода терять только 15 блока.
CaptainsWheel Получить 18 блока на третьем ходу.
CharonsAshes При сжигании карты 3 урона всем.
DeadBranch При сжигании карты добавить случайную карту.
FossilizedHelix Предотвращает первую потерю ОЗ в бою.
Girya У костра можно тренироваться до 3 раз. За каждую тренировку +1 силы.
IceCream Энергия сохраняется между ходами.
IncenseBurner Каждый шестой ход даёт неосязаемость.
LizardTail При гибели один раз восстановить 50% ОЗ.
MagicFlower В бою лечение на 50% сильнее.
PeacePipe У костра можно удалить карту.
Pocketwatch После хода с 3 картами или меньше взять ещё 3 карты.
PrayerWheel Дополнительный выбор карты после обычного боя.
Shovel У костра можно откопать реликвию.
StoneCalendar В конце 7-го хода 52 урона всем.
ThreadAndNeedle В начале боя +4 пластинчатой брони.
Torii Урон от атак по ОЗ от 2 до 5 снижается до 1.
TungstenRod При потере ОЗ потерять на 1 меньше.
Turnip Защищает от хрупкости.
UnceasingTop Если рука пуста в ваш ход, взять карту.
Abacus При перемешивании получить 6 блока.
Brimstone Каждый ход +2 силы герою и +1 врагам.
ChemicalX Эффект карт с ценой X увеличен на 2.
ClockworkSouvenir В начале боя получить 1 Артефакт.
FrozenEye Показывает точный порядок карт добора.
HandDrill При пробитии блока врага наложить 2 уязвимости.
MedicalKit Можно разыгрывать и сжигать неиграбельные статусы.
MembershipCard Все товары в лавке дешевле на 50%.
Sling В начале боя с элитой +2 силы.
StrangeSpoon Вероятность 50% сбросить разыгранную карту вместо сжигания.
Waffle +7 макс. ОЗ и полное лечение.
BlackBlood Заменяет Горящую кровь. После боя +12 ОЗ.
BlackStar Элитные враги дают ещё одну реликвию.
BustedCrown +1 энергия каждый ход. В награде на 2 карты меньше.
CoffeeDripper +1 энергия каждый ход. Нельзя отдыхать.
Ectoplasm +1 энергия каждый ход. Больше нельзя получать золото.
FusionHammer +1 энергия каждый ход. Нельзя ковать.
MarkOfPain +1 энергия каждый ход. В начале боя в добор попадают 2 Раны.
PhilosopherStone +1 энергия каждый ход. У врагов +1 силы.
RunicCube При потере ОЗ взять карту.
RunicDome +1 энергия каждый ход. Намерения врагов скрыты.
RunicPyramid В конце хода рука не сбрасывается.
SacredBark Удваивает силу зелий.
SlaversCollar В боях с элитой и боссом +1 энергия каждый ход.
Sozu +1 энергия каждый ход. Нельзя получать зелья.
VelvetChoker +1 энергия каждый ход. Не более 6 карт за ход.
ChampionsBelt Накладывая уязвимость, добавьте 1 слабости.
GamblingChip В начале боя сбросьте любые карты и возьмите столько же.
WingBoots 3 раза можно перейти на соседний этаж без соединяющего пути.
SneckoEye Ещё 2 карты каждый ход. При доборе стоимость меняется случайно.
OrangePellets Сыграйте талант, атаку и навык за ход, чтобы снять ослабления.
Toolbox В начале боя выберите бесцветную карту из трёх.
Cauldron Выберите зелья из пяти предложенных.
Orrery Получите пять наград с выбором карты.
DollysMirror Добавьте в колоду копию выбранной карты.
BottledFlame Выберите атаку для стартовой руки.
BottledLightning Выберите навык для стартовой руки.
BottledTornado Выберите талант для стартовой руки.
EmptyCage Уберите две карты из колоды.
PandorasBox Превратите все базовые Удары и Обороны в другие карты.
Astrolabe Замените три карты в колоде и улучшите новые карты.
TinyHouse +5 макс. ОЗ, 50 золота, зелье, карта и случайное улучшение.
NeowsLament В первых трёх боях у врагов по 1 ОЗ.
HoveringKite Первый сброс в каждом ходу даёт 1 энергию.
NinjaScroll В начале боя добавляет 3 Заточки.
PaperCrane Слабость снижает урон врагов на 40%.
RingOfTheSerpent Заменяет Кольцо змеи. Каждый ход добор +1.
SnakeRing В первом ходу взять 2 дополнительные карты.
SneckoSkull При наложении яда добавляет ещё 1.
TheSpecimen Яд погибшего врага переносится на случайного живого.
Tingsha При сбросе карты наносит 3 урона случайному врагу.
ToughBandages При сбросе карты даёт 3 блока.
TwistedFunnel В начале боя накладывает 4 яда на всех врагов.
WristBlade Атаки за 0 энергии наносят на 4 урона больше.
CrackedCore В начале боя создаёт Молнию.
DataDisk В начале боя даёт 1 Фокуса.
EmotionChip Если вы потеряли ОЗ, в начале следующего хода сработают все сферы.
FrozenCore Заменяет Треснувшее ядро. В конце хода создаёт Лёд, если есть место.
GoldPlatedCables Первая сфера дополнительно срабатывает в конце хода.
Inserter Каждые два хода даёт одну ячейку для сферы.
NuclearBattery В начале боя создаёт Плазму.
RunicCapacitor В начале боя даёт 3 ячейки для сфер.
SymbioticVirus В начале боя создаёт Тьму.
GoldenIdol За победы в бою вы получаете на 25% больше золота.
BloodyIdol При получении золота вы восстанавливаете 5 ОЗ.
SpiritPoop Духи костра приняли ваше проклятие. Памятный сувенир.
RedMask В начале боя все враги получают 1 Слабости.
Circlet Памятная реликвия из исчерпанного набора.
""")
potions=parse('potions',"""
EnergyPotion +2 энергии.
BlockPotion Получить 12 блока.
BloodPotion Восстановить 20% макс. ОЗ.
Elixir Сжечь любые карты в руке.
HeartOfIron Получить 6 пластинчатой брони.
DexterityPotion +2 ловкости до конца боя.
ExplosivePotion Нанести 10 урона всем врагам.
FirePotion Нанести 20 урона выбранному врагу.
StrengthPotion +2 силы до конца боя.
SwiftPotion Взять 3 карты.
WeakenPotion Наложить 3 слабости на цель.
FearPotion Наложить 3 уязвимости на цель.
AttackPotion Выбрать одну из 3 атак. На этот ход она бесплатна.
SkillPotion Выбрать один из 3 навыков. На этот ход он бесплатен.
PowerPotion Выбрать один из 3 талантов. На этот ход он бесплатен.
ColorlessPotion Выбрать бесцветную карту из 3. На этот ход она бесплатна.
SteroidPotion +5 силы до конца хода.
SpeedPotion +5 ловкости до конца хода.
BlessingOfTheForge Улучшить все карты в руке до конца боя.
RegenPotion Получить 5 регенерации.
AncientPotion Получить 1 Артефакт.
LiquidBronze Получить 3 шипа.
GamblersBrew Сбросить любые карты и взять столько же.
EssenceOfSteel Получить 4 пластинчатой брони.
DuplicationPotion Следующая карта в этом ходу разыгрывается дважды.
DistilledChaosPotion Разыграть 3 карты с верха колоды.
LiquidMemories Вернуть карту из сброса. На этот ход она бесплатна.
CultistPotion Получить 1 Ритуал.
FruitJuice Увеличить макс. ОЗ на 5.
SneckoOil Взять 5 карт и случайно изменить цены в руке.
FairyPotion При гибели автоматически восстановить 30% макс. ОЗ.
SmokeBomb Сбежать из боя без наград. Не действует на босса.
EntropicBrew Заполнить пустые слоты случайными зельями.
PoisonPotion Наложить 6 яда на цель.
CunningPotion Добавить 3 улучшенные Заточки в руку.
GhostInAJar Получить 1 Неосязаемости.
FocusPotion Получить 2 Фокуса.
PotionOfCapacity Получить 2 ячейки для сфер.
EssenceOfDarkness Создать по 1 Тьме за каждую ячейку для сфер.
""")
relics+=[
    ('OddMushroom', 'Странный гриб', 'Уязвимость увеличивает получаемый урон на 25% вместо 50%.', 'SPECIAL', 'mushroom.png'),
    ('WarpedTongs', 'Кривые щипцы', 'В начале хода улучшает случайную карту в руке до конца боя.', 'SPECIAL', 'tongs.png'),
    ('NlothsGift', "Дар Н'лота", 'В награде за бой шанс редкой карты утраивается.', 'SPECIAL', 'nlothsGift.png'),
    ('FaceOfCleric', 'Лицо Клирика', 'После победы в бою вы получаете 1 макс. ОЗ.', 'SPECIAL', 'clericFace.png'),
    ('SsserpentHead', 'Голова З-з-з-з-змея', 'При входе в комнату с вопросом вы получаете 50 золота.', 'SPECIAL', 'serpentHead.png'),
    ('GremlinMask', 'Лик гремлина', 'Начинайте бой с 1 Слабости.', 'SPECIAL', 'gremlinMask.png'),
    ('NlothsMask', "Голодный рот Н'лота", 'Следующий обычный сундук будет пуст.', 'SPECIAL', 'nloth.png'),
    ('CultistMask', 'Маска культиста', 'В начале боя вы издаёте клич культиста.', 'SPECIAL', 'cultistMask.png'),
    ('MutagenicStrength', 'Мутаген силы', 'В начале боя вы получаете 3 Силы до конца хода.', 'SPECIAL', 'mutagen.png'),
    ('MarkOfBloom', 'Метка расцвета', 'Вы больше не можете восстанавливать ОЗ.', 'SPECIAL', 'bloom.png'),
    ('Necronomicon', 'Некрономикон', 'Первая атака стоимостью 2 или больше каждый ход играется дважды.', 'SPECIAL', 'necronomicon.png'),
    ('Nilry', 'Кодекс Нилри', 'В конце хода можно замешать в колоду одну из трёх случайных карт.', 'SPECIAL', 'codex.png'),
    ('Enchiridion', 'Энхиридион', 'В начале боя добавляет в руку случайный бесплатный талант.', 'SPECIAL', 'enchiridion.png'),
    ('Omamori', 'Омамори', 'Игнорирует 2 следующих полученных проклятия.', 'COMMON', 'omamori.png'),
    ('BlueCandle', 'Синяя свеча', 'Проклятия можно играть. Потеряйте 1 ОЗ и сожгите сыгранное проклятие.', 'UNCOMMON', 'blueCandle.png'),
    ('DuVuDoll', 'Кукла ду-ву', 'В начале боя даёт 1 Силы за каждое проклятие в колоде.', 'RARE', 'duvuDoll.png'),
]
relics+=parse("relics","""
PureWater В начале боя добавляет Чудо в руку.
HolyWater Заменяет Чистую воду. В начале боя добавляет 3 Чуда в руку.
Damaru В начале хода даёт 1 Мантру.
CloakClasp В конце хода даёт 1 Защиты за каждую карту в руке.
GoldenEye При Предвидении смотрите ещё 2 карты.
Melange При перемешивании колоды предвидьте 3 карты.
VioletLotus При выходе из Спокойствия получите ещё 1 энергию.
TeardropLocket Начинайте бой в Спокойствии.
Duality За каждую Атаку получите 1 Ловкости до конца хода.
""")
potions+=parse("potions","""
BottledMiracle Добавляет 2 Чуда в руку.
StancePotion Войдите в Гнев или Спокойствие.
Ambrosia Войдите в Божественность.
""")
relics+=parse("relics","""
CursedKey +1 энергия каждый ход. Открывая обычный сундук, получаете проклятие.
CallingBell Даёт особое проклятие и три реликвии.
PrismaticShard В наградах за бой встречаются карты всех цветов и бесцветные карты.
DarkstonePeriapt Когда получаете проклятие, увеличивает максимум ОЗ на 6.
""")
# Port-only definitions are deliberately separate from the original asset index.
dimensional=[
    ('DimensionalCoin','Монета иного измерения','Один раз в каждой лавке можно обменять 1 Play Coin на 25 золота.','SPECIAL',None),
    ('DimensionalDevice','Устройство другого измерения','Раз за бой в свой ход включите 3D, чтобы получить 5 Защиты.','SPECIAL',None),
    ('DimensionalRest','Отдых другого измерения','Раз за бой в свой ход переведите консоль в спящий режим и разбудите её, чтобы восстановить 3 ОЗ.','SPECIAL',None)]
def generate():
    header='#pragma once\n'
    for rows,prefix,offset in [(relics+dimensional,'I_',0),(potions,'P_',1)]:
        header+='enum {\n'+''.join('    '+prefix+name+'='+str(i+offset)+',\n' for i,(name,*_) in enumerate(rows))+'    '+prefix+'END\n};\n'
    def line(row,hook=False):
        name,title,desc,tier,_=row
        return '    {'+json.dumps(title,ensure_ascii=False)+','+json.dumps(desc,ensure_ascii=False)+',R_'+tier+(',r_passive' if hook else '')+'},\n'
    out=''.join(line(row,True) for row in relics[16:]+dimensional)+'};\nconst PotionDef POTIONS[P_END]={ {"","",0},\n'+''.join(line(row) for row in potions)+'};\n'
    return {'source/items.h':header,'source/items.inc':out}
if __name__=='__main__':
    import sys
    if '--check' in sys.argv:
        def instructions(path,method):
            cf=ClassFile(io.BytesIO(jar.read('com/megacrit/cardcrawl/'+path+'.class')))
            return code(cf,next(m for m in cf.methods if m.name.value==method))
        cf=ClassFile(io.BytesIO(jar.read('com/megacrit/cardcrawl/helpers/PotionHelper.class')))
        ops=max((code(cf,m) for m in cf.methods if m.name.value=='getPotions'),key=len)
        listed=[ops[j-1] for j,v in enumerate(ops) if v=='add']
        expected=set(listed[:3]+listed[24:])
        actual=[instructions('potions/'+row[0],'<init>')[2] for row in potions]
        assert expected==set(actual[:-9]) and len(actual)==len(set(actual))
        for i in range(3):
            assert set(actual[len(actual)-9+3*i:len(actual)-6+3*i])==set(listed[3+3*i:6+3*i])
        for family in (relics,potions):
            assert len(set(row[0] for row in family))==len(family)
        for name,title,desc,tier,file in relics:
            assert 'images/relics/'+file in jar.namelist(),file
        print('JAR: four potion pools, relic assets and generated tables')
    for path,s in generate().items():
        if '--check' in sys.argv:assert Path(path).read_text(encoding='utf8')==s
        else:Path(path).write_text(s,encoding='utf8')
    print(len(relics),len(potions))

