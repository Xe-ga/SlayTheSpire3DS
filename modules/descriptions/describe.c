/*
 * Описания карт: русский текст UTF-8 и диапазоны подсветки.
 *
 * Модуль только форматирует готовые числа и ничего не рассчитывает.
 * Нет кучи, VLA, изменяемых глобальных данных, локали и float.
 * Измерение и вывод выполняет один и тот же код: писатель без буфера считает,
 * писатель с буфером ещё и записывает, поэтому длины всегда совпадают.
 *
 * Файл хранится в UTF-8 (для MSVC нужен ключ /utf-8).
 */
#include "describe.h"

#define MAX_EFFECTS 32
#define MAX_AMOUNT 99999
#define MAX_HITS 99

/* ---------- Писатель ---------- */

typedef struct {
    char *buf;        /* NULL при измерении */
    cd_span *styles;  /* NULL при измерении */
    size_t bytes;
    size_t spans;
    int capital;      /* следующая буква начинает предложение */
} writer;

static void put_byte(writer *w, unsigned char byte)
{
    if (w->buf != NULL)
        w->buf[w->bytes] = (char)byte;
    w->bytes++;
}

/* Все фразы хранятся со строчной буквы; заглавной становится только первая. */
static void put_text(writer *w, const char *text)
{
    const unsigned char *p = (const unsigned char *)text;

    if (w->capital && *p != 0) {
        w->capital = 0;
        if (p[0] == 0xD0 && p[1] >= 0xB0 && p[1] <= 0xBF) {        /* а..п */
            put_byte(w, 0xD0);
            put_byte(w, (unsigned char)(p[1] - 0x20));
            p += 2;
        } else if (p[0] == 0xD1 && p[1] >= 0x80 && p[1] <= 0x8F) { /* р..я */
            put_byte(w, 0xD0);
            put_byte(w, (unsigned char)(p[1] + 0x20));
            p += 2;
        }
    }
    while (*p != 0)
        put_byte(w, *p++);
}

/* Диапазон от begin до текущей позиции. CD_PLAIN диапазонов не создаёт. */
static void mark(writer *w, size_t begin, cd_style style)
{
    if (style == CD_PLAIN)
        return;
    if (w->styles != NULL) {
        w->styles[w->spans].begin = begin;
        w->styles[w->spans].end = w->bytes;
        w->styles[w->spans].style = style;
    }
    w->spans++;
}

static void put_styled(writer *w, const char *text, cd_style style)
{
    size_t begin = w->bytes;

    put_text(w, text);
    mark(w, begin, style);
}

/* ---------- Числа ---------- */

typedef enum { SIGN_NONE, SIGN_PLUS, SIGN_MINUS, SIGN_OF_VALUE } sign_mode;

typedef struct {
    int value;
    cd_style style;
} shown;

/* Знак входит в диапазон числа. */
static void put_number(writer *w, shown number, sign_mode sign)
{
    char digits[10];
    int count = 0;
    int rest = number.value < 0 ? -number.value : number.value;
    size_t begin = w->bytes;

    w->capital = 0;
    if (sign == SIGN_MINUS || (sign == SIGN_OF_VALUE && number.value < 0))
        put_byte(w, '-');
    else if (sign != SIGN_NONE)
        put_byte(w, '+');
    do {
        digits[count++] = (char)('0' + rest % 10);
        rest /= 10;
    } while (rest != 0);
    while (count > 0)
        put_byte(w, (unsigned char)digits[--count]);
    mark(w, begin, number.style);
}

static cd_style compare(int value, int reference, int less_is_better)
{
    if (value == reference)
        return CD_PLAIN;
    return (value > reference) != (less_is_better != 0) ? CD_UP : CD_DOWN;
}

