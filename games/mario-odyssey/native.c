// Native versions of this game's own functions (library/hle/hle_file.h).
#include "hle_file.h"

// al::isEqualString(const char *, const char *)
void ff_hle_strcmp(Cpu *c);
HLE_NATIVE(is_equal_string, "cb258574d25988c4cdbe351ab761ab4a", 12) {
    ff_hle_strcmp(c);
    c->x[0] = (uint32_t)c->x[0] == 0;
    return 1;
}

HLE_CASE(is_equal_string) {
    uint8_t *a = t->area + t->size - 1 - t->rnd() % 300, *b = t->area + t->rnd() % 5000;
    int same = (int)(t->rnd() % (uint64_t)(t->area + t->size - a));
    t->area[t->size - 1] = 0;
    for (int i = 0; i <= same; i++) b[i] = a[i];
    t->c->x[0] = (uint64_t)a, t->c->x[1] = (uint64_t)b;
    t->result = HLE_X0;
}

static float any(HleCase *t, float size) {      // now and then a special value or any 32 bits
    static const uint32_t special[] = {0, 0x80000000, 1, 0x80000001, 0x7FFFFF, 0x800000, 0x80800000, 0x3F800000,
                                       0x7F7FFFFF, 0x7F800000, 0xFF800000, 0x7FC00000, 0xFFC00001, 0x7F800001};
    uint64_t r = t->rnd();
    union { uint32_t u; float f; } v;
    if (r % 256 == 0) return v.u = special[(r >> 8) % 14], v.f;
    if (r % 256 == 1) return v.u = (uint32_t)(r >> 32), v.f;
    return size * ((float)(uint32_t)(r >> 32) * 0x1p-31f - 1);
}

static float quiet(HleCase *t) {                 // a level after some silence
    union { uint32_t u; float f; } v = {(uint32_t)(t->rnd() >> (32 + t->rnd() % 32)) % 0x900000};
    return v.f;
}

// ---- sound: 240 samples at a time
// x0 the maximizer, x1 the samples, w2 how many, x3 its level, x4 the ramp of its gain
typedef struct {
    float unused, last, level;
} Level;
typedef struct {
    float now, target, step;
} Ramp;

// The levels here fall by a factor a sample. In silence they end as subnormal numbers and stay there, and there the CPU
// takes a hundred cycles and more for a multiplication. So such a level is counted in units of 2^-149, rounded as the
// multiplication rounds; `by` is a share.
static inline int share(float by) { return hle_bits(by) <= 0x3F800000; }      // 0 to 1; -0 would turn a level of 0 to -0
static inline int subnormal(float level) { return hle_bits(level) < 0x00800000; }        // or +0
static inline float fall(float level, float by) {
    union { uint32_t units; float f; } v = {.f = level};
    v.units = (uint32_t)_mm_cvtsd_si32(_mm_set_sd((double)(int32_t)v.units * by));
    return v.f;
}

static inline int within(float v, float most) { return v >= -most && v <= most; }     // so no NaN
static inline float part(float v) { return v < 0 ? 0 : v <= 1 ? v : 1; }
static inline void ramp_to(Ramp *r, float target, int samples) {
    r->target = target, r->step = (target - r->now) / (float)samples;
}

HLE_NATIVE(maximize, "78e72a3804a9d4c0eff0d57fdedc6b4f", 148) {
    const float *p = (const float *)(c->x[0] + 0x160), most = 0x1p20f;
    float threshold = p[9], ratio = p[10];
    int32_t *at = (int32_t *)c->x[1], n = (int32_t)c->x[2];
    Level *l = (Level *)c->x[3];
    Ramp r = *(Ramp *)c->x[4];
    float last = l->last, level = l->level;
    // with these no sum below overflows and none is a NaN
    int fit = within(threshold, most) && within(ratio, most) && within(last, most) && within(level, most) &&
              within(r.now, most) && within(r.target, most) && within(r.step, most);
    for (int i = 0; i < 4; i++) fit &= within(p[i], 1);
    if (!fit || !HLE_FP_PLAIN(c)) return 0;
    threshold = threshold > 0x1.4f8b58p-17f ? threshold : 0x1.4f8b58p-17f;          // 1e-5
    ratio = 1 / (ratio > 0x1.4f8b58p-17f ? ratio : 0x1.4f8b58p-17f);
    int falls = share(p[1]) && share(p[3]);
    float before = subnormal(level) ? 0 : part(level / 0x1.428f5cp-1f);             // 0.63
    for (int i = 0; i < n; i++) {
        if (!at[i] && falls && subnormal(level)) {      // stays silent, and far below the threshold
            level = fall(level, p[last <= 0 ? 1 : 3]);
            last = -0.0f;
        } else {
            float x = (float)at[i] * 0x1p-16f, size = x > 0 ? x : -x;
            int rises = size >= last;
            level = size * p[rises ? 0 : 2] + level * p[rises ? 1 : 3];
            last = size;
            float now = part(level / 0x1.428f5cp-1f);
            if (before < threshold && now >= threshold) ramp_to(&r, 1, 384);
            else if (before >= threshold && now < threshold) ramp_to(&r, 0, 2400);
            before = now;
            if (r.now != 0) {
                float by = (threshold + ratio * (now - threshold)) / (now > 0x1.4f8b58p-17f ? now : 0x1.4f8b58p-17f);
                x *= part((by - 1) * r.now + 1);
            }
            x *= 0x1p16f;
            at[i] = (int32_t)(x < -0x1p16f ? -0x1p16f : x <= 65535 ? x : 65535);
        }
        if (r.step > 0 ? r.target > r.now : r.step < 0 && r.target < r.now) {
            r.now += r.step;
            if (r.step > 0 ? r.target < r.now : r.target > r.now) r.now = r.target;
        }
    }
    l->last = last, l->level = level;
    *(Ramp *)c->x[4] = r;
    return 1;
}

