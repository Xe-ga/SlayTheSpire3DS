// Keep patch-only labels in the executable so the installed 1.0.3 RomFS still works.
// Order follows langCodes in languages.h.
typedef struct {const char *spacing,*title,*standard,*wide,*rewards,*skip,*modes[3];} PatchText;
static const PatchText communityText[]={
    {"Расстояние до врагов", "Расстояние между героем и врагами", "Стандартное", "Увеличенное", "Награды", "Пропустить реликвию босса?", {"Стандарт", "Ежедневная вылазка", "Свободная игра"}},
    {"Enemy spacing", "Hero and enemy spacing", "Standard", "Increased", "Rewards", "Skip the boss relic?", {"Standard", "Daily Climb", "Custom"}},
    {"Gegnerabstand", "Abstand zwischen Held und Gegnern", "Standard", "Größer", "Belohnungen", "Bossrelikt überspringen?", {"Standard", "Run des Tages", "Spezialmodus"}},
    {"Distance des ennemis", "Distance entre le héros et les ennemis", "Normale", "Augmentée", "Récompenses", "Passer la relique de boss ?", {"Classique", "Défi Quotidien", "Personnalisé"}},
    {"Distancia al enemigo", "Distancia entre el héroe y los enemigos", "Normal", "Ampliada", "Recompensas", "¿Omitir la reliquia del jefe?", {"Estándar", "Ascenso Diario", "Partida Personalizada"}},
    {"Distanza dai nemici", "Distanza tra eroe e nemici", "Normale", "Aumentata", "Ricompense", "Saltare la reliquia del boss?", {"Gioca", "Sfida del Giorno", "Partita Personalizzata"}},
    {"Distância dos inimigos", "Distância entre o herói e os inimigos", "Normal", "Maior", "Recompensas", "Pular a relíquia do chefe?", {"Padrão", "Escalada Diária", "Personalizada"}},
    {"Odstęp od wrogów", "Odległość między bohaterem a wrogami", "Zwykła", "Zwiększona", "Nagrody", "Pominąć relikt bossa?", {"Wyprawa", "Wyzwanie Dnia", "Tryb Dowolny"}},
    {"Відстань до ворогів", "Відстань між героєм і ворогами", "Стандартна", "Збільшена", "Нагороди", "Пропустити реліквію боса?", {"Стандартна", "Щоденний виклик", "Своя гра"}},
    {"Düşman mesafesi", "Kahraman ile düşmanlar arası mesafe", "Normal", "Artırılmış", "Ödüller", "Patron yadigarı atlansın mı?", {"Standart", "Günlük Tırmanış", "Özel"}},
    {"Afstand tot vijanden", "Afstand tussen held en vijanden", "Standaard", "Groter", "Beloningen", "Baasrelikwie overslaan?", {"Standaard", "Dagelijkse Uitdaging", "Aangepast"}},
    {"Etäisyys vihollisiin", "Sankarin ja vihollisten väli", "Tavallinen", "Suurempi", "Palkinnot", "Ohitetaanko pomon reliikki?", {"Peruspeli", "Päivän nousu", "Kustomoitu"}},
    {"Fiendeavstand", "Avstand mellom helt og fiender", "Standard", "Økt", "Belønninger", "Hoppe over bossrelikvien?", {"Standard", "Daglig utfordring", "Tilpasset spill"}},
    {"Distanco al malamikoj", "Distanco inter heroo kaj malamikoj", "Normala", "Pli granda", "Rekompencoj", "Preterlasi la relikvon de la estro?", {"Normala", "Ĉiutaga grimpo", "Laŭplaĉa"}},
    {"Jarak musuh", "Jarak antara pahlawan dan musuh", "Standar", "Lebih jauh", "Hadiah", "Lewati relik bos?", {"Standar", "Dakian Harian", "Spesial"}},
    {"Razmak od neprijatelja", "Razmak između junaka i neprijatelja", "Standardni", "Veći", "Nagrade", "Preskočiti relikviju šefa?", {"Uobičajeno", "Dnevni pohod", "Proizvoljno"}},
    {"Размак од непријатеља", "Размак између јунака и непријатеља", "Стандардни", "Већи", "Награде", "Прескочити реликвију шефа?", {"Уобичајено", "Дневни поход", "Произвољно"}},
    {"Απόσταση εχθρών", "Απόσταση μεταξύ ήρωα και εχθρών", "Κανονική", "Αυξημένη", "Ανταμοιβές", "Παράλειψη κειμηλίου αρχηγού;", {"Κανονικό", "Ημερήσια Άνοδος", "Αυτοσχέδιο"}},
    {"Khoảng cách kẻ địch", "Khoảng cách giữa anh hùng và kẻ địch", "Mặc định", "Xa hơn", "Phần thưởng", "Bỏ qua cổ vật của trùm?", {"Tiêu chuẩn", "Leo Hàng ngày", "Tự chọn"}},
    {"ระยะห่างศัตรู", "ระยะห่างระหว่างตัวละครกับศัตรู", "ปกติ", "เพิ่มขึ้น", "รางวัล", "ข้ามวัตถุโบราณของบอสหรือไม่?", {"มาตรฐาน", "การผจญภัยรายวัน", "กำหนดเอง"}},
    {"敵との距離", "自分と敵の距離", "標準", "広い", "報酬", "ボスレリックをスキップしますか？", {"スタンダード", "デイリー チャレンジ", "カスタム"}},
    {"敵との距離", "自分と敵の距離", "標準", "広い", "報酬", "ボスレリックをスキップしますか？", {"スタンダード", "デイリー クライム", "カスタム"}},
    {"적과의 거리", "영웅과 적 사이의 거리", "기본", "증가", "보상", "보스 유물을 포기할까요?", {"일반", "일일 도전", "사용자 설정"}},
    {"敌人间距", "角色与敌人的距离", "标准", "加大", "奖励", "跳过首领遗物？", {"标准模式", "每日挑战", "自定模式"}},
    {"敵人間距", "角色與敵人的距離", "標準", "加大", "獎勵", "跳過首領遺物？", {"標準模式", "每日挑戰", "自訂模式"}},
};
_Static_assert(sizeof communityText/sizeof *communityText==LANG_COUNT,"All locales");
#define PATCH_TEXT (communityText[uiLang])
