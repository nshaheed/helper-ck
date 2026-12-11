// -*- lexical-binding: t; -*-
@import "Rec"
@import "PlinkyRev"
@import "Waveform4"
@import "Lattice2"

// Rec.stereo(dac, "lattice.wav");

0.125::second => dur PULSE;

GainDB master(-12)[2] => Dyno comp[2] => PoleZero blocker[2] => PlinkyRev rev => dac;
// GainDB master(-12)[2] => Dyno comp[2] => HPF hpf(30)[2] => dac;
// PoleZero blocker[2] => PlinkyRev rev => dac;
// 0.1 => rev.mix;
0.2 => rev.mix;
comp[0].compress(); comp[1].compress();
.95 => blocker[0].blockZero => blocker[1].blockZero;

// set release time to be quite long to enhance sustain
2000::ms => comp[0].releaseTime => comp[1].releaseTime;
// set threshold to be a bit lower for more pronounced effect.
0.2 => comp[0].thresh => comp[1].thresh;
// set slope (in dB) above the threshold to 1/3 of what it would naturally be
0.33 => comp[0].slopeAbove => comp[1].slopeAbove;
// compensate for the gain reduction
2 => comp[0].gain => comp[1].gain;

1 => int size;

// [1., 0.5 * 3./4, 0.5 * 5./6.] @=> float ratios2[];
[1.] @=> float ratios2[];
dur delays2[2][size];

for (int i; i < 2; i++) {
  for (int j; j < size; j++) {
    0.5 * 1.5 * (1+i) * (ratios2[j]) * 50::samp => delays2[i][j];
    // <<< i, j, delays2[i][j] >>>;
  }
}

Lattice lattice1(3, [[100::samp, 150::samp, 200::samp * 7./8.],[200::samp, 300::samp, 1200::samp]], [["Q", "W", "E"],["A", "S", "D"]]) --> GG.scene();
// Lattice lattice1(1, [[100::samp],[200::samp]], [["Q", "W", "E"],["A", "S", "D"]]) --> GG.scene();
// Lattice lattice1;
lattice1.output => master;

// initialize strings and rhythms
"00" => lattice1.toggleOnstrings;
// "10" => lattice1.toggleOnstrings;

<<< "*****" >>>;
Lattice lattice2(1, delays2, [["I"],["L"]]) --> GG.scene();
<<< "*****lattice inited" >>>;
// Lattice lattice2(3, delays2, [["I","O","P"],["J","K","L"]]);
// Lattice lattice2(3, delays2) --> GG.scene();

lattice2.output => BRF notch(330,2.0)[2] => master;



// 1.01 => lattice2.offset;
lattice2.flipLetters();

// set gain
0.65 => lattice1.attack.atk_gain;

new Attack2 @=> lattice2.attack;
0.65 => lattice2.attack.atk_gain;

// 1 => lattice2.posX;

// String strs[2][size];
// Pan2 pans[2][size];
// [1,2,3,4] @=> int rhythms[];

// rhythms[] is the set of active rhythms
// rhythmPalette is all available rhythms
[2,3,5,7] @=> int rhythms[];
[2,3,5,7] @=> int rhythmPalette[];

fun run() {
  PULSE => now;
  while (true) {
    // with empty rhythm, skip attack
    if (rhythms.size() == 0) {
      PULSE => now;
      continue;
    }

    spork~ lattice1.atk();

    <<< "rsize", rhythms.size() >>>;
    Math.random2(0,rhythms.size()-1) => int beats_idx;
    rhythms[beats_idx] => int beats;

    1 * beats * PULSE => dur duration;

    if (lattice1.onstrings.size() != 0) {
      <<< "beats idx", beats_idx >>>;
      spork~ highlight(rboxes, beats, duration - 0.125::second);
      spork~ rboxes.runRhythms(beats, PULSE);
    }
    duration => now;
    // 8 * beats * 0.25::second => now;
  }
}

fun run2() {
  PULSE => now;
  while (true) {
    // with empty rhythm, skip attack
    if (rhythms.size() == 0) {
      PULSE => now;
      continue;
    }

    spork~ lattice2.atk();

    Math.random2(0,rhythms.size()-1) => int beats_idx;
    rhythms[beats_idx] => int beats;

    1 * beats * PULSE => dur duration;
    if (lattice2.onstrings.size() != 0) {
      spork~ highlight(rboxes2, beats, duration - 0.125::second);
      spork~ rboxes2.runRhythms(beats, PULSE);
    }
    duration => now;
    // 8 * beats * PULSE => now;
  }
}