// A meter of the first two channels, which it clears then. x0 the meter, x1 the samples, a channel after the other,
// x2 how many
typedef struct {
    uint8_t before[0x88];
    struct { float last, level; } channel[2];
    float shown[2];
    int32_t samples;
    uint32_t between[5];
    int32_t calls;
} Meter;
_Static_assert(offsetof(Meter, calls) == 0xB8, "Meter");
typedef struct { int32_t samples, unused[2], channels, all; } Buffer;
#define METER_KEEPS ((float *)0x7001379400ull)       // of the level a sample: the sample is louder than the last or not
#define METER_TAKES ((float *)0x70012DD7A8ull)       // of the sample

HLE_NATIVE_AT(meter, "6b624872398b7dc186822f6b8923cca7", 200) {
    Meter *m = (Meter *)c->x[0];
    int32_t *at = (int32_t *)c->x[1];
    const Buffer *b = (const Buffer *)c->x[2];
    float keeps[2] = {METER_KEEPS[0], METER_KEEPS[1]}, takes[2] = {METER_TAKES[0], METER_TAKES[1]};
    int32_t n = b->samples, channels = b->channels, all = b->all;
    int fit = n > 0 && n < 1 << 16 && channels > 0 && channels < 64 && all >= 0;
    for (int i = 0; i < 2; i++)
        fit &= share(keeps[i]) && within(takes[i], 1) && within(m->channel[i].last, 0x1p40f) &&
               within(m->channel[i].level, 0x1p40f);
    if (!fit || !HLE_FP_PLAIN(c)) return 0;
    m->samples += all / channels, m->calls++;
    for (int32_t left = all / (channels * n); left > 0; left--, at += (channels - 2) * n)
        for (int i = 0; i < 2; i++, at += n) {
            float last = m->channel[i].last, level = m->channel[i].level;
            for (int32_t k = 0; k < n; k++) {
                if (!at[k] && subnormal(level)) {
                    level = fall(level, keeps[last > 0]), last = -0.0f;
                    continue;
                }
                float x = (float)at[k], size = at[k] > 0 ? x : -x;
                int quieter = last > size;
                level = level * keeps[quieter] + size * takes[quieter], last = size;
            }
            m->channel[i].last = last, m->channel[i].level = level;
            m->shown[i] = part(level / 65535 * 0x1.965966p+0f);
            for (int32_t k = 0; k < n; k++) at[k] = 0;
        }
    return 1;
}

HLE_CASE(meter) {
    Meter *m = (Meter *)t->area;
    Buffer *b = (Buffer *)(t->area + 0x200);
    b->samples = (int32_t)(t->rnd() % 100), b->channels = (int32_t)(2 + t->rnd() % 5);
    b->all = (int32_t)(t->rnd() % 4) * b->samples * b->channels + (int32_t)(t->rnd() % 8 ? 0 : t->rnd() % 50);
    int32_t *at = (int32_t *)(t->area + t->size) - b->all;
    for (int i = 0; i < 2; i++) {
        int silent = t->rnd() % 2 ? 0 : (int)(t->rnd() % 1000);
        float most = t->rnd() % 4 ? 0x1p15f : 0x1p31f;
        m->channel[i].last = any(t, most), m->channel[i].level = silent ? quiet(t) : any(t, most);
        for (int32_t k = 0; k < b->all; k++)
            if (k / (b->samples + !b->samples) % b->channels == i) at[k] = k >= silent && t->rnd() % 16 ? (int32_t)any(t, most) : 0;
        METER_KEEPS[i] = t->rnd() % 64 ? 0.5f + any(t, 0.5f) : t->rnd() % 4 ? any(t, 2) : -0.0f;
        METER_TAKES[i] = t->rnd() % 64 ? 1 - METER_KEEPS[i] : any(t, 2);
    }
    t->c->x[0] = (uint64_t)m, t->c->x[1] = (uint64_t)at, t->c->x[2] = (uint64_t)b;
    t->c->fpcr = t->rnd() % 16 ? 0 : (t->rnd() & 7) << 22;
    t->result = HLE_NOTHING;
}

