/*
 * The two contracts a sound generator must serve from get_param, since the
 * host ignores a hierarchy in module.json (DESIGN.md, Implementation notes):
 *
 *   chain_params  every key once, with its cell word and header name.
 *   ui_hierarchy  Main, one Instrument level per instrument, the organ's
 *                 Drawbars, Effects and Modulation. Every gate is on a key
 *                 its own knob writes (`type`, `mod`, `modN_kind`), because
 *                 the grid re-plans only when the key just written is a
 *                 condition key (DESIGN.md, Host check).
 *
 * Built once per instance in create_instance, which runs off the audio
 * callback on hosts from 1.7.0. Both stay well under the 128 KB buffers.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "quilt.h"

typedef struct {
    char *s;
    int len, cap, failed;
} sb_t;

static void sb_printf(sb_t *b, const char *fmt, ...) {
    if (b->failed) return;
    for (;;) {
        va_list ap;
        va_start(ap, fmt);
        int n = vsnprintf(b->s + b->len, (size_t)(b->cap - b->len), fmt, ap);
        va_end(ap);
        if (n < 0) { b->failed = 1; return; }
        if (b->len + n < b->cap) { b->len += n; return; }
        int cap = b->cap * 2 + n;
        char *s = realloc(b->s, (size_t)cap);
        if (!s) { b->failed = 1; return; }
        b->s = s;
        b->cap = cap;
    }
}

/* Every control draws its own picture (src/canvas.js, DESIGN.md Knob
 * pictures). The ones whose picture depends on the instrument also read TYPE,
 * and SWAY reads SPEED, so a page that has no cell for them still knows. */
static void viz_json(sb_t *b, const char *key) {
    static const char *const BY_TYPE[] = { "soft", "decay", "m_spot", "m_body", "p_spot", "p_body" };
    sb_printf(b, ",\"viz\":{\"kind\":\"custom:quilt\"");
    if (!strcmp(key, "sway")) sb_printf(b, ",\"extra_keys\":[\"type\",\"speed\"]");
    for (size_t i = 0; i < sizeof(BY_TYPE) / sizeof(BY_TYPE[0]); i++)
        if (!strcmp(key, BY_TYPE[i])) sb_printf(b, ",\"extra_keys\":[\"type\"]");
    sb_printf(b, "}");
}

static void param_json(sb_t *b, const param_def_t *d) {
    sb_printf(b, "{\"key\":\"%s\",\"name\":\"%s\",\"short_name\":\"%s\",", d->key, d->name, d->cell);
    if (d->kind == PK_ENUM) {
        sb_printf(b, "\"type\":\"enum\",\"options\":[");
        for (int i = 0; i < d->noptions; i++)
            sb_printf(b, "%s\"%s\"", i ? "," : "", d->options[i]);
        sb_printf(b, "],\"options_as_string\":true");
        /* Four numbers: the cell already says which, so no list over the page. */
        if (d == &QUILT_MOD_SELECT) sb_printf(b, ",\"peek\":false");
    } else if (d->kind == PK_INT) {
        sb_printf(b, "\"type\":\"int\",\"min\":%d,\"max\":%d", (int)d->min, (int)d->max);
    } else if (d->min < 0.0f) {   /* either way from the centre, as a percentage */
        sb_printf(b, "\"type\":\"float\",\"min\":%g,\"max\":%g,\"step\":0.01,\"unit\":\"%%\"",
                  (double)d->min, (double)d->max);
    } else if (d->unit) {
        sb_printf(b, "\"type\":\"float\",\"min\":%g,\"max\":%g,\"step\":0.5,\"unit\":\"%s\"",
                  (double)d->min, (double)d->max, d->unit);
    } else {
        sb_printf(b, "\"type\":\"float\",\"min\":0,\"max\":1,\"step\":0.01,\"unit\":\"%%\"");
    }
    viz_json(b, d->key);
    sb_printf(b, "}");
}

static void gate(sb_t *b, const char *type_name) {
    sb_printf(b, ",\"visible_if\":{\"param\":\"type\",\"equals\":\"%s\"}", type_name);
}

/* Only the instruments TYPE offers have keys, pages and gates; the first of
 * each shape names the shape's keys in chain_params. */
static int shape_listed_before(int t) {
    for (int j = 0; j < t; j++)
        if (QUILT_INST[quilt_type_inst(j)].shape == QUILT_INST[quilt_type_inst(t)].shape) return 1;
    return 0;
}

