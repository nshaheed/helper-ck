@import "KSInteract3"
@import "PlinkyRev"
@import "Tween"

<<< "coolsound2" >>>;

PlinkyRev rev => dac;
0 => rev.wobble;
0.25 => rev.mix;
0.1 => rev.shim;

SinOsc sA => ADSR eA(1::ms, 1::ms, 0.9, 1::second) => String strA(250::samp) => GainDB gA(-18) => rev.left;

SinOsc sB(441) => ADSR eB(1::ms, 1::ms, 0.9, 1::second) => String strB(3*1.5*250::samp) => GainDB gB(-18) => rev.right;

SinOsc sC(331.1) => ADSR eC(1::ms, 1::ms, 0.9, 1::second) => String strC(1*(4./3.)*250::samp) => GainDB gC(-18) => rev;

SinOsc sD(110.1) => ADSR eD(1::ms, 1::ms, 0.9, 1::second) => String strD(8*250::samp) => GainDB gD(-18) => rev;


String.link(strA, 4::samp, strC, 4::samp, 0.9);
String.link(strB, 1000::samp, strC, 150::samp, 0.9);

String.link(strA, 200::samp, strD, 4::samp, 0.9);
String.link(strB, 400::samp, strD, 150::samp, 0.9);

strA.connect();
strB.connect();
strC.connect();

// this sounds cools af
0.7 => eC.gain;
0.5 => eD.gain;
// eA.keyOn(); eB.keyOn(); eC.keyOn(); eD.keyOn(); 8::second => now; eA.keyOff(); eB.keyOff(); eC.keyOff(); eD.keyOff();
// eC.keyOn(); eD.keyOn(); 8::second => now; eC.keyOff(); eD.keyOff();
// eA.keyOn(); eB.keyOn(); 3::second => now; eA.keyOff(); eB.keyOff();


eA.keyOn(); eB.keyOn(); 1.25::second => now;
eC.keyOn();
0.75::second => now;
eB.keyOff();
spork~ rampA(1.64, 8::second);
0.5::second => now; eD.keyOn();
1::second => now;
4::second => now; 

eA.keyOff(); eB.keyOff();
eC.keyOff(); eD.keyOff();

// 0.1::second => now;
// eA.keyOn(); 3::second => now; eA.keyOff();

fun rampA(float to, dur d) {
  // now + d => time later;
  // while(now < later) {
  //   0.0008 + sA.gain() => sA.gain;
  //   10::ms => now;
  // }
  // <<< "sa gain", sA.gain() >>>;
  // 1 => sA.gain;
  <<< "connect" >>>;
  Tween t(10::ms) -> "gain" -> sA;
  t.from(sA.gain()).to(to).keyOn(d) => now;
  1 => sA.gain;
}

50::second => now;