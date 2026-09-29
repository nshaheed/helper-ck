@import "KSInteract3"

Noise sin => GainDB sinG(-8) => String s1(220) => GainDB g1(-8) => blackhole;
String s2(320) => GainDB g2(-8) => dac;

String.link(s1, 5::samp, s2, 4::samp, 0.9);
s1.connect();
s2.connect();

0.25::second => now;
0 => sin.gain;



8::second => now;

