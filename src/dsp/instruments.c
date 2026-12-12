/*
 * The recipes: thirty-eight instruments, the nine Instrument-page shapes and
 * the shared Main and Effects keys. DESIGN.md, The thirty-eight instruments
 * and Control surface.
 *
 * Labels follow DESIGN.md's rule: the cell is one plain word of five letters
 * or fewer, naming what you hear as the knob turns up; the header says it in
 * full. tests/plan.test.mjs checks every cell against the host's own fitter.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "quilt.h"

#define F(k, c, n, d) { k, c, n, PK_FLOAT, 0.0f, 1.0f, d, NULL, NULL, 0 }
#define I(k, c, n, lo, hi, d) { k, c, n, PK_INT, lo, hi, d, NULL, NULL, 0 }
#define E(k, c, n, opts, d) \
    { k, c, n, PK_ENUM, 0.0f, (float)(sizeof(opts) / sizeof(opts[0]) - 1), d, NULL, \
      opts, (int)(sizeof(opts) / sizeof(opts[0])) }
#define N(a) ((int)(sizeof(a) / sizeof(a[0])))

/* Where a held note's level comes from (DESIGN.md, Playing it with the Move). */
static const char *const PRESS_OPTS[] = { "Pad", "Auto", "Blend", "Breath" };

static const param_def_t MODAL_KEYS[] = {
    F("m_split", "Split", "Unison Detune", 0.3f),
    F("m_stiff", "Stiff", "String Stiffness", 0.5f),
    F("m_spot", "Spot", "Strike Point", 0.3f),
    F("m_body", "Body", "Body", 0.5f),
    F("m_noise", "Noise", "Mechanism Noise", 0.38f),
    F("m_damp", "Damp", "Damper", 0.5f),
    F("m_pedal", "Pedal", "Sustain Pedal", 0.0f),
    F("m_touch", "Touch", "Pressure Hardness", 0.0f),
};

static const param_def_t PLUCKED_KEYS[] = {
    F("p_spot", "Spot", "Pluck Point", 0.3f),
    F("p_body", "Body", "Body", 0.5f),
    F("p_edge", "Edge", "Edge (Brightness)", 0.5f),
    F("p_noise", "Noise", "Finger Noise", 0.37f),
    F("p_damp", "Damp", "Damper", 0.3f),
    F("p_stiff", "Stiff", "String Stiffness", 0.3f),
};

static const param_def_t BOWED_KEYS[] = {
    F("b_body", "Body", "Body", 0.6f),
    F("b_edge", "Edge", "Edge (Brightness)", 0.4f),
    E("b_press", "Press", "Pressure Source", PRESS_OPTS, 0.0f),
    F("b_swell", "Swell", "Swell Time", 0.3f),
    F("b_noise", "Noise", "Bow Noise", 0.2f),
    F("b_bite", "Bite", "Bow Bite", 0.3f),
    F("b_touch", "Touch", "Pressure Grit", 0.0f),
};

static const param_def_t BANDED_KEYS[] = {
    F("d_bow", "Bow", "Bow Speed", 0.4f),
    F("d_blur", "Blur", "Band Width", 0.2f),
    F("d_hit", "Hit", "Strike Mix", 0.0f),
    E("d_press", "Press", "Pressure Source", PRESS_OPTS, 0.0f),
    F("d_swell", "Swell", "Swell Time", 0.4f),
    F("d_noise", "Noise", "Friction Noise", 0.17f),
};

static const param_def_t AIR_KEYS[] = {
    F("a_onset", "Onset", "Tonguing", 0.3f),
    F("a_edge", "Edge", "Edge (Brightness)", 0.4f),
    E("a_press", "Press", "Pressure Source", PRESS_OPTS, 0.0f),
    F("a_swell", "Swell", "Swell Time", 0.2f),
    F("a_air", "Air", "Breath Noise", 0.26f),
    F("a_touch", "Touch", "Pressure Overblow", 0.0f),
};

static const param_def_t ORGAN_KEYS[] = {
    F("o_ping", "Ping", "Percussion", 0.0f),
    F("o_tail", "Tail", "Percussion Tail", 0.3f),
    F("o_click", "Click", "Key Click", 0.3f),
    F("o_leak", "Leak", "Wheel Leakage", 0.2f),
    F("o_slow", "Slow", "Leslie Slow Speed", 0.3f),
    F("o_fast", "Fast", "Leslie Fast Speed", 0.6f),
    I("o_1", "1'", "Drawbar 1'", 0, 8, 0),
};

