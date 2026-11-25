@import "Interference"
@import "Rec"

// Rec.auto();

// this is good shit
Impulse s1 => KS ks1(6) => HPF hpf1(30) => dac;
Impulse s2 => KS ks2(6.1) => HPF hpf2(30) => dac;

// start at -1
SinOsc s3(0.01, 0.75) => KS ks3(30) => HPF hpf3(30) => GainDB g3(-16) => dac.left;
SinOsc s4(0.01, 0.75) => KS ks4(150) => HPF hpf4(30) => GainDB g4(-16) => dac.right;

// eon => now;

CrossNode.addCross(ks1, 1::samp, ks2, 1::samp, 0.2);
CrossNode.addCross(ks3, 30::samp, ks1, 30::samp, 0.9);
CrossNode.addCross(ks3, 60::samp, ks4, 1::samp, 0.8);

1 => s1.next;

4::second => now;
1 => s2.next;

// 1 => s3.next;

for(30 => int i; i > 0; i--) {
  <<< i >>>;
  i * Math.random2f(0.1,1)::second => now;
  1 => s1.next;
  8 * Math.random2f(0.2,1)::second => now;
  1 => s2.next;  
}

40::second => now;