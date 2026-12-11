@import "Interference/Interference"
@import "Waveform4"

public class Lattice extends GGen {
  3 => int size; // default size

  string _queued; // what is queued

  KS strs[][];
  Pan2 pans[][];
  UGen_Stereo output;
  // 0.1 => float _offset;
  0.9 => float _offset;  

  string onstrings[0];

  TextBox letters[][];
  Waveform wvfrms[][];
  string letter_keys[][];

  int _flip_letters;

  Attack attack;

  fun @construct() {
    dur ratios[2][3];

    for (int i; i < 2; i++) {
      for (int j; j < 3; j++) {
	(1+i) * (1.5 * (j+1)) * 50::samp => ratios[i][j];
      }
    }
    // my defaults
    init(3, ratios, [["Q","W","E"],["D","S","A"]]);
  }

  fun @construct(float freqs[][]) {
    new string[freqs.size()][freqs[0].size()] @=> string lttrkeys[][];
    init(freqs, lttrkeys);
  }

  fun @construct(float freqs[][], float offset) {
    offset => _offset;
    new string[freqs.size()][freqs[0].size()] @=> string lttrkeys[][];
    init(freqs, lttrkeys);
  }

  fun @construct(int sz, dur delays[][]) {
    init(sz, delays, [["","",""],["","",""]]);
  }

  fun @construct(int sz, dur delays[][], string lttrkeys[][]) {
    init(sz, delays, lttrkeys);
  }

  fun init(float freqs[][], string lttrkeys[][]) {
    freqs[0].size() => size;

    new KS[2][size] @=> strs;
    new Pan2[2][size] @=> pans;
    new TextBox[2][size] @=> letters;
    new Waveform[2][size] @=> wvfrms;
    lttrkeys @=> letter_keys;

    // set up strings
    for (int i; i < 2; i++) {
      for (int j; j < size; j++) {
	//
	new KS(freqs[i][j]) @=> KS str @=> strs[i][j];
	// strs[i][j] @=> KS str;

	// this is the original
	// (1+i) * (1.5 * (j+1)) * 50::samp => str.delay;
	// freqs[i][j] => str.freq;

	pans[i][j] @=> Pan2 pan;

	if (size == 1) 0 => pan.pan;
	else {
	  // set panning
	  j / ( (size-1) $ float) => float p;
	  2*p - 1 => p;
	  0.9 * p => p;
	  // offset slightly for second row
	  if (i == 0) 0.75 * p => p;
	  -1. * p => pan.pan;
	}

	str => pan => output;
      }
    }

    // link lattice
    for (int i; i < size; i++) {
      for (int j; j < size; j++) {
	strs[0][i] @=> KS row;
	strs[1][j] @=> KS col;

	row.delay() => dur mod_line_row;
	col.delay() => dur mod_line_col;

	j / (size $ float) => float prop_row;
	i / (size $ float) => float prop_col;

	prop_row * row.delay() + samp => dur prop_row_del;
	prop_col * col.delay() + samp => dur prop_col_del;

	// String.link(col, prop_col * mod_line_col+samp, row, prop_row * mod_line_row+samp, _offset);
	<<< i, j, prop_col_del, prop_row_del >>>;
	CrossNode.addCross(col, prop_col_del, row, prop_row_del, _offset);
      }
    }

    // deactivate letters
    for (int i; i < 2; i++) {
      for (int j; j < size; j++) {
	letters[i][j].deactivate();
      }
    }

    // set up waveform/string visuals
    for (int i; i < 2; i++) {
      for (int j; j < size; j++) {
	// 1 => i;
	// 2 => j;
	Waveform wvfrm(strs[i][j]) --> this;
	wvfrm @=> wvfrms[i][j];

	j $ float / size => float prop_j;
	1. / size * wvfrm.DISPLAY_WIDTH => float delta;
	1. / size => float delta_relative;

	0.1 => wvfrm.scaY;
	2 * delta_relative => wvfrm.scaY;
	0.6 => float sc => wvfrm.scaX;
	0.1 => wvfrm.waveform.width;

	letters[i][j] @=> TextBox letter;
	letter_keys[i][j] => letter.text;
	letter --> wvfrm;



	if (i == 0) {
	  wvfrm.rotZ(Math.PI / 2);
	  wvfrm.posX(sc * (-0.5 * wvfrm.DISPLAY_WIDTH + wvfrm.DISPLAY_WIDTH*prop_j + 0.5 * delta ));
	  // <<< "pos", wvfrm.pos() >>>;	  
	} else {
	  // wvfrm.posX(j);
	  // wvfrm.posX(-2 * i);
	  // wvfrm.posX(-300); 
	  
	  // wvfrm.posY(-2 + 2*prop_j);
	  wvfrm.posY(sc * (-0.5 * wvfrm.DISPLAY_WIDTH + wvfrm.DISPLAY_WIDTH*prop_j + 0.5 * delta ));
	}
	// wvfrm.waveform.posY(i * 8 + 0. * WAVEFORM_Y);

	// wvfrm.waveform.help();
	// <<< wvfrm.sca(), wvfrm.waveform.sca() >>>;

	0.25 => float scale;

	scale * 10 => letter.scaY;
	scale * 1./.6 => letter.scaX;

	if (i == 0) {
	  letter.rotZ(-1. * (Math.PI / 2));
	  scale * 10 => letter.scaX;
	  scale * 1./.6 => letter.scaY;
	  // -1 => letter.posZ;
	}
      }
    }    
  }