/* Hammond registration 00 8800 000 (DESIGN.md, Banks), 1' on the page above. */
static const param_def_t ORGAN_DRAWBARS[] = {
    I("o_16", "16'", "Drawbar 16'", 0, 8, 0),
    I("o_513", "5.3'", "Drawbar 5 1/3'", 0, 8, 0),
    I("o_8", "8'", "Drawbar 8'", 0, 8, 8),
    I("o_4", "4'", "Drawbar 4'", 0, 8, 8),
    I("o_223", "2.7'", "Drawbar 2 2/3'", 0, 8, 0),
    I("o_2", "2'", "Drawbar 2'", 0, 8, 0),
    I("o_135", "1.6'", "Drawbar 1 3/5'", 0, 8, 0),
    I("o_113", "1.3'", "Drawbar 1 1/3'", 0, 8, 0),
};

static const param_def_t MACHINE_KEYS[] = {
    F("k_edge", "Edge", "Edge (Brightness)", 0.4f),
    F("k_swell", "Swell", "Swell Time", 0.4f),
    F("k_8", "8'", "8' Register", 0.8f),
    F("k_4", "4'", "4' Register", 0.4f),
    F("k_2", "2'", "2' Register", 0.0f),
};

static const param_def_t FM_KEYS[] = {
    F("f_tune", "Tune", "Bell Tuning", 0.5f),
    F("f_tine", "Tine", "Tine Depth", 0.4f),
    F("f_split", "Split", "Unison Detune", 0.2f),
};

static const param_def_t CHOIR_KEYS[] = {
    I("v_crowd", "Crowd", "Singers", 1, 3, 3),
    F("v_air", "Air", "Breath", 0.3f),
    F("v_swell", "Swell", "Swell Time", 0.4f),
    E("v_press", "Press", "Pressure Source", PRESS_OPTS, 0.0f),
    F("v_split", "Split", "Unison Detune", 0.3f),
};

const shape_def_t QUILT_SHAPES[SH_COUNT] = {
    [SH_MODAL] = { "m_", MODAL_KEYS, N(MODAL_KEYS), NULL, 0, NULL, NULL, 0 },
    [SH_PLUCKED] = { "p_", PLUCKED_KEYS, N(PLUCKED_KEYS), NULL, 0, NULL, NULL, 0 },
    [SH_BOWED] = { "b_", BOWED_KEYS, N(BOWED_KEYS), NULL, 0, NULL, NULL, 1 },
    [SH_BANDED] = { "d_", BANDED_KEYS, N(BANDED_KEYS), NULL, 0, NULL, NULL, 1 },
    [SH_AIR] = { "a_", AIR_KEYS, N(AIR_KEYS), NULL, 0, NULL, NULL, 1 },
    [SH_ORGAN] = { "o_", ORGAN_KEYS, N(ORGAN_KEYS), ORGAN_DRAWBARS, N(ORGAN_DRAWBARS),
                   "drawbars", "Drawbars", 1 },
    [SH_MACHINE] = { "k_", MACHINE_KEYS, N(MACHINE_KEYS), NULL, 0, NULL, NULL, 1 },
    [SH_FM] = { "f_", FM_KEYS, N(FM_KEYS), NULL, 0, NULL, NULL, 0 },
    [SH_CHOIR] = { "v_", CHOIR_KEYS, N(CHOIR_KEYS), NULL, 0, NULL, NULL, 1 },
};

const param_def_t QUILT_GLOBALS[G_COUNT] = {
    [G_SOFT] = F("soft", "Soft", "Softness", 0.6f),
    [G_DECAY] = F("decay", "Decay", "Decay / Release", 0.5f),
    [G_SWAY] = F("sway", "Sway", "Sway Depth", 0.0f),
    [G_SPACE] = F("space", "Space", "Reverb Amount", 0.0f),
    [G_VOLUME] = { "volume", "Vol", "Volume", PK_FLOAT, -60.0f, 6.0f, 0.0f, "dB", NULL, 0 },
    [G_SPEED] = F("speed", "Speed", "Sway Speed", 0.4f),
    [G_SIZE] = F("size", "Size", "Reverb Size", 0.5f),
    [G_DARK] = F("dark", "Dark", "Reverb Darkness", 0.4f),
    [G_DELAY] = F("delay", "Delay", "Reverb Pre-delay", 0.2f),
    [G_TONE] = F("tone", "Tone", "Master Tone", 0.5f),
    [G_DRIVE] = F("drive", "Drive", "Drive", 0.0f),
};