/* Какое число показать и чем оно отличается. Бой важнее улучшения. */
static shown choose(const cd_request *r, const cd_value *v, int less_is_better)
{
    int active = r->upgraded ? v->upgraded : v->base;
    shown result;

    result.value = r->combat ? v->current : active;
    result.style = compare(result.value, active, less_is_better);
    if (result.style == CD_PLAIN)
        result.style = compare(active, v->base, less_is_better);
    return result;
}

/* ---------- Словарь ---------- */

/* Формы для 1, 2 и 5: «1 карту», «2 карты», «5 карт». */
typedef struct {
    const char *one, *few, *many;
} forms;

static const char *plural(int n, const forms *f)
{
    int tens = n % 100;
    int ones = n % 10;

    if (tens >= 11 && tens <= 14)
        return f->many;
    if (ones == 1)
        return f->one;
    if (ones >= 2 && ones <= 4)
        return f->few;
    return f->many;
}

/* Фраза «prefix число link noun suffix». */
typedef struct {
    const char *prefix;
    sign_mode sign;
    const char *link;
    forms noun;
    const char *suffix;
} phrase;

typedef struct {
    cd_style noun_style;
    int less_is_better;
    phrase text[2];   /* [0] обычный режим, [1] краткий */
} pattern;

static const forms times = { "раз", "раза", "раз" };

/* Строки таблицы идут в порядке cd_op; операции без числа пусты. */
static const pattern patterns[] = {
    /* CD_DAMAGE */
    { CD_PLAIN, 0, {
        { "наносит ", SIGN_NONE, " ", { "урон", "урона", "урона" }, "" },
        { "", SIGN_NONE, " ", { "урон", "урона", "урона" }, "" } } },
    /* CD_BLOCK */
    { CD_KEYWORD, 0, {
        { "получите ", SIGN_NONE, " ", { "защиту", "защиты", "защиты" }, "" },
        { "", SIGN_PLUS, " ", { "защита", "защиты", "защиты" }, "" } } },
    /* CD_DRAW */
    { CD_PLAIN, 0, {
        { "возьмите ", SIGN_NONE, " ", { "карту", "карты", "карт" }, "" },
        { "взять ", SIGN_NONE, " ", { "карту", "карты", "карт" }, "" } } },
    /* CD_WEAK */
    { CD_KEYWORD, 0, {
        { "накладывает ", SIGN_NONE, " ",
          { "слабость", "слабости", "слабости" }, "" },
        { "", SIGN_NONE, " ", { "слабость", "слабости", "слабости" }, "" } } },
    /* CD_VULN */
    { CD_KEYWORD, 0, {
        { "накладывает ", SIGN_NONE, " ",
          { "уязвимость", "уязвимости", "уязвимости" }, "" },
        { "", SIGN_NONE, " ",
          { "уязвимость", "уязвимости", "уязвимости" }, "" } } },
    /* CD_POWER */
    { CD_KEYWORD, 0, {
        { "получите ", SIGN_OF_VALUE, " к ", { "силе", "силе", "силе" }, "" },
        { "", SIGN_OF_VALUE, " к ", { "силе", "силе", "силе" }, "" } } },
    /* CD_ENERGY */
    { CD_RESOURCE, 0, {
        { "получите ", SIGN_NONE, " ", { "энергию", "энергии", "энергии" }, "" },
        { "", SIGN_PLUS, " ", { "энергия", "энергии", "энергии" }, "" } } },
    /* CD_HEAL */
    { CD_PLAIN, 0, {
        { "восстановите ", SIGN_NONE, " ",
          { "здоровье", "здоровья", "здоровья" }, "" },
        { "", SIGN_PLUS, " ", { "здоровье", "здоровья", "здоровья" }, "" } } },
    /* CD_LOSE_HP */
    { CD_PLAIN, 1, {
        { "потеряйте ", SIGN_NONE, " ",
          { "здоровье", "здоровья", "здоровья" }, "" },
        { "", SIGN_MINUS, " ", { "здоровье", "здоровья", "здоровья" }, "" } } },
    /* CD_BURN */
    { CD_PLAIN, 0, {
        { "", SIGN_NONE, "", { "", "", "" }, "" },
        { "", SIGN_NONE, "", { "", "", "" }, "" } } },
    /* CD_REPEAT */
    { CD_PLAIN, 0, {
        { "следующая карта срабатывает ещё ", SIGN_NONE, " ",
          { "раз", "раза", "раз" }, "" },
        { "следующая карта: ещё ", SIGN_NONE, " ",
          { "раз", "раза", "раз" }, "" } } },
    /* CD_COPY */
    { CD_PLAIN, 0, {
        { "создайте ", SIGN_NONE, " ", { "копию", "копии", "копий" },
          " следующей карты" },
        { "", SIGN_NONE, " ", { "копия", "копии", "копий" },
          " следующей карты" } } },
    /* CD_DISCARD */
    { CD_PLAIN, 1, {
        { "сбросьте ", SIGN_NONE, " ", { "карту", "карты", "карт" },
          " из руки" },
        { "сброс: ", SIGN_NONE, " ", { "карта", "карты", "карт" },
          " из руки" } } }
};