  fun init(int sz, dur delays[][], string lttrkeys[][]) {
    sz => size;

    new KS[2][size] @=> strs;
    new Pan2[2][size] @=> pans;
    new TextBox[2][size] @=> letters;
    new Waveform[2][size] @=> wvfrms;
    lttrkeys @=> letter_keys;


    // set up strings
    for (int i; i < 2; i++) {
      for (int j; j < size; j++) {
	//
	strs[i][j] @=> KS str;

	// this is the original
	// (1+i) * (1.5 * (j+1)) * 50::samp => str.delay;
	delays[i][j] => str.delay;

	pans[i][j] @=> Pan2 pan;

	if (size == 1) 0 => pan.pan;
	else {
	  // set panning
	  j / ( (size-1) $ float) => float p;
	  2*p - 1 => p;
	  0.9 * p => p;
	  // offset slightly for second row
	  if (i == 0) 0.75 * p => p;
	  -1. * p => pan.pan;
	}

	str => pan => output;
      }
    }

    // link lattice
    <<< "LINKING" >>>;
    1 => float pos;
    for (int i; i < size; i++) {
      -1 *=> pos;
      for (int j; j < size; j++) {
	strs[0][i] @=> KS row;
	strs[1][j] @=> KS col;

	row.delay() => dur mod_line_row;
	col.delay() => dur mod_line_col;

	j / (size $ float) => float prop_row;
	i / (size $ float) => float prop_col;

	CrossNode.addCross(col, prop_col * mod_line_col+samp, row, prop_row * mod_line_row+samp, _offset);

	-1 *=> pos;
      }
    }

    // connect lattice
    // for (int i; i < 2; i++) {
    //   for (int j; j < size; j++) {
    // 	strs[i][j].connect();
    //   }
    // }

    // deactivate letters
    for (int i; i < 2; i++) {
      for (int j; j < size; j++) {
	letters[i][j].deactivate();
      }
    }

    // set up waveform/string visuals
    for (int i; i < 2; i++) {
      for (int j; j < size; j++) {
	// 1 => i;
	// 2 => j;
	Waveform wvfrm(strs[i][j]) --> this;
	wvfrm @=> wvfrms[i][j];

	letters[i][j] @=> TextBox letter;
	letter_keys[i][j] => letter.text;
	letter --> wvfrm;

	if (i == 0) {
	  wvfrm.rotZ(Math.PI / 2);
	  wvfrm.posX(-1 + 2*j);
	} else {
	  // wvfrm.posX(j);
	  // wvfrm.posX(-2 * i);
	  // wvfrm.posX(-300);
	  wvfrm.posY(-2 + 2*j);
	}
	// wvfrm.waveform.posY(i * 8 + 0. * WAVEFORM_Y);
	0.1 => wvfrm.scaY;
	0.6 => wvfrm.scaX;
	0.1 => wvfrm.waveform.width;

	0.25 => float scale;

	scale * 10 => letter.scaY;
	scale * 1./.6 => letter.scaX;

	if (i == 0) {
	  letter.rotZ(-1. * (Math.PI / 2));
	  scale * 10 => letter.scaX;
	  scale * 1./.6 => letter.scaY;
	  // -1 => letter.posZ;
	}
      }
    }
  }

