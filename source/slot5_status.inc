// The same ID follows each power from the card glossary to its HUD and notices.
static const char *hermit_power_name(int icon){
    switch(icon){
#include "../build/hermit_powers.h"
    case POW_blur:return uiLang?"Blur":"Неуловимость";
    case HM_POW_stun:return uiLang?"Stunned":"Оглушение";
    default:return NULL;
    }
}
static int hermit_card_power(int id){
    switch(BASE(id)){
    case H_Dissolve:return POW_blur;
    case H_TrackingShot:case H_EyeOfTheStorm:return HM_POW_concentration;
    case H_Gestalt:case H_HeroicBravado:return HM_POW_rugged;
    case H_PistolWhip:case H_Feint:return HM_POW_bruise;
    case H_Horror:return HM_POW_horror;
    case H_NoHoldsBarred:return HM_POW_hold_barred;
    case H_DeadOrAlive:return HM_POW_bounty;
    case H_RoundhouseKick:return HM_POW_stun;
    case H_Reprieve:return HM_POW_reprieve;
    case H_ShadowCloak:return HM_POW_shadow_cloak;
    case H_TakeAim:return HM_POW_take_aim;
    case H_Snipe:return HM_POW_snipe;
    case H_Adapt:return HM_POW_adapt;
    case H_Brawl:return HM_POW_brawl;
    case H_Coalescence:return HM_POW_coalescence;
    case H_Combo:return HM_POW_combo;
    case H_Determination:return HM_POW_determination;
    case H_FatalDesire:return HM_POW_fatal_desire;
    case H_HighNoon:return HM_POW_high_noon;
    case H_Maintenance:return HM_POW_maintenance;
    case H_OverwhelmingPower:return HM_POW_overwhelming_power;
    case H_EternalForm:return HM_POW_power_eternal;
    case H_BigShot:return HM_POW_smoking_barrel;
    default:return 0;
    }
}
// Brief descriptions fit the small screen beside their respective icons.
// The card itself supplies the numeric values, including upgraded values.
static const char *hermit_power_help(int icon){
    switch(icon){
    case POW_blur:return uiLang?"Keep your Block at the start of your next two turns.":"Защита сохраняется в начале двух следующих ходов.";
    case HM_POW_concentration:return S5_TXT_AIM_HELP;
    case HM_POW_rugged:return S5_TXT_WARD_HELP;
    case HM_POW_bruise:return S5_TXT_MARKS_HELP;
    case HM_POW_horror:return uiLang?"Bruise stays on the enemy for one more turn.":"Травма остаётся на враге ещё на один ход.";
    case HM_POW_hold_barred:return uiLang?"Lose energy at the start of your next turn.":"В начале следующего хода получите меньше энергии.";
    case HM_POW_bounty:return uiLang?"A fatal hit awards gold. Elites and bosses pay more.":"За добивание получите золото. За элиту и боссов платят больше.";
    case HM_POW_stun:return uiLang?"The enemy skips its next action.":"Враг пропустит следующее действие.";
    case HM_POW_reprieve:return uiLang?"Healing cannot exceed your maximum HP.":"Лечение ограничено максимальным запасом ОЗ.";
    case HM_POW_shadow_cloak:return uiLang?"Gain Block whenever you draw or Exhaust a Curse.":"Получайте защиту за каждый добор или сжигание проклятия.";
    case HM_POW_take_aim:return uiLang?"Start each turn with Concentration.":"В начале каждого хода получайте Концентрацию.";
    case HM_POW_snipe:return uiLang?"Trigger the next Dead On bonus twice this turn.":"Следующий бонус «В яблочко» в этом ходу сработает дважды.";
    case HM_POW_adapt:return uiLang?"Exhaust cards at turn start for 8 Block each.":"В начале хода можно сжечь карты и получить по 8 защиты за каждую.";
    case HM_POW_brawl:return uiLang?"Apply Bruise to all enemies at turn start.":"В начале хода накладывает Травму на всех врагов.";
    case HM_POW_coalescence:return uiLang?"Choose cards to keep in your hand for the next turn.":"Выберите карты, которые останутся в руке на следующий ход.";
    case HM_POW_combo:return uiLang?"The first cards to trigger Dead On each turn return to your hand.":"Первые карты с бонусом «В яблочко» в каждом ходу возвращаются в руку.";
    case HM_POW_determination:return uiLang?"Gain Strength when you receive a debuff.":"Получайте силу, когда на вас накладывают ослабление.";
    case HM_POW_fatal_desire:return uiLang?"Draw extra cards and add Injury to your hand each turn.":"Каждый ход берите больше карт и получайте в руку «Травму».";
    case HM_POW_high_noon:return uiLang?"Draw when you play Strike or Defend.":"Берите карты при розыгрыше «Удара» или «Обороны».";
    case HM_POW_maintenance:return uiLang?"Your Strikes deal more damage this combat.":"До конца боя ваши «Удары» наносят больше урона.";
    case HM_POW_overwhelming_power:return uiLang?"Lose HP if you end a turn with no energy.":"Теряйте ОЗ, если заканчиваете ход без энергии.";
    case HM_POW_power_eternal:return uiLang?"The first playable cards drawn each turn cost 1 less that turn.":"Первые доступные для розыгрыша карты при доборе в начале хода стоят на 1 меньше.";
    case HM_POW_smoking_barrel:return uiLang?"Each Dead On bonus adds damage to your next attack.":"Каждый бонус «В яблочко» усиливает следующую атаку.";
    default:return "";
    }
}