/* ---------- Фразы ---------- */

static void put_condition(writer *w, cd_when when, int compact)
{
    switch (when) {
    case CD_IF_WEAK:
        put_text(w, compact ? "при " : "если у цели есть ");
        put_styled(w, compact ? "слабости" : "слабость", CD_KEYWORD);
        put_text(w, compact ? " цели: " : ", ");
        break;
    case CD_IF_BLOCK:
        put_text(w, compact ? "при вашей " : "если у вас есть ");
        put_styled(w, compact ? "защите" : "защита", CD_KEYWORD);
        put_text(w, compact ? ": " : ", ");
        break;
    case CD_IF_KILL:
        put_text(w, compact ? "при убийстве: " : "если цель погибает, ");
        break;
    case CD_TURN_START:
        put_text(w, compact ? "начало хода: " : "в начале хода ");
        break;
    case CD_ALWAYS:
        break;
    }
}

/* Одиночная цель урона не называется: так задано в smoke.c. */
static void put_damage_tail(writer *w, const cd_request *r, const cd_effect *e)
{
    shown hits = choose(r, &e->hits, 0);

    if (e->target == CD_ALL)
        put_text(w, " всем врагам");
    else if (e->target == CD_RANDOM)
        put_text(w, " случайному врагу");
    if (hits.value == 1)
        return;
    put_text(w, " ");
    put_number(w, hits, SIGN_NONE);
    put_text(w, " ");
    put_text(w, plural(hits.value, &times));
    if (e->target == CD_RANDOM)
        put_text(w, r->compact ? ", цель каждый раз заново"
                               : ", цель каждый раз выбирается заново");
}

static void put_armor_damage(writer *w, const cd_request *r, const cd_effect *e)
{
    shown damage;

    put_text(w, r->compact ? "урон, равный вашей "
                           : "наносит урон, равный вашей ");
    put_styled(w, "защите", CD_KEYWORD);
    if (!r->combat)
        return;
    /* Печатной базы у формулы нет, поэтому сравнивать число не с чем. */
    damage.value = e->amount.current;
    damage.style = CD_PLAIN;
    put_text(w, r->compact ? " (" : " (сейчас ");
    put_number(w, damage, SIGN_NONE);
    put_text(w, ")");
}

static void put_pattern(writer *w, const cd_request *r, const cd_effect *e)
{
    const pattern *p = &patterns[e->op];
    const phrase *t = &p->text[r->compact];
    shown amount = choose(r, &e->amount, p->less_is_better);

    put_text(w, t->prefix);
    put_number(w, amount, t->sign);
    put_text(w, t->link);
    put_styled(w, plural(amount.value, &t->noun), p->noun_style);
    put_text(w, t->suffix);
    if (e->op == CD_DAMAGE)
        put_damage_tail(w, r, e);
    else if (e->op == CD_WEAK || e->op == CD_VULN)
        put_text(w, e->target == CD_ALL ? " на всех врагов" : " на цель");
}

