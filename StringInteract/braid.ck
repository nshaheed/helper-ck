@import "KSInteract3"

250::samp => dur len;

Strain str1(len) => blackhole;
Strain str2(len) => blackhole;
Strain str3(len) => blackhole;

20::samp => dur inc; // increment

// see braid1.jpg

// | | |
// | | |
// | | |

// [str1, str2, str3]

// 1a) str1 goes over str2
// [str2, str3, str1]

// 2) str3 goes over str1
// [str2, str3, str1]

// 3) str2 goes over str3
// [str3, str2, str1]

// 4) str1 goes over str2
// [str3, str1, str2]