#define K FAM_KEYS
#define M FAM_MALLETS
#define S FAM_STRINGS
#define G FAM_GLASS
#define B FAM_BREATH

/* name, slug, family, engine, shape, CHAR cell, CHAR header,
 * then Main's soft, decay, sway, space for the factory preset. */
const instrument_t QUILT_INST[QUILT_NINST] = {
    { "Felt Upright", "felt_upright", K, ENG_MODAL, SH_MODAL, "Felt", "Felt Strip", .55f, .5f, 0, 0 },
    { "Una Corda Grand", "una_corda_grand", K, ENG_MODAL, SH_MODAL, "Hush", "Soft Pedal (Una Corda)", .5f, .65f, 0, 0 },
    { "Electric Grand", "electric_grand", K, ENG_MODAL, SH_MODAL, "Twang", "Bridge Pickups", .5f, .5f, .2f, 0 },
    { "Clavichord", "clavichord", K, ENG_WAVEGUIDE, SH_PLUCKED, "Bend", "Bebung (Pressure Bend)", .5f, .4f, 0, 0 },
    { "Tine Piano", "tine_piano", K, ENG_MODAL, SH_MODAL, "Bark", "Tine Bark (Voicing)", .6f, .55f, .3f, 0 },
    { "Reed Piano", "reed_piano", K, ENG_MODAL, SH_MODAL, "Bite", "Reed Bite (Pickup Gap)", .6f, .5f, .25f, 0 },
    { "Celesta", "celesta", K, ENG_MODAL, SH_MODAL, "Bell", "Bell Overtones", .55f, .5f, 0, 0 },
    { "Toy Piano", "toy_piano", K, ENG_MODAL, SH_MODAL, "Bell", "Bell Overtones", .45f, .5f, 0, 0 },
    { "Tonewheel Organ", "tonewheel_organ", K, ENG_BANKS, SH_ORGAN, "Lush", "Scanner Chorus", .5f, .3f, 0, 0 },
    { "Flute Organ", "flute_organ", K, ENG_BANKS, SH_MACHINE, "Puff", "Chiff", .6f, .3f, .1f, 0 },
    { "Harmonium", "harmonium", K, ENG_AIR, SH_AIR, "Beat", "Celeste Beating", .6f, .3f, 0, 0 },
    { "Glass E.Piano", "glass_e_piano", K, ENG_SYNTHETIC, SH_FM, "Glass", "Glass Bell", .6f, .55f, .2f, 0 },
    { "String Ensemble", "string_ensemble", K, ENG_BANKS, SH_MACHINE, "Lush", "Ensemble Chorus", .6f, .5f, 0, 0 },

    { "Vibraphone", "vibraphone", M, ENG_MODAL, SH_MODAL, "Motor", "Fan Motor Speed", .5f, .6f, .45f, 0 },
    { "Marimba", "marimba", M, ENG_MODAL, SH_MODAL, "Roll", "Mallet Roll", .5f, .58f, 0, 0 },
    { "Xylophone", "xylophone", M, ENG_MODAL, SH_MODAL, "Roll", "Mallet Roll", .6f, .55f, 0, 0 },
    { "Glockenspiel", "glockenspiel", M, ENG_MODAL, SH_MODAL, "Bell", "Bell Overtones", .7f, .5f, 0, 0 },
    { "Tubular Bells", "tubular_bells", M, ENG_MODAL, SH_MODAL, "Mute", "Hand Damping", .5f, .55f, 0, 0 },
    { "Handbells", "handbells", M, ENG_MODAL, SH_MODAL, "Minor", "Minor Third (Tierce)", .6f, .55f, 0, 0 },
    { "Handpan", "handpan", M, ENG_MODAL, SH_MODAL, "Ring", "Harmonic Ring", .65f, .55f, 0, 0 },
    { "Tongue Drum", "tongue_drum", M, ENG_MODAL, SH_MODAL, "Ring", "Harmonic Ring", .6f, .5f, 0, 0 },
    { "Kalimba / Music Box", "kalimba_music_box", M, ENG_MODAL, SH_MODAL, "Buzz", "Mbira Buzzers", .6f, .55f, 0, 0 },

    { "Harp", "harp", S, ENG_WAVEGUIDE, SH_PLUCKED, "Bloom", "Sympathetic Ring", .6f, .45f, 0, 0 },
    { "Nylon Guitar", "nylon_guitar", S, ENG_WAVEGUIDE, SH_PLUCKED, "Bloom", "Sympathetic Ring", .6f, .5f, 0, 0 },
    { "Hammered Dulcimer", "hammered_dulcimer", S, ENG_MODAL, SH_MODAL, "Bloom", "Sympathetic Ring", .6f, .55f, 0, 0 },
    { "Pizzicato", "pizzicato", S, ENG_WAVEGUIDE, SH_PLUCKED, "Deep", "Viola to Cello", .7f, .65f, 0, 0 },
    { "Solo Cello", "solo_cello", S, ENG_WAVEGUIDE, SH_BOWED, "Veil", "Bow Position (Sul Tasto)", .6f, .4f, .3f, 0 },
    { "Solo Violin", "solo_violin", S, ENG_WAVEGUIDE, SH_BOWED, "Veil", "Bow Position (Sul Tasto)", .6f, .4f, .3f, 0 },
    { "String Section", "string_section", S, ENG_WAVEGUIDE, SH_BOWED, "Width", "Player Spread", .6f, .5f, .2f, 0 },

    { "Bowed Vibes", "bowed_vibes", G, ENG_BANDED, SH_BANDED, "Grip", "Bow Grip", .6f, .6f, 0, 0 },
    { "Glass Harmonica", "glass_harmonica", G, ENG_BANDED, SH_BANDED, "Wet", "Wet Finger", .7f, .5f, 0, 0 },
    { "Singing Bowl", "singing_bowl", G, ENG_BANDED, SH_BANDED, "Beat", "Mode Beating", .6f, .65f, 0, 0 },

    { "Flute", "flute", B, ENG_AIR, SH_AIR, "Cover", "Lip Cover", .6f, .3f, .4f, 0 },
    { "Pan Flute", "pan_flute", B, ENG_AIR, SH_AIR, "Puff", "Chiff", .6f, .3f, .15f, 0 },
    { "Ocarina", "ocarina", B, ENG_AIR, SH_AIR, "Pure", "Purity", .6f, .3f, .15f, 0 },
    { "Recorder", "recorder", B, ENG_AIR, SH_AIR, "Puff", "Chiff", .6f, .3f, .1f, 0 },
    { "Clarinet", "clarinet", B, ENG_AIR, SH_AIR, "Reed", "Reed Stiffness", .6f, .35f, 0, 0 },
    { "Choir", "choir", B, ENG_SYNTHETIC, SH_CHOIR, "Vowel", "Vowel (Oo, Oh, Ah)", .6f, .5f, .2f, 0 },
};

