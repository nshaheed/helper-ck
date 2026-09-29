@import "KSInteract3"
@import "Interference/Interference"
@import "Rec"

Impulse sin1 => Delay d1(samp);
Impulse sin2 => Delay d2(samp);

Interference inter1 => dac;
Interference inter2 => dac;

d1 => inter1.chan(0);
d1 => inter2.chan(1);

d2 => inter2.chan(0);
d2 => inter1.chan(1);

0.1 => inter1.offset;
-0.1 => inter2.offset;

// s1.connect();
sin3.next(1);

chout <= "off\tin0\tin1\tmpo\tcarr" <= IO.nl();
chout <= "-----------------------------------------" <= IO.nl();  
for (int i; i < 10; i++) {
  samp => now;
  chout <= "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~" <= IO.nl();  
}
// second => now;
