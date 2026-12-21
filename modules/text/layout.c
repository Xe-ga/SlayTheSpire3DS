/* Компоновка русского текста. Описание правил и ограничений: README.md.
 *
 * Устройство: все проходы (подбор кегля, измерение, вывод) используют одну и
 * ту же функцию next_line(), поэтому разметка при измерении и при отрисовке
 * совпадает по построению. Память не выделяется, рекурсии и глобального
 * состояния нет; промежуточные раскладки не запоминаются, а пересчитываются.
 *
 * Ширины накапливаются в единицах метрики (кегль 25). Предел строки заранее
 * переводится в те же единицы, поэтому при переносе нет ни деления, ни
 * накопления ошибки округления. */
#include "layout.h"

#define MAX_LEN 65535u
#define MAX_SIDE 4096
#define MAX_PX 128
#define MAX_GAP 128
#define MAX_LINES 4096
#define NOMINAL 25u
#define MAX_ADVANCE 255

#define CP_NBSP 0xA0u
#define CP_REPLACEMENT 0xFFFDu
#define CP_ELLIPSIS 0x2026u

typedef struct {
    const unsigned char *s;
    size_t len;
    tl_advance advance;
    void *ctx;
    uint32_t space; /* ширина пробела; заполняется при проверке текста */
} text_t;

typedef enum { IT_END, IT_BREAK, IT_SPACE, IT_GLYPH } item_kind;

typedef struct {
    item_kind kind;
    uint32_t cp;     /* символ после подстановки '?' */
    uint32_t units;  /* ширина в единицах метрики */
    size_t end;      /* первый байт после элемента */
} item_t;

typedef struct {
    size_t pos;      /* начало следующей строки */
    size_t checked;  /* до этого байта числа уже проверены на знак процента */
} cursor_t;

typedef enum { LN_SOFT, LN_HARD, LN_LAST, LN_STUCK } line_end;

typedef struct {
    size_t begin, end; /* содержимое без краевых пробелов */
    uint32_t units;
    line_end how;
} line_t;

static int is_digit(uint32_t cp) { return cp >= '0' && cp <= '9'; }

static int is_blank(unsigned char c) { return c == ' ' || c == '\t'; }

/* Строгий UTF-8: запрещены избыточные формы, суррогаты, значения выше
 * U+10FFFF и оборванные последовательности. Ошибка даёт U+FFFD и один байт. */
static uint32_t decode(const unsigned char *s, size_t len, size_t p, size_t *next)
{
    uint32_t c = s[p], cp;
    unsigned lo = 0x80, hi = 0xBF;
    size_t need, i;

    *next = p + 1;
    if (c < 0x80)
        return c ? c : CP_REPLACEMENT;
    if (c >= 0xC2 && c <= 0xDF) {
        need = 1;
        cp = c & 0x1Fu;
    } else if (c >= 0xE0 && c <= 0xEF) {
        need = 2;
        cp = c & 0x0Fu;
        if (c == 0xE0)
            lo = 0xA0;
        else if (c == 0xED)
            hi = 0x9F;
    } else if (c >= 0xF0 && c <= 0xF4) {
        need = 3;
        cp = c & 0x07u;
        if (c == 0xF0)
            lo = 0x90;
        else if (c == 0xF4)
            hi = 0x8F;
    } else {
        return CP_REPLACEMENT;
    }
    if (len - p <= need)
        return CP_REPLACEMENT;
    for (i = 1; i <= need; i++) {
        unsigned b = s[p + i];
        if (b < lo || b > hi)
            return CP_REPLACEMENT;
        lo = 0x80;
        hi = 0xBF;
        cp = (cp << 6) | (b & 0x3Fu);
    }
    *next = p + need + 1;
    return cp;
}

/* Ширина символа с подстановкой '?'. -1: нет ни символа, ни '?', либо
 * метрика вне 0..255. */
static int resolve(const text_t *t, uint32_t *cp)
{
    int a = t->advance(t->ctx, *cp);

    if (a < 0) {
        *cp = '?';
        a = t->advance(t->ctx, *cp);
    }
    return a > MAX_ADVANCE ? -1 : a;
}