/* TYPE offers only the instruments whose engine is built, so nothing on the
 * Move is a stand-in (DESIGN.md, Build order). Each joins this list, in the
 * catalogue's order, when its sound is done; tests check the two agree. */
const char *const QUILT_TYPE_NAMES[QUILT_NTYPES] = {
    "Felt Upright", "Una Corda Grand", "Electric Grand", "Clavichord", "Tine Piano", "Reed Piano",
    "Celesta", "Toy Piano", "Tonewheel Organ", "Flute Organ", "Harmonium", "Glass E.Piano", "String Ensemble",
    "Vibraphone", "Marimba", "Xylophone", "Glockenspiel", "Tubular Bells", "Handbells",
    "Handpan", "Tongue Drum", "Kalimba / Music Box", "Harp", "Nylon Guitar", "Hammered Dulcimer",
    "Pizzicato", "Solo Cello", "Solo Violin", "String Section",
    "Bowed Vibes", "Glass Harmonica", "Singing Bowl",
    "Flute", "Pan Flute", "Ocarina", "Recorder", "Clarinet",
    "Choir",
};

const param_def_t QUILT_TYPE_PARAM = {
    "type", "Type", "Instrument", PK_ENUM, 0.0f, QUILT_NTYPES - 1, 0.0f, NULL,
    QUILT_TYPE_NAMES, QUILT_NTYPES
};

int quilt_type_inst(int t) { return quilt_instrument_by_name(QUILT_TYPE_NAMES[t]); }

