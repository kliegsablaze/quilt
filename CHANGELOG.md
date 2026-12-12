# Changelog

## 1.2.0

- **Breath input.** A MIDI breath controller (CC2; the new Play page's INPUT
  picks aftertouch or CC11 instead) drives the swell of the blown and bowed
  instruments: flutes, clarinet, choir, glass harmonica, solo cello and violin.
  Breath at 0 lets a held note fade. PRESS has a fourth choice, Breath, which
  is the default for those instruments; until a breath reading is seen it
  plays as Pad, so a Move without a controller is unchanged. Breath is also a
  modulator kind beside Velocity, MPE, LFO and Envelope.
- **Touch.** Pad pressure now also changes the note's character, set per
  instrument by TOUCH on the Instrument page. It starts at 0 (off), so
  existing presets sound as before. Turned up, it gives
  grit on the bowed strings, overblow on flutes and clarinet, a harder hammer
  or mallet (brighter) on pianos and mallets. It acts only while pressure
  arrives, so a sound with no pressure is the same as before.
- **LAYER.** A new Play page: LAYER Off, Split (A below the SPLIT note, B from
  it up) or Cycle (each new note takes the next of up to four instruments).
  The voice budget is the same 16.

## 1.1.1

- **Tine and Reed Piano touch.** Soft notes are round, nearly a pure tone;
  hard notes bark (tine) or bite (reed). Each velocity is as loud as before.
- **BARK and BITE no longer click** when turned while a note rings.
- **Presets read A to Z**, the whole list, with each instrument's three
  together. Some were renamed so they sort in place, e.g. Vibes Motor Off is
  now Vibraphone Motor Off and Organ Jazz Perc is Tonewheel Organ Jazz.
  Saved songs keep their sound and show the right preset name. Renamed:
  - E.Grand Bright, Drift: Electric Grand Punch, Electric Grand Drift
  - Upright Bare Hammer, Felt Lullaby: Felt Upright Bare, Felt Upright Lullaby
  - Glock Brass Mallets, Glock Far Away: Glockenspiel Brass, Glockenspiel Distant
  - Dulcimer Soft, Dulcimer Bright: Hammered Soft, Hammered Shimmer
  - Lever Harp: Harp Lever
  - Music Box: Kalimba Music Box
  - Nylon Bright, Nylon Warm: Nylon Guitar Bright, Nylon Guitar Warm
  - Pizz Violas, Pizz Cellos: Pizzicato Violas, Pizzicato Cellos
  - Cello Auto Bow, Cello Ponticello: Solo Cello Auto Bow, Solo Cello Bridge
  - Violin Auto Bow, Violin Sul Tasto: Solo Violin Auto Bow, Solo Violin Veiled
  - Ensemble Low, Ensemble High: String Ensemble Low, String Ensemble High
  - Organ 888 Ballad, Organ Jazz Perc: Tonewheel Organ 888, Tonewheel Organ Jazz
  - Chimes Muted, Chimes Cathedral: Tubular Bells Muted, Tubular Bells Church
  - Grand Open Lid, Grand Far Hall: Una Corda Open Lid, Una Corda Hall
  - Vibes Motor Off, Vibes Fast Motor: Vibraphone Motor Off, Vibraphone Fast
- **Knob pictures in Movy**: a value that jumps, as with step locks, shows at
  once instead of gliding or setting things moving.

## 1.1.0

### Modulation page

A new page after Effects, with four modulators. MOD picks which one you are
editing.

- **KIND**: what the modulator follows.
  - Velocity: how hard each note was played.
  - MPE: pressure, slide (CC74) or pitch bend, per note. Has LAG for smoothing.
  - LFO: seven shapes, from Sine to Random and Drift. Turn RATE right of
    centre for tempo-synced divisions (8 bars to 1/64), left for free
    speeds (one cycle in 50 s up to 20 Hz).
  - Envelope: RISE while a note is held, FALL after it is let go.
- **AIM / DEPTH**, twice: two destinations per modulator. Depth goes either
  way. The destinations are Tone, Soft, Character, Roll, Decay, Sway, Space,
  Volume, Type, and the next modulator's rate or depth (1 into 2, 2 into 3,
  3 into 4, 4 into 1).
  - **Roll** is the mallets' roll speed on Marimba and Xylophone, from a
    quarter of the speed to four times it.
  - **Type** picks a different instrument for each new note, so velocity can
    put hard notes on another instrument.
- Velocity, MPE and Envelope act on each note separately. The LFO is shared.
- Modulation never moves the knobs themselves: every page keeps showing what
  you set.
- Factory presets and turning TYPE leave this page alone. Saved sounds keep it.

### Knob pictures

Every knob draws a small picture of what it does: a hammer, a mallet, a
reed, a room. The pictures change with the instrument. Holding a knob shows
its number. Needs Schwung 1.7.3 or later; older versions show the usual dials.

### Presets and sounds

- Each instrument's three presets are now clearly different from each other.
  Each variation changes four to eight knobs instead of one.
- Every default sound starts with Space at 0 (no room).
- Felt Lullaby and other soft pianos: less hammer noise, more string.
- Breathy flutes and ocarina: the breath now moves with the note instead of
  sitting on top of it.
- Clarinet Bright: less hiss. Kalimba: gentler buzz, off by default.
- Harps ring for less time.
- Presets within each instrument are in alphabetical order.
- All 114 presets re-levelled to the same loudness (-26.5 LUFS).

### Fixes

- Pad pressure no longer clicks when it takes over a held note (worst on
  Clarinet and Choir).
- Fading notes no longer end in a gritty whistle (quantization distortion).
  The output is now dithered, and still ends in silence.
- Instrument page titles no longer get cut off.

### Other

- Module Help covers the Modulation page and explains the organ's drawbar
  order.
- License changed to PolyForm Strict 1.0.0.

## 1.0.0

- First release: 38 instruments, 114 presets.