/* Следующий элемент текста. Серия пробелов и табуляций — один элемент. */
static item_t next_item(const text_t *t, size_t p)
{
    item_t it;
    unsigned char c;
    int a;

    it.cp = 0;
    it.units = 0;
    it.end = p;
    if (p >= t->len) {
        it.kind = IT_END;
        return it;
    }
    c = t->s[p];
    if (c == '\r' || c == '\n') {
        it.kind = IT_BREAK;
        it.end = p + 1;
        if (c == '\r' && it.end < t->len && t->s[it.end] == '\n')
            it.end++;
        return it;
    }
    if (is_blank(c)) {
        it.kind = IT_SPACE;
        it.cp = ' ';
        it.units = t->space;
        while (it.end < t->len && is_blank(t->s[it.end]))
            it.end++;
        return it;
    }
    it.kind = IT_GLYPH;
    it.cp = decode(t->s, t->len, p, &it.end);
    if (it.cp == CP_NBSP) {
        it.units = t->space;
        return it;
    }
    a = resolve(t, &it.cp);
    /* Текст уже проверен; a < 0 возможно лишь при непостоянном advance. */
    it.units = a < 0 ? 0u : (uint32_t)a;
    return it;
}

/* Ищет от цифры p неделимую пару «число и процент»: цифры с внутренними
 * точками и запятыми, необязательные пробелы (в том числе неразрывные), '%'.
 * Возвращает 1, если пара найдена и помещается на пустой строке.
 * *number_end — конец просмотренного числа, повторно его не проверяют. */
static int find_percent(const text_t *t, size_t p, uint32_t limit,
                        item_t *pair, size_t *number_end)
{
    uint32_t units = 0;
    size_t q = p, next;
    item_t it;

    for (;;) {
        unsigned char c;
        if (q >= t->len)
            break;
        c = t->s[q];
        if (!is_digit(c) &&
            !((c == '.' || c == ',') && q + 1 < t->len && is_digit(t->s[q + 1])))
            break;
        if (units <= limit)
            units += next_item(t, q).units;
        q++;
    }
    *number_end = q;

    while (q < t->len && units <= limit) {
        if (t->s[q] == '%') {
            it = next_item(t, q);
            units += it.units;
            if (units > limit)
                return 0;
            pair->kind = IT_GLYPH;
            pair->cp = '%';
            pair->units = units;
            pair->end = it.end;
            return 1;
        }
        if (!is_blank(t->s[q]) && decode(t->s, t->len, q, &next) != CP_NBSP)
            return 0;
        it = next_item(t, q);
        units += it.units;
        q = it.end;
        /* Длинную серию неразрывных пробелов второй раз не просматриваем. */
        *number_end = q;
    }
    return 0;
}

/* Жадно набирает одну строку шириной не более limit единиц. Каждый байт
 * просматривается ограниченное число раз: слово перечитывается только при
 * переносе целиком на новую строку, а там оно либо помещается, либо делится. */
static line_t next_line(const text_t *t, cursor_t *cur, uint32_t limit)
{
    line_t ln;
    size_t p = cur->pos, content_end, brk_end = 0, brk_next = 0;
    uint32_t sum = 0, pending = 0, brk_units = 0;
    int have_break = 0;

    while (p < t->len && is_blank(t->s[p]))
        p++;
    ln.begin = content_end = p;

    for (;;) {
        item_t it = next_item(t, p);
        int is_pair = 0;

        if (it.kind == IT_END || it.kind == IT_BREAK) {
            ln.end = content_end;
            ln.units = sum;
            ln.how = it.kind == IT_END ? LN_LAST : LN_HARD;
            cur->pos = it.end;
            return ln;
        }
        if (it.kind == IT_SPACE) {
            have_break = 1;
            brk_end = content_end;
            brk_units = sum;
            brk_next = it.end;
            pending = it.units;
            p = it.end;
            continue;
        }
        if (p >= cur->checked && is_digit(t->s[p]))
            is_pair = find_percent(t, p, limit, &it, &cur->checked);

        if (sum + pending + it.units <= limit) {
            sum += pending + it.units;
            pending = 0;
            p = content_end = it.end;
            continue;
        }
        if (have_break) { /* слово целиком уходит на следующую строку */
            ln.end = brk_end;
            ln.units = brk_units;
            ln.how = LN_SOFT;
            cur->pos = cur->checked = brk_next;
            return ln;
        }
        /* Слово начато с начала строки: делим его перед этим элементом. */
        ln.end = content_end;
        ln.units = sum;
        ln.how = content_end > ln.begin ? LN_SOFT : LN_STUCK;
        if (ln.how == LN_SOFT)
            cur->pos = p;
        if (is_pair)
            cur->checked = p;
        return ln;
    }
}

/* Наибольшая сумма единиц, при которой round(sum * px / 25) <= width. */
static uint32_t line_limit(int width, int px)
{
    return ((uint32_t)width * NOMINAL + NOMINAL / 2) / (uint32_t)px;
}