fun int findInPalette(int beat) {
  for (int i; i < rhythmPalette.size(); i++ ) {
    if (rhythmPalette[i] == beat)return i;
  }

  return -1;
}

fun highlight(RhythmBoxes r, int beat, dur amnt) {
  findInPalette(beat) => int i;
  r.highlight(i);
  amnt => now;
  r.unhighlight(i);
}

// window title
GWindow.title( "lattice" );
GWindow.mouseMode(GWindow.MOUSE_HIDDEN);
// uncomment to fullscreen
// GWindow.fullscreen();
// position camera

// pos lattice 2
lattice2.posX(80);

class RhythmDot extends GGen {
  GCircle highlightRing --> GCircle highlightInner --> GCircle rhythm --> this;

  0.25 => rhythm.sca;
  1.7 => highlightInner.sca;
  1.2 => highlightRing.sca;

  Color.WHITE => rhythm.color;
  Color.BLACK => highlightInner.color;
  Color.YELLOW => highlightRing.color;

  0 => highlightRing.alpha;

  fun dotAlpha(float a) {
    a => rhythm.alpha;
  }

  fun ringAlpha(float a) {
    a => highlightRing.alpha;
  }

  fun ringColor(vec3 col) {
    col => highlightRing.color;
  }
}

class RhythmBoxes extends GGen {
  // TextBox texts[4] --> this;
  TextBox texts[];

  GPlane atk_level --> GPlane atk;
  GPlane rim --> atk;

  -0.6 => atk.posX;
  0.1 => atk.scaX;
  0.7 => atk.scaY;
  // RhythmDot beats[4];
  RhythmDot beats[];

  Color.BLUE => atk_level.color;
  // Color.BLUE => atk.color;
  0.01 => atk_level.posZ;

  1.8 => rim.scaX;
  1.1 => rim.scaY;
  Color.WHITE => rim.color;

  // "2" => texts[0].text;
  // "3" => texts[1].text;
  // "5" => texts[2].text;
  // "7" => texts[3].text;

  fun @construct() {
    init([1,2,3,4]);
  }
  fun @construct(int rhythms[]) {
    init(rhythms);
  }

  fun init(int rhythms[]) {
    // initalze rhythmdots
    int max;
    for (int r: rhythms) {
      Math.max(max, r) => max;
    }
    new RhythmDot[max] @=> beats;

    // initalize text
    new TextBox[rhythms.size()] @=> texts;

    texts --> this;
    atk --> texts[0];

    for (int i; i < rhythms.size(); i++) {
      Std.itoa(rhythms[i]) => texts[i].text;
    }

    for (int i: Std.range(texts.size())) {
      -1.5 + i => texts[i].posX;
    }

    for (int i: Std.range(beats.size())) {
      beats[i] --> texts[0];
      i => beats[i].posX;
      -0.75 => beats[i].posY;
      0 => beats[i].dotAlpha;
    }

  }


  fun activate(int i) {
    texts[i].activate();
  }

  fun deactivate(int i) {
    texts[i].deactivate();
  }

  fun highlight(int i) {
    texts[i].highlight();
  }

  fun unhighlight(int i) {
    texts[i].unhighlight();
  }

  fun highlightColor(vec3 color) {
    for (TextBox t: texts) {
      color => t._highlight.color;
    }
  }

  fun highlightSca(float sca) {
    for (TextBox t: texts) {
      sca => t._highlight.sca;
    }
  }

  fun float level(float s) {
    /*
      1 (sca) - 1 => pos 0

      - 0.25
      scale is 1, position is 0?

      | scale | pos   |
      | 1     | 0     |
      | 0.75  | -.125 |
      | 0.5   | -0.25 |
      | 0.25  | -.375 |

    */

    s => atk_level.scaY;
    // 0.25 => atk_level.scaY;
    (s / 2.) - 1. => atk_level.posY;
    -1. * (1. - s) / 2. => atk_level.posY;

    return s;
  }

  fun planeAlpha(float alph) {
    for (TextBox t: texts) {
      alph => t._plane.alpha;
    }
  }

  fun beatsPosY(float posy) {
    for (auto beat: beats) {
      posy => beat.posY;
    }
  }

  fun beatsRingColor(vec3 color) {
    for (auto beat: beats) {
      color => beat.ringColor;
    }
  }

  fun runRhythms(int n_beats, dur beat) {
    // setup
    for (int i; i < beats.size(); i++) {
      if (i < n_beats) {
	1. => beats[i].dotAlpha;
      } else {
	0. => beats[i].dotAlpha;
      }
    }
    // run
    for (int i; i < n_beats; i++) {
      1 => beats[i].ringAlpha;
      0.75::beat => now;
      0 => beats[i].ringAlpha;
      0.25::beat => now;
    }
  }
}


