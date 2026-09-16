@import "KSInteract3"
@import "PlinkyRev"
@import "Tween"
@import "Rec"

<<< "coolsound3" >>>;

PlinkyRev rev => dac;
0 => rev.wobble;
0.25 => rev.mix;
0.1 => rev.shim;

SinOsc sA => ADSR eA(1::ms, 1::ms, 0.9, 1::second) => String strA(250::samp)
  => GainDB gA(-18) => Pan2 panA => rev;

SinOsc sB(441) => ADSR eB(1::ms, 1::ms, 0.9, 8::second) => String strB(3*1.5*250::samp)
  => GainDB gB(-18) => Pan2 panB => rev;

String strC(1.5*1.5*250::samp) => GainDB gC(-18) => Pan2 panC => rev;

-0.8 => panA.pan;
0 => panB.pan;
0.8 => panC.pan;

String.link(strA, 4::samp, strB, 1000::samp, 2);
String.link(strC, 32::samp, strB, 1100::samp, 1.3);
// String.link(strB, 4::samp, strB, 1000::samp, 0.7);

strA.connect();
strB.connect();
strC.connect();

eA.keyOn(); eB.keyOn();
spork~ modA(100::second);
spork~ modB(100::second);
3::second => now; eA.keyOff();
// 0.1::second => now;
eA.keyOn(); 3::second => now; eA.keyOff();

spork~ pitchB();


fun modA(dur d) {
  now + d => time later;
  while (now < later) {
    Tween t(5::ms) -> "gain" -> sA;
    t.ft(1,0.8).keyOn(0.8::second) => now;
    t.ft(0.8,1).keyOn(0.7::second) => now;
  }
}

fun modB(dur d) {
  now + d => time later;
  // 3::second => now;
  // <<< sB.gain() >>>;
  while (now < later) {
    Tween t(5::ms) -> "gain" -> sB;
    t.ft(1,0.8).keyOn(3::second) => now;
    t.ft(.8,1).keyOn(3::second) => now;
  }
}

fun pitchB() {
  strB.getInter(1) @=> Interference inter;
  // strB.getInter(2) @=> Interference interC;

  Tween it(10::ms) -> "offset" -> inter;
  it.ft(2.0, 0.6).keyOn(8::second);
  
  Tween t(10::ms) -> "freq" -> sB;

  10::second => now;
  // 0.1 => interC.offset;
  // <<< interC.offset() >>>;
  for (1 => int i; i < 7; i++) {
    <<< i >>>;
    t.ft(440+i, 440-i).keyOn(4::second) => now;
    t.ft(440-i, 440+i).keyOn(3::second) => now;

    if (i == 4) 0.25::second => now;

    // t.ft(220+i, 220-i).keyOn(5::second) => now;
    // t.ft(220-i, 220+i).keyOn(5::second) => now;    
  }
  
  t.ft(440+8, 440-8).keyOn(4::second) => now;
  0.25::second => now;
  t.ft(440-8, 441).keyOn(2::second) => now;
  eB.keyOff();
  // t.ft(440-8, 440+8).keyOn(3::second) => now;
}

80::second => now;