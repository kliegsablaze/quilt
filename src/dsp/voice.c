/*
 * Voices: how a note is started and released, and how voices are shared out.
 *
 *   - Every instrument TYPE offers plays through its engine: modal.c,
 *     fm.c, waveguide.c, or banks.c, whose keys are its own and take no
 *     voice.
 *   - Struck notes ring after release while a pedal holds them (CC64, or the
 *     modal page's PEDAL knob), and the damper stops them.
 *   - A global budget of modal oscillators, not a voice count, is the guard
 *     (DESIGN.md, Will it fit). A note takes what its register needs; when
 *     the pool or the voices run out, the quietest notes are stolen, and a
 *     stolen note fades over 3 ms as a ghost instead of clicking off.
 */
#include <math.h>
#include <string.h>

#include "quilt.h"

#define TWO_PI 6.28318530718f

static int named(int inst, const char *name) { return !strcmp(QUILT_INST[inst].name, name); }

int quilt_sway_is_tremolo(int inst) {
    /* SWAY is the vibraphone fan's depth (modal.c), the organ's Leslie
     * (fx.c) and the vibrato of the string machine, the bowed strings and
     * the winds and the choir (banks.c, waveguide.c, air.c, choir.c), not a
     * tremolo. */
    return !named(inst, "Vibraphone") && !named(inst, "Tonewheel Organ") && !named(inst, "String Ensemble") &&
           !bowed_supports(inst) && !air_sway_is_vibrato(inst) && !choir_supports(inst);
}

int quilt_sway_is_pan(int inst) {
    /* The reed piano's tremolo is in its amplifier, and the flute organ's
     * and the harmonium's is a tremulant, in the wind: one channel, no pan. */
    return !named(inst, "Reed Piano") && !named(inst, "Flute Organ") && !named(inst, "Harmonium");
}

int quilt_speed_shown(int inst) {
    /* SPEED is the tremolo's or the vibrato's rate; the fan has MOTOR and
     * the Leslie its own two speeds. */
    return !named(inst, "Vibraphone") && !named(inst, "Tonewheel Organ");
}

int quilt_built(int inst) {
    return modal_supports(inst) || fm_supports(inst) || waveguide_supports(inst) || bowed_supports(inst) ||
           air_supports(inst) || banded_supports(inst) || choir_supports(inst) || banks_supports(inst);
}

int quilt_modal_in_use(const quilt_t *q) {
    int n = 0;
    for (int i = 0; i < QUILT_VOICES; i++)
        if (q->v[i].active) n += q->v[i].osc;
    return n;
}

/* Moves a voice into a ghost slot to fade out, freeing its own slot. With
 * every ghost busy, the one furthest through its fade makes way. */
static void steal(quilt_t *q, int i) {
    voice_t *v = &q->v[i];
    if (!v->active) return;
    int slot = -1;
    float lowest = 2.0f;
    for (int g = QUILT_VOICES; g < QUILT_VOICES + QUILT_GHOSTS; g++) {
        if (!q->v[g].active) { slot = g; break; }
        if (q->v[g].fade < lowest) { lowest = q->v[g].fade; slot = g; }
    }
    q->v[slot] = *v;
    q->v[slot].held = 0;
    q->v[slot].fade_step = 1.0f / (0.003f * QUILT_SR);
    v->active = 0;
}

static int quietest(const quilt_t *q, int except_note) {
    int best = -1;
    float lo = 1e9f;
    for (int i = 0; i < QUILT_VOICES; i++) {
        const voice_t *v = &q->v[i];
        if (!v->active || v->note == except_note) continue;
        float l = v->peak * (v->held ? 4.0f : 1.0f);   /* keep held notes longer */
        if (l < lo) { lo = l; best = i; }
    }
    return best;
}

static void note_on(quilt_t *q, int note, int vel, const voice_mod_t *vm, const mod_ctx_t *c);

/* Layer cell A..D (0..3): the instrument it names, `main` for "Main", or -1
 * where it is Off. */
static int layer_cell(const quilt_t *q, int cell, int main) {
    const int o = (int)q->play[PL_A + cell];
    return o == 0 ? (cell < 2 ? main : -1) : quilt_type_inst(o - 1);
}