RhythmBoxes rboxes2(rhythmPalette) --> RhythmBoxes rboxes(rhythmPalette)
  --> GG.scene();

0.3 => rboxes.sca;
@(-3.7, 3, 0) => rboxes.pos;

Color.BLUE => rboxes2.highlightColor;
Color.BLUE => rboxes2.beatsRingColor;
1.1 => rboxes2.highlightSca;
0 => rboxes2.planeAlpha;
0.75 => rboxes2.beatsPosY;
lattice1.attack.atk_gain => rboxes.level => rboxes2.level;

2 => float WAVEFORM_Y;

// initalize rhythms
for (int r: rhythmPalette) {
  toggleRhythm(r);
}

spork~ run();
spork~ run2();
spork~ updateCamera();
// spork~ input();

// graphics render loop
while( true )
{
  // next graphics frame
  GG.nextFrame() => now;

  // camera movement
  // if (GWindow.key(GWindow.KEY_LEFT)) GG.camera().rotateY(GG.dt());
  // if (GWindow.key(GWindow.KEY_RIGHT)) GG.camera().rotateY(-GG.dt());

  // if (GWindow.key(GWindow.KEY_UP)) GG.camera().rotateX(GG.dt());
  // if (GWindow.key(GWindow.KEY_DOWN)) GG.camera().rotateX(-GG.dt());

  if (GWindow.keyUp(GWindow.KEY_UP)) incAtkGain();
  if (GWindow.keyUp(GWindow.KEY_DOWN)) decAtkGain();

  if (GWindow.keyUp(GWindow.KEY_1)) toggleRhythm(rhythmPalette[0]);
  if (GWindow.keyUp(GWindow.KEY_2)) toggleRhythm(rhythmPalette[1]);
  if (GWindow.keyUp(GWindow.KEY_3)) toggleRhythm(rhythmPalette[2]);
  if (GWindow.keyUp(GWindow.KEY_4)) toggleRhythm(rhythmPalette[3]);

  // if (GWindow.keyUp(GWindow.KEY_1)) toggleRhythm(1);
  // if (GWindow.keyUp(GWindow.KEY_2)) toggleRhythm(2);
  // if (GWindow.keyUp(GWindow.KEY_3)) toggleRhythm(3);
  // if (GWindow.keyUp(GWindow.KEY_4)) toggleRhythm(4);

  if (GWindow.key(GWindow.KEY_LEFTSHIFT) || GWindow.key(GWindow.KEY_RIGHTSHIFT)) {
    if (GWindow.keyUp(GWindow.KEY_Q)) "00" => lattice1.queued;
    if (GWindow.keyUp(GWindow.KEY_W)) "01" => lattice1.queued;
    if (GWindow.keyUp(GWindow.KEY_E)) "02" => lattice1.queued;
    if (GWindow.keyUp(GWindow.KEY_D)) "12" => lattice1.queued;
    if (GWindow.keyUp(GWindow.KEY_S)) "11" => lattice1.queued;
    if (GWindow.keyUp(GWindow.KEY_A)) "10" => lattice1.queued;

    // if (GWindow.keyUp(GWindow.KEY_I)) "00" => lattice2.queued;
    // if (GWindow.keyUp(GWindow.KEY_O)) "01" => lattice2.queued;
    // if (GWindow.keyUp(GWindow.KEY_P)) "02" => lattice2.queued;
    // if (GWindow.keyUp(GWindow.KEY_L)) "10" => lattice2.queued;
    // if (GWindow.keyUp(GWindow.KEY_K)) "11" => lattice2.queued;
    // if (GWindow.keyUp(GWindow.KEY_J)) "12" => lattice2.queued;
  } else {
    if (GWindow.keyUp(GWindow.KEY_Q)) lattice1.toggleOnstrings("00");
    if (GWindow.keyUp(GWindow.KEY_W)) lattice1.toggleOnstrings("01");
    if (GWindow.keyUp(GWindow.KEY_E)) lattice1.toggleOnstrings("02");
    if (GWindow.keyUp(GWindow.KEY_D)) lattice1.toggleOnstrings("12");
    if (GWindow.keyUp(GWindow.KEY_S)) lattice1.toggleOnstrings("11");
    if (GWindow.keyUp(GWindow.KEY_A)) lattice1.toggleOnstrings("10");

    // if (GWindow.keyUp(GWindow.KEY_I)) lattice2.toggleOnstrings("00");
    // if (GWindow.keyUp(GWindow.KEY_O)) lattice2.toggleOnstrings("01");
    // if (GWindow.keyUp(GWindow.KEY_P)) lattice2.toggleOnstrings("02");
    // if (GWindow.keyUp(GWindow.KEY_L)) lattice2.toggleOnstrings("10");
    // if (GWindow.keyUp(GWindow.KEY_K)) lattice2.toggleOnstrings("11");
    // if (GWindow.keyUp(GWindow.KEY_J)) lattice2.toggleOnstrings("12");
  }

  lattice1.updateLetters();
  lattice2.updateLetters();
}