HLE_CASE(maximize) {
    float *p = (float *)t->area, *l = (float *)(t->area + 0x200), *r = l + 4, most = t->rnd() % 4 ? 0x1p15f : 0x1p31f;
    int32_t n = (int32_t)(t->rnd() % 200) - 2, *at = (int32_t *)(t->area + t->size) - (n > 0 ? n : 0);
    for (int i = 0; i < 4; i++) p[0x58 + i] = t->rnd() % 64 ? any(t, 1) : -0.0f;
    p[0x61] = any(t, 0.5f), p[0x62] = any(t, 8);
    for (int i = 0; i < 3; i++) l[i] = any(t, 1);
    if (t->rnd() % 4) r[0] = any(t, 1), r[1] = any(t, 1), r[2] = any(t, 0.1f);
    int silent = t->rnd() % 3 ? 0 : (int)(t->rnd() % 200);
    if (silent) l[2] = quiet(t);
    for (int i = 0; i < n; i++) at[i] = i >= silent && t->rnd() % 16 ? (int32_t)any(t, most) : 0;
    t->c->x[0] = (uint64_t)p, t->c->x[1] = (uint64_t)at, t->c->x[2] = (uint32_t)n, t->c->x[3] = (uint64_t)l;
    t->c->x[4] = (uint64_t)r;
    t->c->fpcr = t->rnd() % 16 ? 0 : (t->rnd() & 7) << 22;
    t->result = HLE_NOTHING;
}

// Of four channels, front and rear, left and right. A line holds the samples of the front pair and those of the rear.
typedef struct {
    float (*pair[2])[2];
} Line;
typedef struct {
    Line *line;
    uint32_t size, at;
} Delay;
typedef struct {
    Line **line;                // of the two of a kind
    uint32_t *size, *at;
} Delays;
typedef struct {
    uint8_t unused0[0x70];
    Delay first;                // a size of 0: none, as for the late one
    uint64_t unused1;
    Delay early;
    float early_in[2];
    Delay late;
    uint64_t unused2;
    Delays comb;
    float *comb_back;           // a pair for each
    uint64_t unused3;
    float **comb_low;           // four for each
    float comb_low_in[2], comb_low_back[2];
    Delays pass;
    float pass_by[2], *low, low_in[2], low_back[2];
    uint64_t unused4;
    float early_out[2], pass_out[2];
} Reverb;
_Static_assert(offsetof(Reverb, pass_out) == 0x140, "layout");

static inline __m128 line_get(const Line *l, uint32_t at) {
    return _mm_loadh_pi(_mm_castsi128_ps(_mm_loadl_epi64((__m128i *)l->pair[0][at])), (__m64 *)l->pair[1][at]);
}
static inline void line_put(const Line *l, uint32_t at, __m128 v) {
    _mm_storel_pi((__m64 *)l->pair[0][at], v), _mm_storeh_pi((__m64 *)l->pair[1][at], v);
}
static inline __m128 twice(const float *pair) { return _mm_castpd_ps(_mm_loaddup_pd((const double *)pair)); }
static inline uint32_t next(uint32_t at, uint32_t size) { return at + 1 >= size ? 0 : at + 1; }
#define MUL(a, b) _mm_mul_ps(a, b)
#define ADD(a, b) _mm_add_ps(a, b)
#define SUB(a, b) _mm_sub_ps(a, b)

