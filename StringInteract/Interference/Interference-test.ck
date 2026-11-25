@import "Interference"
@import "Rec"

// Rec.auto();

// this is good shit
// Impulse s => KS ks(6) => HPF hpf(30) => dac;

// Impulse s => KS ks1(80) => HPF hpf(30) => dac;
// s => KS ks2(120) => hpf;

// KS.addCross(ks1, 30::samp, ks2, 40::samp, 0.01);
// 1 => s.next;

// // more cool sounds
// SinOsc s(61) => KS ks1(480) => dac.left;
// SawOsc s2(430) => KS ks2(59) => dac.right;
// KS.addCross(ks1, 30::samp, ks2, 40::samp, 0.0);

// 0 => s2.gain;
// 0.8 => s.gain;
// 4::second => now;
// 0 => s.gain => s2.gain;

SinOsc s(61) => KS ks1(480) => PoleZero dc1 => dac.left;
SawOsc s2(480) => KS ks2(59) => PoleZero dc2 => dac.right;


2 => s.sync; // vibrato
SinOsc lfo(0.3) => s;

CrossNode.addCross(ks1, 30::samp, ks2, 40::samp, 0.9);

0.999 => dc1.blockZero => dc2.blockZero;

// <<< ks1.channels() >>>;

fun rn() {
  0 => s2.gain;
  0.8 => s.gain;
  4::second => now;
  // samp => now;
  0 => s.gain => s2.gain;
  <<< "DONE" >>>;
} spork~ rn();

// while(true) {
//   <<< now >>>;
//   samp => now;
// }


// 0.25 => dac.gain;

// Impulse i1 => KS ks1(60) => dac.left;
// Impulse i2 => KS ks2(80) => dac.right;
// KS.addCross(ks1, 1::samp, ks2, 1::samp, 0.5);

// 2 => i1.next;
// -2 => i2.next
  ;


// Noise s => Envelope e(10::ms) => KS ks(3) => HPF hpf(30) => dac;
// SinOsc s => GainDB g(-16) => dac;





50::second => now;

// instantiate a Interference
// Interference obj => blackhole;;

// // call obj.param() with argument of 5; same as obj.param(5)
// 0.9 => obj.offset;

// Step s1(0.) => blackhole;
// Step s2(-2.) => blackhole;

// s1 => obj.chan(0);
// s2 => obj.chan(1);

// // print
// <<< obj.offset() >>>;
// chout <= IO.nl();

// for(int i: Std.range(10)) {
//   // <<< obj.chan(1).last() >>>;
//   <<< obj.last() >>>;  
//   samp => now;
// }