static int shape_offered(shape_t s) {
    for (int t = 0; t < QUILT_NTYPES; t++)
        if (QUILT_INST[quilt_type_inst(t)].shape == s) return 1;
    return 0;
}

static int organ_offered(void) { return shape_offered(SH_ORGAN); }

static void build_chain_params(sb_t *b) {
    sb_printf(b, "[");
    param_json(b, &QUILT_TYPE_PARAM);
    for (int i = 0; i < G_COUNT; i++) {
        sb_printf(b, ",");
        param_json(b, &QUILT_GLOBALS[i]);
    }
    for (int t = 0; t < QUILT_NTYPES; t++) {
        const instrument_t *in = &QUILT_INST[quilt_type_inst(t)];
        char key[48];
        snprintf(key, sizeof(key), "c_%s", in->slug);
        param_def_t c = { key, in->char_cell, in->char_name, PK_FLOAT, 0, 1, 0.5f, NULL, NULL, 0 };
        sb_printf(b, ",");
        param_json(b, &c);
    }
    for (int t = 0; t < QUILT_NTYPES; t++) {
        if (shape_listed_before(t)) continue;
        shape_t s = QUILT_INST[quilt_type_inst(t)].shape;
        for (int k = 0; k < quilt_shape_key_count(s); k++) {
            sb_printf(b, ",");
            param_json(b, quilt_shape_param(s, k));
        }
    }
    for (int i = 0; i < PL_COUNT; i++) {
        sb_printf(b, ",");
        param_json(b, &QUILT_PLAY[i]);
    }
    /* The Modulation page: which modulator, then each modulator's two blank
     * cells and its knobs as "modN_<key>", headed "Mod N <name>". */
    sb_printf(b, ",");
    param_json(b, &QUILT_MOD_SELECT);
    for (int m = 0; m < QUILT_MODS; m++) {
        for (int i = 0; i < 4; i++) {
            param_def_t d = QUILT_MOD_GAPS[i];
            char key[32];
            snprintf(key, sizeof(key), "mod%d_%s", m + 1, d.key);
            d.key = key;
            sb_printf(b, ",");
            param_json(b, &d);
        }
        for (int p = 0; p < MP_COUNT; p++) {
            param_def_t d = QUILT_MOD_PARAMS[p];
            char key[32], name[64];
            snprintf(key, sizeof(key), "mod%d_%s", m + 1, d.key);
            snprintf(name, sizeof(name), "Mod %d %s", m + 1, d.name);
            d.key = key;
            d.name = name;
            sb_printf(b, ",");
            param_json(b, &d);
        }
    }
    sb_printf(b, ",{\"key\":\"preset\",\"name\":\"Preset\",\"type\":\"int\",\"min\":0,\"max\":%d}]",
              QUILT_NPRESETS - 1);
}

static void key_list(sb_t *b, const char *first, const param_def_t *keys, int n) {
    sb_printf(b, "[");
    if (first) sb_printf(b, "\"%s\"", first);
    for (int i = 0; i < n; i++) sb_printf(b, "%s\"%s\"", (first || i) ? "," : "", keys[i].key);
    sb_printf(b, "]");
}