// x0 the reverb, x1 to x4 the channels, w5 how many samples
HLE_NATIVE(reverb, "e8482624491f092aa3a02715625a4aaa", 364) {
    Reverb *r = (Reverb *)c->x[0];
    uint32_t n = (uint32_t)c->x[5];
    if (!n || !HLE_FP_PLAIN(c)) return !n;
    Delays comb = r->comb, pass = r->pass;
    __m128 early_in = twice(r->early_in), early_out = twice(r->early_out), back0 = twice(r->comb_back),
           back1 = twice(r->comb_back + 2), comb_in = twice(r->comb_low_in), comb_back = twice(r->comb_low_back),
           by = twice(r->pass_by), out = twice(r->pass_out), low_in = twice(r->low_in), low_back = twice(r->low_back);
    __m128 comb0 = _mm_loadu_ps(r->comb_low[0]), comb1 = _mm_loadu_ps(r->comb_low[1]), low = _mm_loadu_ps(r->low);
    uint32_t at0 = r->first.at, at1 = r->early.at, at2 = r->late.at, c0 = comb.at[0], c1 = comb.at[1], p0 = pass.at[0],
             p1 = pass.at[1];
    int32_t *of[4];
    for (int i = 0; i < 4; i++) of[i] = (int32_t *)c->x[1 + i];
    for (; n; n--) {
        __m128 in = _mm_cvtepi32_ps(_mm_setr_epi32(*of[0], *of[1], *of[2], *of[3]));
        __m128 x = r->first.size ? line_get(r->first.line, at0) : in;
        __m128 early = line_get(r->early.line, at1), kept = ADD(x, MUL(early_in, early));
        __m128 late = r->late.size ? line_get(r->late.line, at2) : x;
        __m128 v0 = line_get(comb.line[0], c0), v1 = line_get(comb.line[1], c1);
        __m128 l0 = ADD(MUL(comb_in, v0), MUL(comb_back, comb0)), l1 = ADD(MUL(comb_in, v1), MUL(comb_back, comb1));
        __m128 n0 = ADD(MUL(l0, back0), late), n1 = ADD(MUL(l1, back1), late);
        __m128 a0 = line_get(pass.line[0], p0), s0 = ADD(ADD(v0, v1), MUL(by, a0)), o0 = SUB(MUL(by, s0), a0);
        __m128 a1 = line_get(pass.line[1], p1), s1 = SUB(MUL(by, a1), o0), o1 = SUB(MUL(by, s1), a1);
        __m128 l = ADD(MUL(low_in, SUB(MUL(early_out, early), MUL(out, o1))), MUL(low_back, low));
        // a NaN: the lifted function goes on from this sample
        if (_mm_movemask_ps(_mm_or_ps(_mm_cmpunord_ps(kept, n0), _mm_cmpunord_ps(n1, l)))) break;
        if (r->first.size) line_put(r->first.line, at0, in), at0 = next(at0, r->first.size);
        line_put(r->early.line, at1, kept), at1 = next(at1, r->early.size);
        if (r->late.size) line_put(r->late.line, at2, x), at2 = next(at2, r->late.size);
        line_put(comb.line[0], c0, n0), c0 = next(c0, comb.size[0]), comb0 = l0;
        line_put(comb.line[1], c1, n1), c1 = next(c1, comb.size[1]), comb1 = l1;
        line_put(pass.line[0], p0, s0), p0 = next(p0, pass.size[0]);
        line_put(pass.line[1], p1, s1), p1 = next(p1, pass.size[1]);
        low = l;
        __m128i o = _mm_xor_si128(_mm_cvttps_epi32(l), _mm_castps_si128(_mm_cmpge_ps(l, _mm_set1_ps(0x1p31f))));
        *of[0]++ = _mm_cvtsi128_si32(o), *of[1]++ = _mm_extract_epi32(o, 1);
        *of[2]++ = _mm_extract_epi32(o, 2), *of[3]++ = _mm_extract_epi32(o, 3);
    }
    _mm_storeu_ps(r->comb_low[0], comb0), _mm_storeu_ps(r->comb_low[1], comb1), _mm_storeu_ps(r->low, low);
    r->first.at = at0, r->early.at = at1, r->late.at = at2;
    comb.at[0] = c0, comb.at[1] = c1, pass.at[0] = p0, pass.at[1] = p1;
    for (int i = 0; i < 4; i++) c->x[1 + i] = (uint64_t)of[i];
    c->x[5] = n;
    return !n;
}

static Line *a_line(HleCase *t, uint8_t **room, uint32_t *size, uint32_t *at) {
    Line *l = (Line *)*room;
    float (*v)[2] = (float (*)[2])(l + 1);
    *size = (uint32_t)(1 + t->rnd() % 40), *at = (uint32_t)(t->rnd() % *size);
    l->pair[0] = v, l->pair[1] = v + *size, *room = (uint8_t *)(v + 2 * *size);
    int special = t->rnd() % 8 == 0;
    for (uint32_t i = 0; i < 4 * *size; i++) v[0][i] = special ? any(t, 30000) : (float)(int32_t)t->rnd() * 0x1p-17f;
    return l;
}

HLE_CASE(reverb) {
    Reverb *r = (Reverb *)t->area;
    uint8_t *room = (uint8_t *)(r + 1);
    float *f = (float *)room;
    for (int i = 0; i < 16; i++) f[i] = any(t, i < 4 ? 1 : 30000);
    r->comb_back = f, r->comb_low = (float **)(f + 16), r->low = f + 4;
    r->comb_low[0] = f + 8, r->comb_low[1] = f + 12, room += 80;
    r->first.line = a_line(t, &room, &r->first.size, &r->first.at);
    r->early.line = a_line(t, &room, &r->early.size, &r->early.at);
    r->late.line = a_line(t, &room, &r->late.size, &r->late.at);
    if (t->rnd() % 4 == 0) r->first.size = 0;
    if (t->rnd() % 4 == 0) r->late.size = 0;
    for (int k = 0; k < 2; k++) {
        Delays *d = k ? &r->pass : &r->comb;
        d->line = (Line **)room, d->size = (uint32_t *)(room + 16), d->at = d->size + 2, room += 32;
        for (int i = 0; i < 2; i++) d->line[i] = a_line(t, &room, &d->size[i], &d->at[i]);
    }
    for (int i = 0; i < 2; i++) {
        r->early_in[i] = any(t, 1), r->comb_low_in[i] = any(t, 1), r->comb_low_back[i] = any(t, 1);
        r->pass_by[i] = any(t, 1), r->low_in[i] = any(t, 1), r->low_back[i] = any(t, 1);
        r->early_out[i] = any(t, 1), r->pass_out[i] = any(t, 1);
    }
    uint32_t n = (uint32_t)(t->rnd() % 100);
    for (int i = 0; i < 4; i++) {
        int32_t *s = (int32_t *)(t->area + t->size) - n * (uint32_t)(i + 1);
        for (uint32_t k = 0; k < n; k++) s[k] = (int32_t)(t->rnd() % 16 ? (int16_t)t->rnd() : t->rnd());
        t->c->x[1 + i] = (uint64_t)s;
    }
    t->c->x[0] = (uint64_t)r, t->c->x[5] = n;
    t->c->fpcr = t->rnd() % 16 ? 0 : (t->rnd() & 7) << 22;
    t->result = HLE_NOTHING;
}