fun int posX(string p) {
  p.charAt2(0) => Std.atoi => int x;
  return x;
}

fun int posY(string p) {
  p.charAt2(1) => Std.atoi => int y;
  return y;
}

fun void toggleRhythm(int r) {
  false => int contains;
  -1 => int idx;

  for (int i; i < rhythms.size(); i++) {
    if (rhythms[i] == r) {
      true => contains;
      i => idx;
      break;
    }
  }

  // need to find palette idx, assume it exists
  int paletteIdx;
  for (int i; i < rhythmPalette.size(); i++) {
    if (rhythmPalette[i] == r) {
      i => paletteIdx;
      break;
    }
  }

  if (contains) {
    rhythms.erase(idx);
    rboxes.deactivate(paletteIdx);
  } else {
    rhythms << r;
    rboxes.activate(paletteIdx);
  }

  // for (int i: rhythms) {
  //   chout <= i <= ", ";
  // }
  // chout <= IO.nl();
}

fun void toggleOnstrings(string pos, string ons[], TextBox txts[][]) {
  false => int contains;
  -1 => int idx;

  for (int i; i < ons.size(); i++) {
    if (ons[i] == pos) {
      true => contains;
      i => idx;
      break;
    }
  }

  posX(pos) => int i;
  posY(pos) => int j;

  if (contains) {
    ons.erase(idx);
    if (txts != null) txts[i][j].deactivate();
    // rboxes.deactivate(r-1);
  } else {
    ons << pos;
    if (txts != null) txts[i][j].activate();
    // rboxes.activate(r-1);
  }
}

fun void updateCamera() {
  // set initial camera position
  GG.scene().camera().posZ(8.0);
  GG.scene().camera().posX(0.0);
  @(-3.7, 3, 0) => rboxes.pos;

  // states:
  // 0: camera was zoomed in on left
  // 1: camera was zoomed out
  int zoomedOut;

  // camera was on left && no right playing -> camera stays on left
  // camera was on left && right starts playing -> camera zooms out;
  // camera was zoomed out && left is no longer playing -> camera stays zoomed out
  // camera was zoomed out && no one is playing -> camera stays zoomed out
  // camera was zoomed out && only left in playing -> camera zooms in


  while (true) {
    lattice1.onstrings.size() != 0 => int lattice1playing;
    lattice2.onstrings.size() != 0 => int lattice2playing;

    if (!zoomedOut && lattice2playing) {
      // zoomout
      GG.scene().camera().posZ(12.0);
      GG.scene().camera().posX(4.0);
      @(3.99, 4, 0) => rboxes.pos;
      0.4 => rboxes.sca;
      lattice2.posX(8);
      true => zoomedOut;
    } else if (zoomedOut && lattice1playing && !lattice2playing) {
      // zoom in
      GG.scene().camera().posZ(8.0);
      GG.scene().camera().posX(0.0);
      0.3 => rboxes.sca;
      @(-3.7, 3, 0) => rboxes.pos;
      lattice2.posX(80);
      false => zoomedOut;
    }
    PULSE => now;
  }
}

// keyboard input
// fun input() {
//   // the event
//   KBHit kb;

//   // time-loop
//   while( true ) {
//     // wait on kbhit event
//     kb =p> now;

//     // potentially more than 1 key at a time
//     while( kb.more() )
//     {
//       // print key value
//       <<< "ascii: ", kb.getchar() >>>;
//     }
//   }
// }

fun incAtkGain() {
  Math.min(1., 0.05 + lattice1.attack.atk_gain) => lattice1.attack.atk_gain => lattice2.attack.atk_gain;
  lattice1.attack.atk_gain => rboxes.level => rboxes2.level;

}

fun decAtkGain() {
  Math.max(0., lattice1.attack.atk_gain - 0.05) => lattice1.attack.atk_gain => lattice2.attack.atk_gain;
  lattice1.attack.atk_gain => rboxes.level => rboxes2.level;
}

// 30::second => now;
eon => now;