static void build_hierarchy(sb_t *b) {
    sb_printf(b, "{\"modes\":null,\"levels\":{");

    /* Main: TYPE SOFT <CHAR> DECAY / SWAY TONE SPACE VOL. All but one of the
     * CHAR keys are hidden at any moment, and the planner closes them up.
     * Every key is on exactly one page (DESIGN.md, One place for everything). */
    sb_printf(b, "\"root\":{\"label\":\"Quilt\",\"list_param\":\"preset\","
                 "\"count_param\":\"preset_count\",\"name_param\":\"preset_name\",\"knobs\":["
                 "\"type\",\"soft\"");
    for (int t = 0; t < QUILT_NTYPES; t++) sb_printf(b, ",\"c_%s\"", QUILT_INST[quilt_type_inst(t)].slug);
    sb_printf(b, ",\"decay\",\"sway\",\"tone\",\"space\",\"volume\"],\"params\":["
                 "{\"key\":\"type\"},{\"key\":\"soft\"}");
    for (int t = 0; t < QUILT_NTYPES; t++) {
        const instrument_t *in = &QUILT_INST[quilt_type_inst(t)];
        sb_printf(b, ",{\"key\":\"c_%s\"", in->slug);
        gate(b, in->name);
        sb_printf(b, "}");
    }
    sb_printf(b, ",{\"key\":\"decay\"},{\"key\":\"sway\"},{\"key\":\"tone\"},"
                 "{\"key\":\"space\"},{\"key\":\"volume\"}");
    for (int t = 0; t < QUILT_NTYPES; t++) {
        const instrument_t *in = &QUILT_INST[quilt_type_inst(t)];
        sb_printf(b, ",{\"level\":\"i_%s\",\"label\":\"%s\"}", in->slug, quilt_page_name(quilt_type_inst(t)));
    }
    for (int s = 0; s < SH_COUNT; s++)
        if (QUILT_SHAPES[s].extra_level && shape_offered((shape_t)s))
            sb_printf(b, ",{\"level\":\"%s\",\"label\":\"%s\"}",
                      QUILT_SHAPES[s].extra_level, QUILT_SHAPES[s].extra_label);
    sb_printf(b, ",{\"level\":\"fx\",\"label\":\"Effects\"}");
    if (organ_offered()) sb_printf(b, ",{\"level\":\"fx_organ\",\"label\":\"Effects\"}");
    sb_printf(b, ",{\"level\":\"play\",\"label\":\"Play\"}");
    for (int m = 1; m <= QUILT_MODS; m++) sb_printf(b, ",{\"level\":\"mod%d\",\"label\":\"Modulation\"}", m);
    sb_printf(b, "]}");

    /* One Instrument level per instrument, titled with its name (shortened
     * where the header has no room), so its labels are its own. Its CHAR
     * lives on Main only. */
    for (int t = 0; t < QUILT_NTYPES; t++) {
        const instrument_t *in = &QUILT_INST[quilt_type_inst(t)];
        const shape_def_t *sh = &QUILT_SHAPES[in->shape];
        sb_printf(b, ",\"i_%s\":{\"label\":\"%s\"", in->slug, quilt_page_name(quilt_type_inst(t)));
        gate(b, in->name);
        sb_printf(b, ",\"knobs\":");
        key_list(b, NULL, sh->keys, sh->nkeys);
        sb_printf(b, ",\"params\":");
        key_list(b, NULL, sh->keys, sh->nkeys);
        sb_printf(b, "}");
    }

    /* A shape's second page, shown for each instrument of that shape. */
    for (int s = 0; s < SH_COUNT; s++) {
        const shape_def_t *sh = &QUILT_SHAPES[s];
        if (!sh->extra_level) continue;
        for (int t = 0; t < QUILT_NTYPES; t++) {
            const instrument_t *in = &QUILT_INST[quilt_type_inst(t)];
            if (in->shape != (shape_t)s) continue;
            sb_printf(b, ",\"%s\":{\"label\":\"%s\"", sh->extra_level, sh->extra_label);
            gate(b, in->name);
            sb_printf(b, ",\"knobs\":");
            key_list(b, NULL, sh->extra, sh->nextra);
            sb_printf(b, ",\"params\":");
            key_list(b, NULL, sh->extra, sh->nextra);
            sb_printf(b, "}");
            break;   /* one gate per level: an extra page serves one instrument */
        }
    }

    /* Effects: the plate and DRIVE on top, SPEED below. SPEED is hidden where
     * it would do nothing: on the vibraphone (its fan speed is MOTOR) and on
     * the organ (the Leslie has SLOW and FAST). A gate is one comparison, so
     * the organ gets its own Effects level without SPEED, and the other
     * level hides SPEED for the vibraphone. tests/plan.test.mjs checks both. */
    sb_printf(b, ",\"fx\":{\"label\":\"Effects\"");
    if (organ_offered()) sb_printf(b, ",\"visible_if\":{\"param\":\"type\",\"not_equals\":\"Tonewheel Organ\"}");
    sb_printf(b, ",\"knobs\":[\"size\",\"dark\",\"delay\",\"drive\","
                 "\"speed\"],\"params\":[\"size\",\"dark\",\"delay\",\"drive\",{\"key\":\"speed\"");
    for (int t = 0; t < QUILT_NTYPES; t++) {
        const int i = quilt_type_inst(t);
        if (quilt_speed_shown(i) || QUILT_INST[i].shape == SH_ORGAN) continue;
        sb_printf(b, ",\"visible_if\":{\"param\":\"type\",\"not_equals\":\"%s\"}", QUILT_INST[i].name);
        break;
    }
    sb_printf(b, "}]}");
    if (organ_offered())
        sb_printf(b, ",\"fx_organ\":{\"label\":\"Effects\",\"visible_if\":{\"param\":\"type\",\"equals\":"
                     "\"Tonewheel Organ\"},\"knobs\":[\"size\",\"dark\",\"delay\",\"drive\"],"
                     "\"params\":[\"size\",\"dark\",\"delay\",\"drive\"]}");

    /* Play: the breath controller's input, then LAYER. SPLIT shows its note
     * and the two instruments; CYCLE the four. A gate is one comparison. */
    sb_printf(b, ",\"play\":{\"label\":\"Play\",\"knobs\":[");
    for (int i = 0; i < PL_COUNT; i++) sb_printf(b, "%s\"%s\"", i ? "," : "", QUILT_PLAY[i].key);
    sb_printf(b, "],\"params\":[");
    for (int i = 0; i < PL_COUNT; i++) {
        sb_printf(b, "%s{\"key\":\"%s\"", i ? "," : "", QUILT_PLAY[i].key);
        if (i == PL_SPLIT) sb_printf(b, ",\"visible_if\":{\"param\":\"layer\",\"equals\":\"Split\"}");
        if (i == PL_A || i == PL_B) sb_printf(b, ",\"visible_if\":{\"param\":\"layer\",\"not_equals\":\"Off\"}");
        if (i == PL_C || i == PL_D) sb_printf(b, ",\"visible_if\":{\"param\":\"layer\",\"equals\":\"Cycle\"}");
        sb_printf(b, "}");
    }
    sb_printf(b, "]}");

    /* Modulation, one level per modulator, shown while MOD names it. Each
     * KIND shows its own two knobs and hides the rest; Velocity has none, so
     * two blank cells hold the destinations on the bottom row. Every KIND
     * leaves exactly eight cells. tests/plan.test.mjs checks each. */
    static const struct { const char *key, *kind; } SHOWN[] = {
        { "shape", "LFO" }, { "rate", "LFO" }, { "rise", "Envelope" }, { "fall", "Envelope" },
        { "axis", "MPE" }, { "lag", "MPE" }, { "gap1", "Velocity" }, { "gap2", "Velocity" },
        { "gap3", "Breath" }, { "gap4", "Breath" },
    };
    for (int m = 1; m <= QUILT_MODS; m++) {
        char keys[16][24];
        int n = 0;
        snprintf(keys[n++], 24, "mod");
        snprintf(keys[n++], 24, "mod%d_kind", m);
        for (size_t i = 0; i < sizeof(SHOWN) / sizeof(SHOWN[0]); i++) snprintf(keys[n++], 24, "mod%d_%s", m, SHOWN[i].key);
        for (int r = 1; r <= 2; r++) {
            snprintf(keys[n++], 24, "mod%d_aim%d", m, r);
            snprintf(keys[n++], 24, "mod%d_depth%d", m, r);
        }
        sb_printf(b, ",\"mod%d\":{\"label\":\"Modulation\",\"visible_if\":{\"param\":\"mod\",\"equals\":\"%d\"},\"knobs\":[", m, m);
        for (int i = 0; i < n; i++) sb_printf(b, "%s\"%s\"", i ? "," : "", keys[i]);
        sb_printf(b, "],\"params\":[");
        for (int i = 0; i < n; i++) {
            sb_printf(b, "%s{\"key\":\"%s\"", i ? "," : "", keys[i]);
            if (i >= 2 && i < 2 + (int)(sizeof(SHOWN) / sizeof(SHOWN[0])))
                sb_printf(b, ",\"visible_if\":{\"param\":\"mod%d_kind\",\"equals\":\"%s\"}", m, SHOWN[i - 2].kind);
            sb_printf(b, "}");
        }
        sb_printf(b, "]}");
    }
    sb_printf(b, "}}");
}

int quilt_build_contracts(quilt_t *q) {
    sb_t a = { malloc(16384), 0, 16384, 0 }, h = { malloc(16384), 0, 16384, 0 };
    if (!a.s || !h.s) a.failed = 1;
    if (!a.failed) build_chain_params(&a);
    if (!a.failed && h.s) build_hierarchy(&h);
    if (a.failed || h.failed || !h.s) {
        free(a.s);
        free(h.s);
        return -1;
    }
    q->chain_params = a.s;
    q->chain_params_len = a.len;
    q->hierarchy = h.s;
    q->hierarchy_len = h.len;
    return 0;
}