// ---- sounds by their names. The list of all 6,507 is not sorted, and when the game starts it looks for thousands of names
// in it, one after another: 3 s of its first 5 on the PS4.
typedef struct {
    int32_t count;
    void **at;                          // whatever is listed begins with its name
} List;
typedef struct Table {
    List *own;
    uint8_t unsorted;                   // 0: a binary search, which stays with the lift
    List *more;                         // tables that go on where this one ends
} Table;

static inline int tables(const Table *t) { return 1 + (t->more ? t->more->count : 0); }
static inline const Table *table(const Table *t, int i) { return i ? t->more->at[i - 1] : t; }

static int all_unsorted(const Table *t) {
    for (int i = 0, n = tables(t); i < n; i++)
        if (!table(t, i)->unsorted) return 0;
    return 1;
}

static uint8_t *by_name(const Table *t, const uint8_t *name) {
    for (int i = 0, n = tables(t); i < n; i++) {
        const List *list = table(t, i)->own;
        for (int k = 0; k < list->count; k++) {
            const uint8_t *a = *(const uint8_t **)list->at[k], *b = name;
            while (*a == *b && *a) a++, b++;
            if (*a == *b) return list->at[k];
        }
    }
    return 0;
}

// x0 the table, x1 the name
HLE_NATIVE(sound_by_name, "892a4b528bcebcb084c6a5bb237cf6f3", 104) {
    const Table *t = (const Table *)c->x[0];
    if (!all_unsorted(t)) return 0;
    c->x[0] = (uint64_t)by_name(t, (const uint8_t *)c->x[1]);
    return 1;
}

// Everything in the groups of x0 gets the sound of its name out of the table x1, and that one's number.
HLE_NATIVE(link_sounds, "0e9423ea3f52f599e4fc5478fda6aa44", 300) {
    const Table *sounds = (const Table *)c->x[1], *groups = c->x[0] ? *(const Table **)(c->x[0] + 0x28) : 0;
    if (!sounds || !groups) return 1;
    if (!all_unsorted(sounds)) return 0;
    for (int i = 0, n = tables(groups); i < n; i++) {
        const List *list = table(groups, i)->own;
        for (int k = 0; k < list->count; k++) {
            const Table *users = *(const Table **)((uint8_t *)list->at[k] + 0x18);
            for (int u = 0, un = users ? tables(users) : 0; u < un; u++) {
                const List *of = table(users, u)->own;
                for (int m = 0; m < of->count; m++) {
                    uint8_t *user = of->at[m];
                    if (!*(uint8_t **)user) return 1;
                    uint8_t *sound = by_name(sounds, *(uint8_t **)user);
                    *(uint8_t **)(user + 0xb8) = sound;
                    *(uint32_t *)(user + 0xb0) = sound ? *(uint32_t *)(sound + 0x60) : ~0u;
                }
            }
        }
    }
    return 1;
}

typedef struct { HleCase *t; uint8_t *at; } Maker;
static void *make(Maker *m, size_t n) { return m->at += (n + 15) & ~15ull, m->at - ((n + 15) & ~15ull); }
static uint8_t *a_name(Maker *m) {
    uint8_t *name = make(m, 8);
    int n = (int)(m->t->rnd() % 5);
    for (int i = 0; i < n; i++) name[i] = 'a' + (uint8_t)(m->t->rnd() % 2);
    return name[n] = 0, name;
}
// Of up to `most` things of `bytes`, their word 3 the value of below(); now and then more tables, and a name that is none
static Table *a_table(Maker *m, int most, size_t bytes, Table *(*below)(Maker *), int nameless, int tables_more) {
    Table *t = make(m, sizeof *t);
    List *own = make(m, sizeof *own);
    own->at = make(m, 8 * (size_t)most), own->count = (int)(m->t->rnd() % (uint64_t)(most + 1));
    for (int i = 0; i < own->count; i++) {
        void **it = make(m, bytes);
        it[0] = nameless && m->t->rnd() % 32 == 0 ? 0 : a_name(m);
        if (below) it[3] = m->t->rnd() % 8 ? below(m) : 0;
        own->at[i] = it;
    }
    t->own = own, t->unsorted = (uint8_t)(1 + m->t->rnd() % 255), t->more = 0;
    if (!tables_more || m->t->rnd() % 2) return t;
    t->more = make(m, sizeof *own);
    t->more->at = make(m, 16), t->more->count = (int)(m->t->rnd() % 3);
    for (int i = 0; i < t->more->count; i++) t->more->at[i] = a_table(m, most, bytes, below, nameless, 0);
    return t;
}
static Table *some_users(Maker *m) { return a_table(m, 3, 0xc0, 0, 1, 1); }

