@import "KSInteract3"
@import "Rec"

// Impulse sin1 => GainDB sinG1(-8) => String s1(220) => GainDB g1(0) => dac;
Impulse sin2 => String s2(320) => GainDB g2(0) => dac;
Impulse sin3 => String s3(420) => GainDB g3(0) => dac;

// Rec.mono(s1, "s1.wav");
// Rec.mono(s2, "s2.wav");
// Rec.mono(s3, "s3.wav");

// String.link(s1, 1::samp, s2, s2.delay()-samp, 0.1);
// String.link(s1, 1::samp, s2, 1::samp, 0.1);
// String.link(s2, 1::samp, s3, s3.delay()-samp, 0.1);
String.link(s2, 1::samp, s3, 1::samp, 0.1);

// s3.getAt(samp) @=> LinkedList l;
// 0.1234 => l.offset;



// s1.connect();

s3.connect();
s2.connect();

s2.printDelays();
s3.printDelays();

// <<< "\n\n\n" >>>;
// s2.getAt(samp) @=> LinkedList ll;
// s3.getAt(samp) @=> LinkedList ll3;
// the delay lines are connected to their respective inters...
// <<< ll.delay().isConnectedTo(ll3.inter()) >>>;
// <<< ll3.delay().isConnectedTo(ll.inter()) >>>;
// samp => now;

sin3.next(-1);
// sin2.next(1);
// samp => now;
// sin3.next(1);
// sin2.next(2);

chout <= "s off\tcpo\tmpo\tres" <= IO.nl();
chout <= "-----------------------------------------" <= IO.nl();  
for (int i; i < 10; i++) {
  samp => now;
  chout <= "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~" <= IO.nl();  
}
// second => now;