static int to_px(uint32_t units, int px)
{
    /* До 65535 * 255 * 128 + 12 < 2^31: переполнения нет. */
    return (int)((units * (uint32_t)px + NOMINAL / 2) / NOMINAL);
}

static int line_capacity(const tl_box *b, int px)
{
    int n = (b->height + b->gap_px) / (px + b->gap_px);
    return b->max_lines > 0 && n > b->max_lines ? b->max_lines : n;
}

static int fits(const text_t *t, uint32_t limit, int capacity)
{
    cursor_t cur = {0, 0};
    int i;

    for (i = 0; i < capacity; i++) {
        line_t ln = next_line(t, &cur, limit);
        if (ln.how == LN_LAST)
            return 1;
        if (ln.how == LN_STUCK)
            return 0;
    }
    return 0;
}

static int box_valid(const tl_box *b)
{
    if (b->width < 1 || b->width > MAX_SIDE || b->height < 1 || b->height > MAX_SIDE)
        return 0;
    if (b->min_px < 1 || b->max_px > MAX_PX || b->min_px > b->max_px)
        return 0;
    if (b->gap_px < 0 || b->gap_px > MAX_GAP || b->max_lines < 0 || b->max_lines > MAX_LINES)
        return 0;
    return b->align == TL_LEFT || b->align == TL_CENTER || b->align == TL_RIGHT;
}

/* Порядок диапазонов и попадание их краёв на границы декодированных символов.
 * Непустые непересекающиеся диапазоны не дают циклу превысить len шагов. */
static int spans_valid(const text_t *t, const tl_span *spans, size_t count)
{
    size_t i, p = 0, next;

    for (i = 0; i < count; i++) {
        size_t prev = i ? spans[i - 1].end : 0;
        if (spans[i].begin < prev || spans[i].begin >= spans[i].end || spans[i].end > t->len)
            return 0;
    }
    for (i = 0; i < count; i++) {
        while (p < spans[i].begin) {
            (void)decode(t->s, t->len, p, &next);
            p = next;
        }
        if (p != spans[i].begin)
            return 0;
        while (p < spans[i].end) {
            (void)decode(t->s, t->len, p, &next);
            p = next;
        }
        if (p != spans[i].end)
            return 0;
    }
    return 1;
}

/* Проверяет метрики всех символов, запоминает ширину пробела и считает нижние
 * оценки: сумму ширин непробельных элементов и число явных строк. */
static int measure_text(text_t *t, uint32_t *ink, int *hard_lines)
{
    size_t p = 0, next;
    int space_known = 0;

    *ink = 0;
    *hard_lines = 1;
    while (p < t->len) {
        unsigned char c = t->s[p];
        uint32_t cp;
        int a;

        if (c == '\r' || c == '\n') {
            p = next_item(t, p).end;
            ++*hard_lines;
            continue;
        }
        cp = decode(t->s, t->len, p, &next);
        if (cp == ' ' || cp == '\t' || cp == CP_NBSP) {
            if (!space_known) {
                uint32_t sp = ' ';
                a = resolve(t, &sp);
                if (a < 0)
                    return 0;
                t->space = (uint32_t)a;
                space_known = 1;
            }
            if (cp == CP_NBSP)
                *ink += t->space;
        } else {
            a = resolve(t, &cp);
            if (a < 0)
                return 0;
            *ink += (uint32_t)a;
        }
        p = next;
    }
    return 1;
}

typedef struct {
    uint32_t cp, units;
    int repeat;
} mark_t;

static int find_mark(const text_t *t, mark_t *m)
{
    int a;

    m->cp = CP_ELLIPSIS;
    m->repeat = 1;
    a = t->advance(t->ctx, m->cp);
    if (a < 0) {
        m->cp = '.';
        m->repeat = 3;
        a = resolve(t, &m->cp);
    }
    if (a < 0 || a > MAX_ADVANCE)
        return 0;
    m->units = (uint32_t)a;
    return 1;
}

/* Укорачивает строку так, чтобы после неё поместилось room единиц. Пробел
 * перед индикатором не остаётся: обрезать можно только после символа. */
static void shorten(const text_t *t, line_t *ln, uint32_t limit, uint32_t room)
{
    size_t p = ln->begin, cut = ln->begin;
    uint32_t sum = 0, cut_units = 0;

    while (p < ln->end) {
        item_t it = next_item(t, p);
        sum += it.units;
        if (sum + room > limit)
            break;
        p = it.end;
        if (it.kind == IT_GLYPH) {
            cut = p;
            cut_units = sum;
        }
    }
    ln->end = cut;
    ln->units = cut_units;
}