HLE_CASE(sound_by_name) {
    Maker m = {t, t->area};
    t->c->x[0] = (uint64_t)a_table(&m, 12, 0x64, 0, 0, 1), t->c->x[1] = (uint64_t)a_name(&m);
    t->result = HLE_X0;
}
HLE_CASE(link_sounds) {
    Maker m = {t, t->area};
    uint8_t *of = make(&m, 0x30);
    *(Table **)(of + 0x28) = t->rnd() % 16 ? a_table(&m, 3, 0x20, some_users, 0, 1) : 0;
    t->c->x[0] = t->rnd() % 16 ? (uint64_t)of : 0;
    t->c->x[1] = t->rnd() % 16 ? (uint64_t)a_table(&m, 12, 0x64, 0, 0, 1) : 0;
    t->result = HLE_NOTHING;
}

// ---- which hit sensors touch: every one of a group against every one of another, 8,000 pairs a frame
typedef struct Sensor {
    uint32_t unused0[2], type;
    float place[3], radius;
    uint16_t capacity, count;
    struct Sensor **touching;
    uint64_t unused1[3];
    void *host;                         // the sensors of one actor do not meet
} Sensor;
typedef struct {
    int32_t capacity, count;
    Sensor **sensors;
} SensorGroup;

static inline void touch(Sensor *a, Sensor *b) {
    if (!b->type || b->type == 5 || a->count >= a->capacity) return;
    a->touching[a->count] = b;
    a->count++;
}

static inline void meet(Sensor *a, const SensorGroup *g, int from) {
    __m128 at = _mm_xor_ps(_mm_loadu_ps(a->place), _mm_setr_ps(0, 0, 0, -0.0f));
    void *host = a->host;
    for (int i = from, n = g->count; i < n; i++) {
        Sensor *b = g->sensors[i];
        if (b->host == host) continue;
        __m128 v = _mm_sub_ps(_mm_loadu_ps(b->place), at);      // the way between them, the sum of the radii
        v = _mm_mul_ps(v, v);
        __m128 way = _mm_add_ss(_mm_add_ss(v, _mm_movehdup_ps(v)), _mm_movehl_ps(v, v));
        if (_mm_comige_ss(way, _mm_shuffle_ps(v, v, 0xFF))) continue;
        touch(a, b);
        touch(b, a);
    }
}

// x1 and x2 the groups
HLE_NATIVE(sensors_of_two_groups, "70e83279698e747005944c92ca7f4e39", 76) {
    if (!HLE_FP_PLAIN(c)) return 0;
    const SensorGroup *a = (const SensorGroup *)c->x[1], *b = (const SensorGroup *)c->x[2];
    for (int i = 0, n = a->count; i < n; i++) meet(a->sensors[i], b, 0);
    return 1;
}

// x1 the group
HLE_NATIVE(sensors_of_one_group, "74eb053dba8ee4efc284c66ee6b52eee", 68) {
    if (!HLE_FP_PLAIN(c)) return 0;
    const SensorGroup *a = (const SensorGroup *)c->x[1];
    for (int i = 0, n = a->count; i < n; i++) meet(a->sensors[i], a, i);
    return 1;
}

// ---- the curve of a rail between two of its points: position(t) = c0 + c1 t + c2 t^2 + c3 t^3, and its length
//
// The search for the point of a curve next to something goes along the curve in steps, finds the parameter t at each
// length by Newton's method and measures the curve up to every t it tries by Simpson's rule in 21 points. A place with
// 16 rails takes 80,000 square roots a frame, for the same 1,160 points every time: their parameters are kept.
typedef struct {
    float c0[3], c1[3], c2[3], c3[3], length;
} Curve;

// |position'(t)| for four t
static inline __m128 speed(const Curve *k, __m128 t) {
    __m128 t2 = _mm_add_ps(t, t), t3 = _mm_mul_ps(_mm_mul_ps(t, _mm_set1_ps(3)), t), square[3];
    for (int i = 0; i < 3; i++) {
        __m128 v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(t2, _mm_set1_ps(k->c2[i])), _mm_set1_ps(k->c1[i])),
                              _mm_mul_ps(t3, _mm_set1_ps(k->c3[i])));
        square[i] = _mm_mul_ps(v, v);
    }
    return _mm_sqrt_ps(_mm_add_ps(_mm_add_ps(square[0], square[1]), square[2]));
}