/* The Instrument page's title. The header gives the page name about 50
 * pixels beside the slot's title, so the longer names are cut down, to the
 * word the presets already use where there is one; tests/plan.test.mjs
 * measures every one with the host's own font. */
static const char *const PAGE_NAMES[][2] = {
    { "Felt Upright", "Upright" },       { "Una Corda Grand", "Una Corda" },
    { "Electric Grand", "E.Grand" },     { "Tonewheel Organ", "Organ" },
    { "Flute Organ", "Pipe Organ" },     { "Glass E.Piano", "Glass EP" },
    { "String Ensemble", "Ensemble" },   { "Glockenspiel", "Glock" },
    { "Tubular Bells", "Chimes" },       { "Tongue Drum", "Tongue" },
    { "Kalimba / Music Box", "Kalimba" }, { "Nylon Guitar", "Nylon" },
    { "Hammered Dulcimer", "Dulcimer" }, { "String Section", "Strings" },
    { "Bowed Vibes", "Bow Vibes" },      { "Glass Harmonica", "Armonica" },
    { "Singing Bowl", "Bowl" },
};

const char *quilt_page_name(int inst) {
    for (size_t k = 0; k < sizeof(PAGE_NAMES) / sizeof(PAGE_NAMES[0]); k++)
        if (!strcmp(PAGE_NAMES[k][0], QUILT_INST[inst].name)) return PAGE_NAMES[k][1];
    return QUILT_INST[inst].name;
}

int quilt_type_index(int inst) {
    for (int t = 0; t < QUILT_NTYPES; t++)
        if (!strcmp(QUILT_TYPE_NAMES[t], QUILT_INST[inst].name)) return t;
    return -1;
}

/* Each instrument's default sound, the one turning TYPE onto it brings back:
 * "key=value" pairs over every page. `char` is its CHAR, `m_...` its own
 * page, and Main or Effects keys by name; Main also starts from the table
 * above, and any Effects key not named here from its shared default.
 * VOL is never touched (DESIGN.md, Every instrument starts beautiful). */
