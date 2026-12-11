@import "Interference/Interference"
@import "Rec"

// Rec.auto();


3 => int harms;
220 => float freq;

KS strs[2][harms];

for (int i; i < 2; i++) {
  for (int j; j < harms; j++) {
    freq => strs[i][j].freq;
  }
}

/*
  (2,

*/

// set up lattice
chout <= "r,c\n";
for (int i; i < harms; i++) {
  for (int j; j < harms; j++) {
    strs[0][i] @=> KS row;
    strs[1][j] @=> KS col;

    // u actually need to swap the i & j to calculate the harmonics
    1. / (j+2) => float prop_row;
    1. / (i+2) => float prop_col;

    <<< i, j, row, col, prop_row, prop_col >>>;
    CrossNode.addCross(row, prop_row, col, prop_col, 0.9);

    row => dac;
    col => dac;
  }
}

fun atk() {
  SinOsc s(330) => ADSR e(1::ms, 1::ms, 0.9, 1::second);

  Math.random2(0,1) => int i;
  Math.random2(0, harms-1) => int j;

  0 => i;
  2 => j;

  e => strs[i][j];

  e.keyOn(); 0.75::second => now; e.keyOff();
}

while (true) {
  atk();
  2::second => now;
}