  fun flipLetters() {
    // flip letter positions of horizontal strings
    !_flip_letters => _flip_letters;
  }

  fun updateLetters() {
    for (int i; i < 2; i++) {
      for (int j; j < size; j++) {
	wvfrms[i][j].positions[-1] + @(0.25, 0) => letters[i][j].pos;

	if (i == 1 & _flip_letters) {
	  wvfrms[i][j].positions[0] + @(-0.25, 0) => letters[i][j].pos;
	}
      }
    }
  }

  fun static int posX(string p) {
    p.charAt2(0) => Std.atoi => int x;
    return x;
  }

  fun static int posY(string p) {
    p.charAt2(1) => Std.atoi => int y;
    return y;
  }

  fun void toggleOnstrings(string pos) {
    false => int contains;
    -1 => int idx;

    for (int i; i < onstrings.size(); i++) {
      if (onstrings[i] == pos) {
	true => contains;
	i => idx;
	break;
      }
    }

    posX(pos) => int i;
    posY(pos) => int j;

    if (contains) {
      onstrings.erase(idx);
      if (letters != null) letters[i][j].deactivate();
      // rboxes.deactivate(r-1);
    } else {
      onstrings << pos;
      if (letters != null) letters[i][j].activate();
      // rboxes.activate(r-1);
    }
  }

  fun atk() {
    attack.atk(this);
  }

  // TODO implement
  // fun offset(float off) {
  //   off => _offset;
  //   for (int i; i < 2; i++) {
  //     for (int j; j < size; j++) {
  // 	off => strs[i][j].offset;
  //     }
  //   }
  // }

  fun string queued(string s) {
    pop();

    s => _queued;
    // highlight the letterbox being queued up
    posX(s) => int i;
    posY(s) => int j;

    letters[i][j].queue();

    return s;
  }

  fun string unqueued() {
    if (_queued == "") return _queued;
    // highlight the letterbox being queued up
    posX(_queued) => int i;
    posY(_queued) => int j;
    "" => _queued;

    spork~ letters[i][j].unqueue();

    return "";
  }

  // pop off the queue element without any of the animation
  fun string pop() {
    if (_queued == "") return "";

    posX(_queued) => int i;
    posY(_queued) => int j;
    "" => _queued;

    letters[i][j].unqueueSilent();

    return "";
  }

  fun string queued() {
    return _queued;
  }
}

public class TextBox extends GGen {
  // GPlane _highlight --> GPlane _plane --> GText txt --> this;
  GPlane _queue1 --> GPlane _queue2 --> GPlane _plane -->
    GPlane _highlight --> GText txt --> this;

  Color.GRAY => vec3 plane_color;
  Color.YELLOW => vec3 highlight_color;

  Color.BLUE => _queue1.color;
  Color.BLACK => _queue2.color;

  0.9 => _plane.sca;
  1.3 => _queue1.sca;
  0.9 => _queue2.sca;
  highlight_color => _highlight.color;
  0.95 => _highlight.sca;
  0. => _highlight.alpha;

  0. => _queue1.alpha;
  0. => _queue2.alpha;

  fun @construct(string text) {
    text => txt.text;
  }

  fun string text(string text) {
    text => txt.text;
    return text;
  }

  fun string text() {
    return txt.text();
  }

  fun activate() {
    1. => _plane.alpha;
    Color.BLACK => txt.color;
  }

  fun deactivate() {
    0. => _plane.alpha;
    Color.WHITE => txt.color;
  }

  fun highlight() {
    1. => _highlight.alpha;
  }

  fun unhighlight() {
    0. => _highlight.alpha;
  }

  fun queue() {
    1. => _queue1.alpha;
    1. => _queue2.alpha;
  }