static const struct { const char *name, *values; } VOICINGS[] = {
    /* Close and intimate (Frahm): a thick strip, the action loud and near, a
     * little presence, a small warm room. */
    { "Felt Upright", "char=0.35 m_noise=0.47 m_split=0.6 m_body=0.6 m_damp=0.3 "
                      "size=0.35 dark=0.55 delay=0.08 tone=0.55 drive=0.1 trim=2.4" },
    /* Further off, on two strings, a touch darker, in a large hall. */
    { "Una Corda Grand", "char=0.45 m_noise=0.28 m_spot=0.25 m_split=0.45 m_body=0.55 m_damp=0.3 "
                         "size=0.65 dark=0.45 delay=0.3 tone=0.45 trim=4.2" },
    /* A slow motor, released bars left to ring a little, a shimmering plate. */
    { "Vibraphone", "char=0.22 m_split=0.05 m_body=0.7 m_noise=0.23 m_damp=0.15 "
                    "size=0.6 dark=0.35 delay=0.25 trim=2.2" },
    /* A CP-70 in a ballad: pickups a third up, a slow auto-pan, a modest room. */
    { "Electric Grand", "char=0.35 m_noise=0.33 m_body=0.5 m_split=0.2 m_damp=0.3 "
                        "size=0.45 dark=0.5 delay=0.12 speed=0.25 trim=2.3" },
    /* A suitcase tine piano: voiced a little toward bark, the stereo
     * vibrato slow, a small room. */
    { "Tine Piano", "char=0.4 m_split=0.1 m_body=0.6 m_noise=0.3 m_damp=0.3 "
                    "size=0.45 dark=0.5 delay=0.12 speed=0.3 trim=1.0" },
    /* A reed piano turned down in a small room: its own tremolo, the
     * amplifier just warm. */
    { "Reed Piano", "char=0.45 m_split=0.08 m_body=0.5 m_noise=0.3 m_damp=0.3 "
                    "size=0.35 dark=0.55 delay=0.08 speed=0.45 drive=0.15 trim=0.7" },
    /* A Whiter Shade of Pale: flutes 00 8800 000, the Leslie slow, the
     * scanner part way to C3, the preamp a little warm. */
    { "Tonewheel Organ", "char=0.6 o_click=0.35 o_leak=0.25 o_8=8 o_4=8 "
                         "size=0.4 dark=0.5 delay=0.1 drive=0.2 trim=0.3" },
    /* A chamber organ in a stone church: a stopped 8' and an open 4', a
     * little chiff, a gentle tremulant. */
    { "Flute Organ", "char=0.45 k_edge=0.25 k_swell=0.35 k_8=0.8 k_4=0.5 k_2=0 "
                     "size=0.7 dark=0.45 delay=0.25 speed=0.55 trim=2.8" },
    /* An FM electric piano with its chorus: a little tink, the bell pair
     * on the twelfth, the pairs a few cents apart. */
    { "Glass E.Piano", "char=0.35 f_tune=0.5 f_tine=0.45 f_split=0.25 "
                       "size=0.5 dark=0.4 delay=0.15 speed=0.3 trim=2.1" },
    /* Oxygene: viola and violin registers, a slow swell, the ensemble deep. */
    { "String Ensemble", "char=0.7 k_edge=0.3 k_swell=0.45 k_8=0.8 k_4=0.6 k_2=0 "
                         "size=0.65 dark=0.45 delay=0.2 speed=0.3 trim=2.3" },
    /* Sugar-plum: felt hammers, a little of the bell, a medium room. */
    { "Celesta", "char=0.4 m_split=0.05 m_body=0.6 m_noise=0.33 m_damp=0.3 "
                 "size=0.55 dark=0.4 delay=0.2 trim=2.3" },
    /* Slightly out of tune and clangy, in a small room (Cage). */
    { "Toy Piano", "char=0.5 m_split=0.15 m_body=0.6 m_noise=0.38 m_damp=0 "
                   "size=0.3 dark=0.5 delay=0.05 trim=0.8" },
    /* Yarn mallets on rosewood, nearly dry. */
    { "Xylophone", "char=0 m_split=0.05 m_body=0.7 m_noise=0.33 m_damp=0 "
                   "size=0.45 dark=0.5 delay=0.15 trim=0.5" },
    /* Soft-wrapped mallets, long-ringing steel, a little darker. */
    { "Glockenspiel", "char=0.35 m_split=0.05 m_body=0.3 m_noise=0.23 m_damp=0 "
                      "size=0.6 dark=0.45 delay=0.25 tone=0.45 trim=2.3" },
    /* A thumb piano, its buzzers quiet; BUZZ brings them in. */
    { "Kalimba / Music Box", "char=0 m_split=0.1 m_body=0.7 m_noise=0.33 m_damp=0 "
                             "size=0.4 dark=0.5 delay=0.1 trim=0.8" },
    /* Chimes in a church: a light hand, the pedal half down, a big room. */
    { "Tubular Bells", "char=0.05 m_split=0.1 m_body=0.15 m_noise=0.3 m_damp=0.1 "
                       "size=0.7 dark=0.45 delay=0.3 trim=2.9" },
    /* Handbells, the tierce half in, the bells beating gently. */
    { "Handbells", "char=0.5 m_split=0.15 m_body=0.3 m_noise=0.27 m_damp=0 "
                   "size=0.65 dark=0.4 delay=0.25 trim=2.4" },
    /* Fingertips on the tuned fields, the shell's air under the low notes. */
    { "Handpan", "char=0.55 m_split=0.15 m_body=0.6 m_noise=0.33 m_damp=0 "
                 "size=0.6 dark=0.45 delay=0.2 trim=2.4" },
    /* Rubber mallets, a wooden box, a small room. */
    { "Tongue Drum", "char=0.5 m_split=0.1 m_body=0.65 m_noise=0.33 m_damp=0 "
                     "size=0.45 dark=0.5 delay=0.12 trim=1.2" },
    /* Courses a little apart, struck near the bridge, the undamped strings blooming. */
    { "Hammered Dulcimer", "char=0.55 m_split=0.35 m_spot=0.2 m_body=0.8 m_noise=0.33 m_damp=0 "
                           "size=0.5 dark=0.45 delay=0.15 trim=2.5" },
    /* A clavichord in a small room: the tangent toward the end, stiff brass,
     * the Bebung half in for when the pad is pressed. */
    { "Clavichord", "char=0.5 p_spot=0.25 p_body=0.5 p_edge=0.6 p_noise=0.4 p_damp=0.5 p_stiff=0.5 "
                    "size=0.3 dark=0.5 delay=0.05 trim=0.5" },
    /* A concert harp in a hall, its lower strings answering. */
    { "Harp", "char=0.4 p_spot=0.35 p_body=0.6 p_edge=0.45 p_noise=0.3 p_damp=0.05 p_stiff=0.2 "
              "size=0.65 dark=0.45 delay=0.25 trim=7.8" },
    /* Fingerstyle near the soundhole, the open strings ringing a little. */
    { "Nylon Guitar", "char=0.35 p_spot=0.25 p_body=0.65 p_edge=0.2 p_noise=0.37 p_damp=0.2 p_stiff=0.25 "
                      "size=0.45 dark=0.5 delay=0.12 trim=1.0" },
    /* Cellos and violas plucked with the pad of the finger, nearer the cello. */
    { "Pizzicato", "char=0.6 p_spot=0.45 p_body=0.7 p_edge=0.3 p_noise=0.4 p_damp=0.3 p_stiff=0.15 "
                   "size=0.6 dark=0.45 delay=0.2 trim=2.2" },
    /* Sul tasto, a light bow, a slow vibrato, in a warm room. */
    { "Solo Cello", "char=0.6 b_body=0.6 b_edge=0.4 b_press=3 b_swell=0.2 b_noise=0.18 b_bite=0.3 "
                    "size=0.5 dark=0.5 delay=0.15 speed=0.65 trim=2.3" },
    /* Ordinary bowing, between the fingerboard and the bridge, so the
     * bridge's bright resonances sing (the Iowa recordings). */
    { "Solo Violin", "char=0.4 b_body=0.6 b_edge=0.45 b_press=3 b_swell=0.3 b_noise=0.18 b_bite=0.25 "
                     "size=0.55 dark=0.45 delay=0.18 speed=0.68 trim=2.1" },
    /* A section in a hall, the players a little apart. */
    { "String Section", "char=0.5 b_body=0.6 b_edge=0.4 b_press=0 b_swell=0.3 b_noise=0.16 b_bite=0.2 "
                        "size=0.7 dark=0.45 delay=0.25 speed=0.62 trim=3.0" },
    /* A flute in a warm hall, the lip a little over the hole, a player's
     * vibrato: about 4.5 Hz and a dozen cents (the Iowa recordings). */
    { "Flute", "char=0.3 a_onset=0.3 a_edge=0.45 a_press=3 a_swell=0.2 a_air=0.22 "
               "size=0.6 dark=0.45 delay=0.2 speed=0.5 trim=2.5" },
    /* Stopped cane pipes, breathy, with their puff. */
    { "Pan Flute", "char=0.5 a_onset=0.25 a_edge=0.4 a_press=3 a_swell=0.2 a_air=0.2 "
                   "size=0.65 dark=0.45 delay=0.25 speed=0.55 trim=2.5" },
    /* A clay vessel, nearly a pure tone, a slow vibrato. */
    { "Ocarina", "char=0.5 a_onset=0.3 a_edge=0.4 a_press=3 a_swell=0.1 a_air=0.24 "
                 "size=0.55 dark=0.45 delay=0.2 speed=0.55 trim=3.6" },
    /* A wooden recorder: steady, sweet, a little chiff. */
    { "Recorder", "char=0.4 a_onset=0.35 a_edge=0.45 a_press=3 a_swell=0.15 a_air=0.22 "
                  "size=0.5 dark=0.5 delay=0.15 speed=0.5 trim=2.6" },
    /* The chalumeau: a soft reed, low breath, and no vibrato, as
     * clarinettists play. */
    { "Clarinet", "char=0.3 a_onset=0.3 a_edge=0.4 a_press=3 a_swell=0.2 a_air=0.22 "
                  "size=0.55 dark=0.5 delay=0.18 speed=0.55 trim=2.0" },
    /* A small choir on oo in a stone room, breathing together. */
    { "Choir", "char=0.25 v_crowd=3 v_air=0.3 v_swell=0.4 v_press=3 v_split=0.3 "
               "size=0.7 dark=0.45 delay=0.2 speed=0.45 trim=3.3" },
    /* A harmonium in a small room, the céleste half in (Nico). */
    { "Harmonium", "char=0.4 a_onset=0.2 a_edge=0.4 a_press=0 a_swell=0.3 a_air=0.22 "
                   "size=0.4 dark=0.5 delay=0.1 speed=0.4 trim=0.4" },
    /* A vibraphone bar bowed on its end, the motor off, ringing on. */
    { "Bowed Vibes", "char=0.5 d_bow=0.4 d_blur=0.15 d_hit=0 d_press=0 d_swell=0.35 d_noise=0.17 "
                     "size=0.65 dark=0.4 delay=0.25 trim=2.3" },
    /* Franklin's glass, a wet finger, a slow swell. */
    { "Glass Harmonica", "char=0.5 d_bow=0.4 d_blur=0.1 d_hit=0 d_press=3 d_swell=0.3 d_noise=0.15 "
                         "size=0.65 dark=0.4 delay=0.25 trim=2.4" },
    /* A bowl struck lightly, then rubbed, its pairs beating slowly. */
    { "Singing Bowl", "char=0.4 d_bow=0.35 d_blur=0.1 d_hit=0.4 d_press=0 d_swell=0.4 d_noise=0.15 "
                      "size=0.7 dark=0.4 delay=0.3 trim=3.7" },
    /* Rosewood and yarn, nearly dry. */
    { "Marimba", "char=0 m_split=0.05 m_body=0.75 m_damp=0 m_noise=0.34 "
                 "size=0.45 dark=0.5 delay=0.15 tone=0.52 trim=0.9" },
};