// The length between t0 and t1, every sum in the original's order. NaN when anything on the way is one.
static float length_between(const Curve *k, float t0, float t1) {
    static const float step[24] __attribute__((aligned(16))) = {1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 0, 0,
                                                                2, 4, 6, 8, 10, 12, 14, 16, 18, 0, 0, 0};
    float h = (t1 - t0) * (1.0f / 20), odd = 0, even = 0, v[24] __attribute__((aligned(16)));
    for (int i = 0; i < 24; i += 4) {
        __m128 t = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(h), _mm_load_ps(step + i)), _mm_set1_ps(t0));
        if (i == 8) t = _mm_blend_ps(t, _mm_setr_ps(0, 0, t0, t1), 12);
        _mm_store_ps(v + i, speed(k, t));
    }
    for (int i = 0; i < 10; i++) odd += v[i];
    for (int i = 12; i < 21; i++) even += v[i];
    float sum = ((v[10] + v[11]) * 0.5f + (even + even)) + odd * 4;
    __m128 r = _mm_set_ss(h * 0x1.555556p-2f * sum * 1024);
    return _mm_cvtss_f32(_mm_floor_ss(r, r)) * 0x1p-10f;
}

// x0 curve, w1 half the number of steps (10 everywhere), s0 and s1 the parameters
HLE_NATIVE(curve_length_between, "17c1ead6b89f597e0f56bb1a3e14575a", 200) {
    if ((uint32_t)c->x[1] != 10 || !HLE_FP_PLAIN(c)) return 0;
    float length = length_between((const Curve *)c->x[0], hle_s(c, 0), hle_s(c, 1));
    if (length != length) return 0;
    hle_set_s(c, 0, length);
    return 1;
}

// The parameter at `length` along the curve, or NaN. It depends on nothing but what an entry holds beside it.
static struct __attribute__((aligned(64))) Kept {
    uint32_t turn;                      // 0: empty; odd: a thread writes it
    float t;
    __m128i of[3];                      // c1, c2, c3, the curve's length, the length asked for
} kept[4096];

static float parameter_at(const Curve *k, float length, uint32_t place) {
    struct Kept *e = &kept[place % 4096];
    __m128i a = _mm_loadu_si128((const __m128i *)k->c1), b = _mm_loadu_si128((const __m128i *)&k->c2[1]),
            d = _mm_castps_si128(_mm_setr_ps(k->c3[2], k->length, length, 0));
    uint32_t turn = __atomic_load_n(&e->turn, __ATOMIC_ACQUIRE);
    if (turn && !(turn & 1)) {
        float t = e->t;
        __m128i same = _mm_and_si128(_mm_and_si128(_mm_cmpeq_epi32(a, e->of[0]), _mm_cmpeq_epi32(b, e->of[1])),
                                     _mm_cmpeq_epi32(d, e->of[2]));
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if (_mm_movemask_epi8(same) == 0xFFFF && __atomic_load_n(&e->turn, __ATOMIC_RELAXED) == turn) return t;
    }
    float t = length / k->length;
    for (int i = 0; i < 6; i++) {
        float off = length - length_between(k, 0, t);
        if (off != off) return off;
        if ((off > 0 ? off : -off) <= 0x1.47ae14p-7f || i == 5) break;
        float v = _mm_cvtss_f32(speed(k, _mm_set1_ps(t)));
        t += off / (v > 0x1.0624dep-10f ? v : 0x1.0624dep-10f);
        t = t < 0 ? 0 : t > 1 ? 1 : t;
    }
    if (!(turn & 1) && __atomic_compare_exchange_n(&e->turn, &turn, turn + 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) {
        __atomic_thread_fence(__ATOMIC_RELEASE);
        e->t = t, e->of[0] = a, e->of[1] = b, e->of[2] = d;
        __atomic_store_n(&e->turn, turn + 2, __ATOMIC_RELEASE);
    }
    return t;
}

static uint32_t curve_hash(const Curve *k) {
    uint64_t h = 0;
    for (int i = 0; i < 5; i++) h = (h ^ LD64((uint64_t)k->c1 + 8 * i)) * 0x9E3779B97F4A7C15, h ^= h >> 32;
    return (uint32_t)h;
}

// x0 curve, s0 the length
HLE_NATIVE(curve_parameter, "6e0132f5e76a2cf8c3678c68f7a20e11", 308) {
    if (!HLE_FP_PLAIN(c)) return 0;
    const Curve *k = (const Curve *)c->x[0];
    float t = parameter_at(k, hle_s(c, 0), curve_hash(k) ^ (uint32_t)c->v[0] * 0x9E3779B1u >> 16);
    if (t != t) return 0;
    hle_set_s(c, 0, t);
    return 1;
}

// x0 curve, x1 float * for the length at the nearest point, x2 the place, s0 the curve's length, s1 the step; returns
// the squared distance
HLE_NATIVE(curve_nearest, "8b514ce9e577f81fcf122ec7d679f9de", 76) {
    if (!HLE_FP_PLAIN(c)) return 0;
    const Curve *k = (const Curve *)c->x[0];
    float length = hle_s(c, 0), step = hle_s(c, 1), at = 0, nearest = -1, best = 0x1.fffffep127f;
    const float *place = (const float *)c->x[2];
    if (length > 0) {
        __m128 to = _mm_setr_ps(place[0], place[1], place[2], 0), c0 = _mm_loadu_ps(k->c0), c1 = _mm_loadu_ps(k->c1),
               c2 = _mm_loadu_ps(k->c2), c3 = _mm_loadu_ps(k->c3);
        uint32_t hash = curve_hash(k);
        do {
            float p = parameter_at(k, at, hash++);
            __m128 t = _mm_set1_ps(p), t2 = _mm_mul_ps(t, t), t3 = _mm_mul_ps(t, t2);
            __m128 v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(t, c1), c0), _mm_mul_ps(t2, c2)), _mm_mul_ps(t3, c3));
            v = _mm_sub_ps(v, to), v = _mm_mul_ps(v, v);
            float far = v[0] + v[1] + v[2];
            if (far != far) return 0;
            if (far < best) nearest = at, best = far;
            at += step;
        } while (at < length);
    }
    ST32(c->x[1], _mm_cvtsi128_si32(_mm_castps_si128(_mm_set_ss(nearest))));
    hle_set_s(c, 0, best);
    return 1;
}