  // unqueue without animation
  fun unqueueSilent() {
    0. => _queue1.alpha;
    0. => _queue2.alpha;
    0.9 => _queue2.sca;
  }

  fun unqueue() {
    0.9::second => dur env;

    env + now => time later;

    (env / 15::ms) $ int => int steps;
    int counter;

    while (now < later) {
      @(0.01,0.01,0.01) + _queue2.sca() => _queue2.sca;

      (counter$float) / steps => float prop;

      1. - prop => _queue2.alpha;
      1. - prop => _queue1.alpha;
      // _queue2.alpha() - 0.1 =>
      // _queue1.alpha() - 0.1 => _queue1.alpha;

      counter++;
      15::ms => now;
    }

    0. => _queue1.alpha;
    0. => _queue2.alpha;
    0.9 => _queue2.sca;
  }
}

public class Attack {
  1 => float atk_gain;
  fun atk(Lattice l) {
    if (l.onstrings.size() == 0) return;

    // I'm using 220hz
    SinOsc s(330) => ADSR e(1::ms, 1::ms, 0.9, 1::second);
    atk_gain => s.gain;

    // Noise s => ADSR e(0.1::ms, 0.1::ms, 0.9, 0.1::second);

    // 0.1 => e.gain; // this changes the sound a lot - can def use this

    // Math.random2(0,1) => int i;
    // Math.random2(0,size-1) => int j;

    Math.random2(0, l.onstrings.size()-1) => int idx;

    l.onstrings[idx] => string pos;

    if (l.queued() != "") {
      l.queued() => pos;
      l.unqueued();
    }

    l.posX(pos) => int i;
    l.posY(pos) => int j;

    // jump around the gain a little
    Math.random2f(0.95, 1.05) * 2 => e.gain;
    // move the phase a bit, this gets a little more plucky so maybe make
    // it a variable
    // Math.random2f(0, 0.1) => s.phase;

    // 1 => i;
    // 2 => j;

    if (i == 1 && j == 2) {
      330 * 0.5 => s.freq;
    }    

    e => l.strs[i][j];

    l.wvfrms[i][j].highlight();
    e.keyOn(); 1::second => now; e.keyOff();
    l.wvfrms[i][j].unhighlight();

    // need to let the envelope keyoff before
    // it gets cleaned up. However, the glitch
    // actually adds some cool stuff so I'm leaving
    // it unhighlighted
    // second => now;
  }
}

public class Attack2 extends Attack {
  // todo - scale sine pitch based off of frequency ratios
  fun atk(Lattice l) {
    if (l.onstrings.size() == 0) return;

    // I'm using 220hz
    SinOsc s(330) => ADSR e(1::ms, 1::ms, 0.9, 1::second);

    atk_gain => s.gain;
    // Noise s => ADSR e(0.1::ms, 0.1::ms, 0.9, 0.1::second);

    // 0.1 => e.gain; // this changes the sound a lot - can def use this

    // Math.random2(0,1) => int i;
    // Math.random2(0,size-1) => int j;

    Math.random2(0, l.onstrings.size()-1) => int idx;
    l.onstrings[idx] => string pos;

    if (l.queued() != "") {
      l.queued() => pos;
      l.unqueued();
    }

    l.posX(pos) => int i;
    l.posY(pos) => int j;

    l.strs[0][0].delay() => dur base;
    l.strs[i][j].delay() => dur val;

    base / val => float ratio;

    // 330 * ratio * 0.8 => s.freq;

    // jump around the gain a little
    Math.random2f(0.95, 1.05) => e.gain;
    // move the phase a bit, this gets a little more plucky so maybe make
    // it a variable
    // Math.random2f(0, 0.1) => s.phase;

    // 1 => i;
    // 2 => j;


    e => l.strs[i][j];

    l.wvfrms[i][j].highlight();
    e.keyOn(); 1::second => now; e.keyOff();
    l.wvfrms[i][j].unhighlight();

    // need to let the envelope keyoff before
    // it gets cleaned up. However, the glitch
    // actually adds some cool stuff so I'm leaving
    // it unhighlighted
    // second => now;
  }
}