const char *quilt_voicing(int inst) {
    for (int i = 0; i < N(VOICINGS); i++)
        if (!strcmp(VOICINGS[i].name, QUILT_INST[inst].name)) return VOICINGS[i].values;
    return "";
}

int quilt_instrument_by_name(const char *name) {
    for (int i = 0; i < QUILT_NINST; i++)
        if (!strcmp(name, QUILT_INST[i].name)) return i;
    return -1;
}

int quilt_instrument_by_slug(const char *slug, int len) {
    for (int i = 0; i < QUILT_NINST; i++)
        if ((int)strlen(QUILT_INST[i].slug) == len && !strncmp(slug, QUILT_INST[i].slug, (size_t)len))
            return i;
    return -1;
}

int quilt_global_index(const char *key) {
    for (int i = 0; i < G_COUNT; i++)
        if (!strcmp(key, QUILT_GLOBALS[i].key)) return i;
    return -1;
}

int quilt_shape_key_count(shape_t s) {
    return QUILT_SHAPES[s].nkeys + QUILT_SHAPES[s].nextra;
}

const param_def_t *quilt_shape_param(shape_t s, int idx) {
    const shape_def_t *d = &QUILT_SHAPES[s];
    return idx < d->nkeys ? &d->keys[idx] : &d->extra[idx - d->nkeys];
}