static void some_sensors(HleCase *t) {          // two groups of up to 12 out of 20, near each other
    enum { ALL = 20, MOST = 12, ROOM = 6 };
    SensorGroup *g = (SensorGroup *)t->area;
    Sensor **list = (Sensor **)(g + 2), *s = (Sensor *)(list + 2 * MOST), **touching = (Sensor **)(s + ALL);
    for (int i = 0; i < ALL; i++) {
        for (int k = 0; k < 3; k++) s[i].place[k] = any(t, 100);
        s[i].radius = any(t, 100), s[i].type = (uint32_t)(t->rnd() % 7), s[i].host = (void *)(t->rnd() % 5);
        s[i].capacity = (uint16_t)(t->rnd() % (ROOM + 1)), s[i].count = (uint16_t)(t->rnd() % (ROOM + 1));
        s[i].touching = touching + ROOM * i;
    }
    for (int i = 0; i < 2; i++) {
        g[i].count = (int32_t)(t->rnd() % (MOST + 2)) - 1, g[i].sensors = list + MOST * i;
        for (int k = 0; k < MOST; k++) g[i].sensors[k] = s + t->rnd() % ALL;
    }
    t->c->x[1] = (uint64_t)g, t->c->x[2] = (uint64_t)(g + 1);
    t->c->fpcr = t->rnd() % 16 ? 0 : (t->rnd() & 7) << 22;
    t->result = HLE_NOTHING;
}
HLE_CASE(sensors_of_two_groups) { some_sensors(t); }
HLE_CASE(sensors_of_one_group) { some_sensors(t); }

static float a_curve(HleCase *t) {              // returns a length that fits it more or less
    static Curve last;                          // some come twice, for what is kept
    Curve *k = (Curve *)(t->area + 64 + t->rnd() % 64 * 4);
    if (t->rnd() % 4) {
        float size = t->rnd() % 4 ? 500 : 3, *f = last.c0;
        for (int i = 0; i < 12; i++) f[i] = any(t, i < 3 ? 1000 : size);
        last.length = any(t, 1);
        last.length = (last.length < 0 ? -last.length : last.length) * size * 3;
    }
    __builtin_memcpy(k, &last, sizeof last);
    t->c->x[0] = (uint64_t)k;
    t->c->fpcr = t->rnd() % 16 ? 0 : (t->rnd() & 7) << 22;
    t->result = HLE_V0;
    return last.length;
}

HLE_CASE(curve_length_between) {
    a_curve(t);
    t->c->x[1] = t->rnd() % 8 ? 10 : t->rnd() % 14;
    hle_set_s(t->c, 0, t->rnd() % 2 ? 0 : any(t, 1)), hle_set_s(t->c, 1, any(t, 1));
}

HLE_CASE(curve_parameter) {
    float length = a_curve(t), at = any(t, 1);
    hle_set_s(t->c, 0, t->rnd() % 4 ? length * (float)(t->rnd() % 16) * 0.0625f : length * at);
}

HLE_CASE(curve_nearest) {
    float length = a_curve(t), *place = (float *)(t->area + t->size - 12);
    for (int i = 0; i < 3; i++) place[i] = any(t, 1000);
    t->c->x[1] = (uint64_t)t->area + 16 + t->rnd() % 4 * 4, t->c->x[2] = (uint64_t)place;
    if (!(length < 1e6f)) length = 1;
    hle_set_s(t->c, 0, t->rnd() % 32 ? length : 0), hle_set_s(t->c, 1, length / (float)(1 + t->rnd() % 30) + 0.01f);
}