static void put_effect(writer *w, const cd_request *r, const cd_effect *e)
{
    w->capital = 1;
    put_condition(w, e->when, r->compact);
    if (e->op == CD_BURN)
        put_text(w, r->compact ? "сжечь эту карту" : "сожгите эту карту");
    else if (e->op == CD_END_TURN)
        put_text(w, r->compact ? "конец хода" : "завершите ход");
    else if (e->op == CD_ARMOR_DAMAGE)
        put_armor_damage(w, r, e);
    else
        put_pattern(w, r, e);
    put_text(w, ".");
}

static cd_size render(const cd_request *r, char *buf, cd_span *styles)
{
    writer w;
    cd_size size;
    size_t i;

    w.buf = buf;
    w.styles = styles;
    w.bytes = 0;
    w.spans = 0;
    w.capital = 0;
    for (i = 0; i < r->count; i++) {
        if (i != 0)
            put_text(&w, " ");
        put_effect(&w, r, &r->effects[i]);
    }
    size.bytes = w.bytes;
    size.spans = w.spans;
    return size;
}

/* ---------- Проверка запроса ---------- */

static int in_range(int value, int low, int high)
{
    return value >= low && value <= high;
}

static int is_flag(int value)
{
    return value == 0 || value == 1;
}

static int valid_target(cd_op op, cd_target target)
{
    switch (op) {
    case CD_DAMAGE:
        return target == CD_ONE || target == CD_ALL || target == CD_RANDOM;
    case CD_WEAK:
    case CD_VULN:
        return target == CD_ONE || target == CD_ALL;
    case CD_ARMOR_DAMAGE:
        return target == CD_ONE;
    default:
        return target == CD_SELF;
    }
}

/* Ноль ударов допустим только в поле, которое этот запрос не использует. */
static int valid_hits(const cd_request *r, const cd_value *hits)
{
    return in_range(hits->base, 1, MAX_HITS)
        && in_range(hits->upgraded, r->upgraded ? 1 : 0, MAX_HITS)
        && in_range(hits->current, r->combat ? 1 : 0, MAX_HITS);
}

static int valid_effect(const cd_request *r, const cd_effect *e)
{
    int low = e->op == CD_POWER ? -MAX_AMOUNT : 0;

    /* Приведение ловит и отрицательные значения перечислений. */
    if ((unsigned)e->op > (unsigned)CD_END_TURN
        || (unsigned)e->when > (unsigned)CD_TURN_START
        || !valid_target(e->op, e->target))
        return 0;
    return in_range(e->amount.base, low, MAX_AMOUNT)
        && in_range(e->amount.upgraded, low, MAX_AMOUNT)
        && in_range(e->amount.current, low, MAX_AMOUNT)
        && (e->op != CD_DAMAGE || valid_hits(r, &e->hits));
}

static int valid_request(const cd_request *r)
{
    size_t i;

    if (r == NULL || r->effects == NULL
        || r->count < 1 || r->count > MAX_EFFECTS
        || !is_flag(r->upgraded) || !is_flag(r->combat) || !is_flag(r->compact))
        return 0;
    for (i = 0; i < r->count; i++)
        if (!valid_effect(r, &r->effects[i]))
            return 0;
    return 1;
}

cd_status cd_describe(const cd_request *r, char *buf, size_t cap,
                      cd_span *styles, size_t slots, cd_size *required)
{
    cd_size need;

    if (required == NULL || (buf == NULL && cap != 0)
        || (styles == NULL && slots != 0) || !valid_request(r))
        return CD_BAD;

    need = render(r, NULL, NULL);
    *required = need;
    if (cap <= need.bytes || slots < need.spans)
        return CD_SMALL;

    render(r, buf, styles);
    buf[need.bytes] = '\0';
    return CD_OK;
}