int quilt_shape_key_in(shape_t s, const char *key) {
    int n = quilt_shape_key_count(s);
    for (int i = 0; i < n; i++)
        if (!strcmp(key, quilt_shape_param(s, i)->key)) return i;
    return -1;
}

int quilt_shape_key(const char *key, shape_t *shape_out) {
    for (int s = 0; s < SH_COUNT; s++) {
        const char *pre = QUILT_SHAPES[s].prefix;
        if (strncmp(key, pre, strlen(pre))) continue;
        int i = quilt_shape_key_in((shape_t)s, key);
        if (i >= 0) { *shape_out = (shape_t)s; return i; }
    }
    return -1;
}

static float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

int quilt_parse_value(const param_def_t *d, const char *val, float *out) {
    if (d->kind == PK_ENUM)
        for (int i = 0; i < d->noptions; i++)
            if (!strcmp(val, d->options[i])) { *out = (float)i; return 1; }
    char *end;
    float f = strtof(val, &end);
    if (end == val) return 0;
    if (d->kind == PK_FLOAT) { *out = clampf(f, d->min, d->max); return 1; }
    /* Ints and enum indices: a float index rounds, as the host's knobs send. */
    *out = clampf((float)(int)(f + 0.5f), d->min, d->max);
    return 1;
}

int quilt_format_value(const param_def_t *d, float v, char *buf, int buf_len) {
    int n;
    if (d->kind == PK_ENUM) n = snprintf(buf, (size_t)buf_len, "%s", d->options[(int)v]);
    else if (d->kind == PK_INT) n = snprintf(buf, (size_t)buf_len, "%d", (int)v);
    else n = snprintf(buf, (size_t)buf_len, "%.4f", (double)v);
    return (n < 0 || n >= buf_len) ? -1 : n;
}