int quilt_layer_inst(const quilt_t *q, int cell) { return layer_cell(q, cell, q->type); }

/* LAYER: which instrument this note plays. SPLIT puts A below the split note
 * and B from it up; CYCLE gives each new note the next of A..D that is not
 * Off. The voices are the same pool, so the budget is unchanged. */
static int layer_pick(quilt_t *q, int note, int main) {
    const int mode = (int)q->play[PL_LAYER];
    if (mode == LY_SPLIT) return layer_cell(q, note < (int)q->play[PL_SPLIT] ? 0 : 1, main);
    if (mode != LY_CYCLE) return main;
    for (int k = 0; k < 4; k++) {
        const int cell = (q->layer_next + k) & 3, inst = layer_cell(q, cell, main);
        if (inst < 0) continue;
        q->layer_next = (cell + 1) & 3;
        return inst;
    }
    return main;
}

/* A note starts with its own modulation laid over the knobs, and on the
 * instrument TYPE's modulation chose for it (mod.c). */
void quilt_note_on(quilt_t *q, int note, int vel) {
    mod_ctx_t c;
    voice_mod_t vm;
    const int base = q->type;
    const int inst = layer_pick(q, note, mod_note(q, note, vel, &c, &vm));
    if (!q->key_down[note & 127]) { q->key_down[note & 127] = 1; q->held_keys++; }
    q->type = inst;
    q->type_by_mod = inst != base;
    mod_apply(q, &c, inst, NULL);
    note_on(q, note, vel, &vm, &c);
    mod_restore(q, &c);
    q->type = base;
    q->type_by_mod = 0;
}

static void note_on(quilt_t *q, int note, int vel, const voice_mod_t *vm, const mod_ctx_t *c) {
    if (banks_supports(q->type)) { banks_note_on(q, note, vel); return; }
    const int fm = fm_supports(q->type), wg = waveguide_supports(q->type), bow = bowed_supports(q->type);
    const int air = air_supports(q->type), band = banded_supports(q->type), ch = choir_supports(q->type);
    if (!fm && !wg && !bow && !air && !band && !ch && !modal_supports(q->type)) return;
    int slot = -1;
    for (int i = 0; i < QUILT_VOICES && slot < 0; i++)
        if (q->v[i].active && q->v[i].note == note) slot = i;
    if (slot >= 0) steal(q, slot);
    for (int i = 0; i < QUILT_VOICES && slot < 0; i++)
        if (!q->v[i].active) slot = i;
    if (slot < 0) {
        slot = quietest(q, -1);
        steal(q, slot);
    }

    /* Only modal notes draw on the oscillator budget. */
    const int modal = !fm && !wg && !bow && !air && !band && !ch;
    int need = modal ? modal_osc_needed(q, q->type, note) : 0;
    while (quilt_modal_in_use(q) + need > MODAL_BUDGET) {
        int victim = quietest(q, note);
        if (victim < 0) break;
        steal(q, victim);
    }
    int granted = MODAL_BUDGET - quilt_modal_in_use(q);
    if (granted > need) granted = need;
    if (granted < 8 && modal) granted = 8;

    voice_t *v = &q->v[slot];
    memset(v, 0, sizeof(*v));
    v->active = 1;
    v->held = 1;
    v->note = note;
    v->inst = q->type;
    v->vel = (float)vel / 127.0f;
    v->fade = 1.0f;
    v->mod = *vm;
    for (int g = 0; g < G_COUNT; g++) v->mod.gd[g] = q->g[g] - c->g[g];   /* what the note started under */
    if (fm) fm_note_on(q, v);
    else if (wg) waveguide_note_on(q, v);
    else if (bow) bowed_note_on(q, v);
    else if (air) air_note_on(q, v);
    else if (band) banded_note_on(q, v);
    else if (ch) choir_note_on(q, v);
    else modal_note_on(q, v, granted);
}

void quilt_note_off(quilt_t *q, int note) {
    if (q->key_down[note & 127]) { q->key_down[note & 127] = 0; q->held_keys--; }
    for (int i = 0; i < QUILT_VOICES; i++) {
        voice_t *v = &q->v[i];
        if (v->active && v->note == note) v->held = 0;
    }
    banks_note_off(q, note);
}