typedef struct {
    tl_emit emit;
    uint32_t base;
    const tl_span *spans;
    size_t count, index; /* index только растёт: текст идёт слева направо */
} paint_t;

static uint32_t color_at(paint_t *pt, size_t p)
{
    while (pt->index < pt->count && pt->spans[pt->index].end <= p)
        pt->index++;
    if (pt->index < pt->count && pt->spans[pt->index].begin <= p)
        return pt->spans[pt->index].color;
    return pt->base;
}

/* Выводит или только считает символы строки; возвращает их число. */
static size_t draw_line(const text_t *t, const line_t *ln, const mark_t *mark,
                        paint_t *pt, int x0, int y, int px)
{
    size_t p = ln->begin, n = 0;
    uint32_t sum = 0;
    int i;

    while (p < ln->end) {
        item_t it = next_item(t, p);
        if (it.kind == IT_GLYPH && it.cp != CP_NBSP) {
            n++;
            if (pt->emit)
                pt->emit(t->ctx, it.cp, x0 + to_px(sum, px), y, px, color_at(pt, p));
        }
        sum += it.units;
        p = it.end;
    }
    for (i = 0; mark && i < mark->repeat; i++) {
        n++;
        if (pt->emit)
            pt->emit(t->ctx, mark->cp, x0 + to_px(sum, px), y, px, pt->base);
        sum += mark->units;
    }
    return n;
}

tl_status tl_layout(const char *bytes, size_t len, const tl_box *box,
                    uint32_t base, const tl_span *spans, size_t count,
                    tl_advance advance, tl_emit emit, void *ctx, tl_result *out)
{
    static const tl_result zero = {0, 0, 0, 0, 0, 0};
    text_t t;
    paint_t pt;
    mark_t mark = {0, 0, 0};
    cursor_t cur = {0, 0};
    uint32_t ink, limit = 0;
    int px, capacity = 0, hard_lines, whole = 0, i;

    if (!out)
        return TL_INVALID;
    *out = zero;
    if (!box || !advance || len > MAX_LEN || (!bytes && len) || (!spans && count))
        return TL_INVALID;
    if (!box_valid(box))
        return TL_INVALID;

    t.s = (const unsigned char *)bytes;
    t.len = len;
    t.advance = advance;
    t.ctx = ctx;
    t.space = 0;
    if (!spans_valid(&t, spans, count) || !measure_text(&t, &ink, &hard_lines))
        return TL_INVALID;
    if (len == 0) {
        out->px = box->max_px;
        return TL_OK;
    }

    /* Перебор сверху вниз не опирается на монотонность числа строк. Нижние
     * оценки отсеивают заведомо негодные кегли без просмотра текста. */
    for (px = box->max_px; px >= box->min_px; px--) {
        capacity = line_capacity(box, px);
        limit = line_limit(box->width, px);
        if (hard_lines > capacity || ink > (uint64_t)limit * (uint32_t)capacity)
            continue;
        whole = fits(&t, limit, capacity);
        if (whole)
            break;
    }
    if (!whole) {
        px = box->min_px; /* capacity и limit уже посчитаны для него */
        if (!find_mark(&t, &mark))
            return TL_INVALID;
        if (capacity < 1 || mark.units * (uint32_t)mark.repeat > limit)
            return TL_NO_SPACE;
    }

    pt.emit = emit;
    pt.base = base;
    pt.spans = spans;
    pt.count = count;
    pt.index = 0;
    out->px = px;
    out->consumed = len;
    for (i = 0; i < capacity; i++) {
        size_t start = cur.pos;
        line_t ln = next_line(&t, &cur, limit);
        int cut = ln.how != LN_LAST && (ln.how == LN_STUCK || i == capacity - 1);
        uint32_t units;
        int w, x = 0;

        if (cut)
            shorten(&t, &ln, limit, mark.units * (uint32_t)mark.repeat);
        units = ln.units + (cut ? mark.units * (uint32_t)mark.repeat : 0u);
        w = to_px(units, px);
        if (box->align == TL_CENTER)
            x = (box->width - w) / 2;
        else if (box->align == TL_RIGHT)
            x = box->width - w;
        out->glyphs += draw_line(&t, &ln, cut ? &mark : NULL, &pt, x,
                                 i * (px + box->gap_px), px);
        out->lines = i + 1;
        if (w > out->width)
            out->width = w;
        if (cut)
            out->consumed = ln.end > ln.begin ? ln.end : start;
        if (cut || ln.how == LN_LAST)
            break;
    }
    out->height = out->lines * px + (out->lines - 1) * box->gap_px;
    return whole ? TL_OK : TL_TRUNCATED;
}
