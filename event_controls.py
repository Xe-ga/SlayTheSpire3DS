"""3DS-specific prompts, absent from the desktop language files."""
from event_languages import languages,read,keys,clean

prompts = """Крутить|Проведите стилусом по колесу и отпустите.|Найдите пары. Совпавшие карты попадут в колоду.|Макс. ОЗ
Spin|Flick the wheel with the stylus and release.|Find pairs to add the matching cards to your deck.|Max HP
Drehen|Streiche mit dem Stift über das Rad und lass los.|Finde Paare, um die Karten ins Deck zu legen.|Max. LP
Tourner|Faites glisser le stylet sur la roue et relâchez.|Trouvez les paires pour ajouter les cartes à votre deck.|PV max.
Girar|Desliza el lápiz por la rueda y suéltalo.|Encuentra parejas para añadir cartas a tu mazo.|PV máx.
Gira|Scorri la ruota con lo stilo e rilascia.|Trova le coppie per aggiungere le carte al mazzo.|PS max
Girar|Deslize a caneta pela roda e solte.|Encontre pares para adicionar as cartas ao baralho.|PV máx.
Zakręć|Przesuń rysik po kole i puść.|Znajdź pary, by dodać karty do talii.|Maks. PŻ
Крутити|Проведіть стилусом по колесу й відпустіть.|Знайдіть пари, щоб додати карти до колоди.|Макс. ОЗ
Çevir|Kalemi çark üzerinde kaydırıp bırak.|Kartları destene eklemek için çiftleri bul.|Maks. Can
Draaien|Veeg met de stylus over het wiel en laat los.|Zoek paren om kaarten aan je stapel toe te voegen.|Max. LP
Pyöritä|Pyyhkäise pyörää kosketuskynällä ja irrota ote.|Etsi pareja lisätäksesi kortteja pakkaan.|Maks. HP
Spinn|Sveip over hjulet med pennen og slipp.|Finn par for å legge kort i kortstokken.|Maks HP
Turnu|Glitu la grifelon sur la rado kaj lasu ĝin.|Trovu parojn por aldoni kartojn al la ludkartaro.|Maks. VP
Putar|Geser pena di roda lalu lepaskan.|Cari pasangan untuk menambahkan kartu ke dek.|HP maks.
Zavrti|Prevuci olovkom preko točka i pusti.|Pronađi parove da dodaš karte u špil.|Maks. HP
Заврти|Превуци оловком преко точка и пусти.|Пронађи парове да додаш карте у шпил.|Макс. HP
Γύρισε|Σύρε τη γραφίδα στον τροχό και άφησέ την.|Βρες ζευγάρια για να προσθέσεις κάρτες στην τράπουλα.|Μέγ. Ζωή
Quay|Vuốt bút trên vòng quay rồi thả ra.|Tìm các cặp để thêm lá bài vào bộ bài.|HP tối đa
หมุน|ใช้ปากกาลากบนวงล้อแล้วปล่อย|จับคู่ไพ่เพื่อเพิ่มไพ่ลงในสำรับ|พลังชีวิตสูงสุด
回す|ホイールをタッチペンではじいてください。|同じカードを２枚めくるとデッキに加わります。|最大HP
回す|ホイールをタッチペンではじいてください。|同じカードを２枚めくるとデッキに加わります。|最大HP
돌리기|터치펜으로 바퀴를 밀고 놓으세요.|같은 카드 두 장을 찾으면 덱에 추가됩니다.|최대 체력
旋转|用触控笔轻扫转盘后松开。|找出相同的一对牌，即可将其加入牌组。|最大生命
旋轉|用觸控筆滑動轉盤後放開。|找出相同的一對牌，即可將其加入牌組。|最大生命""".splitlines()
assert len(prompts)==len(languages)

def localize(tr,code):
    from scene_pack import lines
    tr.update({f"!scene{i}":v for i,v in enumerate(lines(code))})
    spin,flick,pairs,maximum=prompts[languages.index(code)].split('|')
    pages=read(code)
    for index,key in enumerate(keys):
        if key:tr[f'!title{index}']=clean(pages[key]['NAME'])
    o=pages[keys[33]]['OPTIONS']
    tr['A  Крутить колесо']='A  '+spin
    tr['Колесо вращается...']=read(code)[keys[34]]['NAME']+'...'
    tr['Проведите стилусом по колесу и отпустите.']=flick
    tr['Найдите пары. Совпавшие карты попадут в колоду.']=pairs
    tr['Осталось попыток  %d']=clean(o[3])+' %d'
    tr['ОЗ']='ОЗ|HP|LP|PV|PV|PS|PV|PŻ|ОЗ|Can|LP|HP|HP|VP|HP|HP|HP|Ζωή|HP|พลังชีวิต|HP|HP|체력|生命|生命'.split('|')[languages.index(code)]
    tr['ОЗ %+d    ']=tr['ОЗ']+' %+d    '
    tr['Макс. ОЗ %+d    ']=maximum+' %+d    '
    tr['Золото %+d    ']=tr['Золото']+' %+d    '
    tr['Убрана карта «%s»    ']='- %s    '
    tr['Удалено карт  %d']='- %d'
    tr['Ещё %d']='+ %d'
