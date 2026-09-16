@import "KSInteract3"
@import "PlinkyRev"
@import "Tween"
@import "Rec"

PlinkyRev rev => dac;
0 => rev.wobble;
0.25 => rev.mix;
0.1 => rev.shim;

SinOsc sA => ADSR eA(1::ms, 1::ms, 0.9, 1::second) => String strA(250::samp)
  => GainDB gA(-18) => Pan2 panA => rev;

SinOsc sB(441) => ADSR eB(1::ms, 1::ms, 0.9, 1::second) => String strB(1*3*1.5*250::samp)
  => GainDB gB(-18) => Pan2 panB => rev;

strA.connect();
strB.connect();

<<< strB.fundamental() >>>;

// this sounds cools af
// eA.keyOn();
eB.keyOn();
3::second => now;
// eA.keyOff();
eB.keyOff();
// 0.1::second => now;
eA.keyOn(); 3::second => now; eA.keyOff();

20::second => now;