void quilt_pressure(quilt_t *q, int note, int value) {
    /* A note's own pressure, or a channel's: MPE gives each note a channel. */
    const int ch = q->midi_chan & 15;
    if (note >= 0 ? note == q->lead_note : ch == q->lead_chan) q->lead_press = (float)value / 127.0f;
    for (int i = 0; i < QUILT_VOICES; i++) {
        voice_t *v = &q->v[i];
        if (!v->active || (note >= 0 ? v->note != note : v->mod.chan != ch)) continue;
        v->press = v->pad = (float)value / 127.0f;
        v->got_press = 1;
    }
}

void quilt_breath(quilt_t *q, int value) {
    q->breath = (float)value / 127.0f;
    q->breath_seen = 1;
}

void quilt_all_off(quilt_t *q) {
    for (int i = 0; i < QUILT_VOICES; i++)
        if (q->v[i].active) quilt_note_off(q, q->v[i].note);
    for (int k = 0; k < BANK_KEYS; k++) banks_note_off(q, k);
    memset(q->key_down, 0, sizeof(q->key_down));
    q->held_keys = 0;
    q->pedal = 0;
}

void quilt_render(quilt_t *q, float *left, float *right, int frames) {
    float board[QUILT_MAX_BLOCK], bridge[QUILT_MAX_BLOCK], bl[QUILT_MAX_BLOCK], br[QUILT_MAX_BLOCK];
    memset(left, 0, sizeof(float) * (size_t)frames);
    memset(right, 0, sizeof(float) * (size_t)frames);
    memset(board, 0, sizeof(float) * (size_t)frames);
    memset(bridge, 0, sizeof(float) * (size_t)frames);
    memset(bl, 0, sizeof(float) * (size_t)frames);
    memset(br, 0, sizeof(float) * (size_t)frames);

    /* Knobs glide over about 20 ms instead of jumping, so turning one never
     * pops. What is read per sample ramps across the block from gs_prev. */
    memcpy(q->gs_prev, q->gs, sizeof(q->gs));
    const float k = 1.0f - expf(-(float)frames / (0.02f * QUILT_SR));
    for (int i = 0; i < G_COUNT; i++) q->gs[i] += (q->g[i] - q->gs[i]) * k;

    /* Each note renders under its own modulation, then what every note
     * shares under the newest note's (mod.c). */
    mod_block(q, frames);
    mod_ctx_t c;
    for (int i = 0; i < QUILT_VOICES + QUILT_GHOSTS; i++) {
        voice_t *v = &q->v[i];
        if (!v->active) continue;
        mod_voice(q, v, frames, &c);
        mod_apply(q, &c, v->inst, v->mod.gd);
        if (fm_supports(v->inst)) fm_render(q, v, left, right, frames);
        else if (waveguide_supports(v->inst)) waveguide_render(q, v, left, right, bridge, frames);
        else if (bowed_supports(v->inst)) bowed_render(q, v, bl, br, frames);
        else if (air_supports(v->inst)) air_render(q, v, left, right, frames);
        else if (banded_supports(v->inst)) banded_render(q, v, left, right, frames);
        else if (choir_supports(v->inst)) choir_render(q, v, left, right, frames);
        else modal_render(q, v, left, right, board, frames);
        mod_restore(q, &c);
    }
    mod_shared(q, &c);
    mod_apply(q, &c, q->type, q->shared_gd);
    waveguide_bank_render(q, bridge, left, right, frames);
    bowed_body(q, bl, br, left, right, frames);
    banks_render(q, left, right, frames);

    /* One motor for every vibraphone note. */
    int vib = quilt_instrument_by_name("Vibraphone");
    float rate = q->charv[vib] > 0.02f ? 0.7f + 10.0f * q->charv[vib] : 0.0f;
    q->motor = fmodf(q->motor + TWO_PI * rate * (float)frames / QUILT_SR, TWO_PI);

    fx_process(q, left, right, board, frames);
    /* VOL is applied after this returns (quilt.c), so its move is kept. */
    q->vol_d_prev = q->vol_d;
    q->vol_d = q->g[G_VOLUME] - c.g[G_VOLUME];
    mod_restore(q, &c);
}
