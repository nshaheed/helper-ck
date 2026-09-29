@import "KSInteract3"
@import "Rec"

SinOsc sin1 => Envelope e1(5::ms) => GainDB sinG1(-8) => String s1(220) => GainDB g1(-8) => dac;
SinOsc sin2 => Envelope e2(5::ms) => GainDB sinG2(-8) => String s2(320) => GainDB g2(-8) => dac;
SinOsc sin3 => Envelope e3(5::ms) => GainDB sinG3(-8) => String s3(420) => GainDB g3(-8) => dac;

Rec.mono(s1, "s1.wav");
Rec.mono(s2, "s2.wav");
Rec.mono(s3, "s3.wav");

String.link(s1, 5::samp, s2, 4::samp, 0.);
String.link(s2, 10::samp, s3, 10::samp, 0.);
s1.connect();
s2.connect();
s3.connect();

e3.keyOn(); 
0.25::second => now;
e3.keyOff();



8::second => now;