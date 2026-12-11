// karplus strong (semi-extended)

#include <iostream>

#include "chugin.h"

#include "KS.h"
#include "DelayA.cpp"
#include "BiQuad.cpp"
#include "OneZero.h"

using namespace std;



// ~~~~ KS DLL Declarations ~~~~
CK_DLL_CTOR(ks_ctor);
CK_DLL_CTOR(ks_ctor_freq);
CK_DLL_DTOR(ks_dtor);

CK_DLL_MFUN(ks_getBuffer);
CK_DLL_MFUN(ks_getBufferSize);

CK_DLL_MFUN(ks_setDelay);
CK_DLL_MFUN(ks_getDelay);

CK_DLL_MFUN(ks_setFreq);
CK_DLL_MFUN(ks_getFreq);

CK_DLL_MFUN(ks_getCrossNodeDur);
CK_DLL_MFUN(ks_getCrossNodeInt);
CK_DLL_MFUN(ks_getCrossNodeProp);
// this is a special offset reserved for chugin internal data
CK_DLL_TICK(ks_tick);

t_CKINT ks_data_offset = 0;

// ~~~~ Interference DLL Declarations ~~~~

CK_DLL_CTOR(interference_ctor);
CK_DLL_CTOR(interference_ctor_offset);
CK_DLL_DTOR(interference_dtor);

CK_DLL_MFUN(interference_setOffset);
CK_DLL_MFUN(interference_getOffset);

CK_DLL_TICKF(interference_tick);

// this is a special offset reserved for chugin internal data
t_CKINT interference_data_offset = 0;

// ~~~~~ CrossNode DLL Declarations ~~~~
CK_DLL_CTOR(crossnode_ctor);
CK_DLL_CTOR(crossnode_ctor_args);
CK_DLL_DTOR(crossnode_dtor);

CK_DLL_SFUN(crossnode_addCross);
CK_DLL_SFUN(crossnode_addCrossProp);

CK_DLL_MFUN(crossnode_disconnect);

CK_DLL_MFUN(crossnode_set_pos1);
CK_DLL_MFUN(crossnode_set_pos1_prop);
CK_DLL_MFUN(crossnode_get_pos1);

CK_DLL_MFUN(crossnode_set_pos2);
CK_DLL_MFUN(crossnode_set_pos2_prop);
CK_DLL_MFUN(crossnode_get_pos2);

CK_DLL_MFUN(crossnode_set_str1);
CK_DLL_MFUN(crossnode_get_str1);

CK_DLL_MFUN(crossnode_set_str2);
CK_DLL_MFUN(crossnode_get_str2);

CK_DLL_MFUN(crossnode_connect);

CK_DLL_MFUN(crossnode_set_offset);
CK_DLL_MFUN(crossnode_get_offset);

// this is a special offset reserved for chugin internal data
t_CKINT crossnode_data_offset = 0;


//-----------------------------------------------------------------------------
// CrossNode for calculating collisions
//-----------------------------------------------------------------------------
CrossNode::CrossNode() {
  m_evaluated = false;
};

CrossNode::CrossNode(Chuck_Object* self, CK_DL_API api) {
  m_evaluated = false;
};

CrossNode::CrossNode(Chuck_Object *s1, Chuck_Object *s2, KS *str1, KS *str2, int pos1, int pos2, t_CKFLOAT offset, Chuck_Object* self, CK_DL_API api) {
  if (str1->crossNodes.contains(pos1)) {
    cerr << "[KS] Crossing for string 1 at sample " << pos1
         << " already exists.\n";
    return;
  }

  if (str2->crossNodes.contains(pos2)) {
    cerr << "[KS] Crossing for string 2 at sample " << pos2
         << " already exists.\n";
    return;
  }

  m_api = api;
  m_self = self;
  m_s1_ck = s1;
  m_s2_ck = s2;
  m_pos1 = pos1;
  m_pos2 = pos2;

  m_s1 = str1;
  m_s2 = str2;

  m_offset = offset;
  m_evaluated = false;

  // cout << "add ref: " << m_s1_ck <<endl;
  // cout << "add ref: " << m_s2_ck <<endl;
  m_api->object->add_ref(m_s1_ck);
  m_api->object->add_ref(m_s2_ck);

  str1->addCrossNode(this, pos1);
  str2->addCrossNode(this, pos2);
}

CrossNode::~CrossNode() {
  disconnect();

  m_api->object->release(m_s1_ck);
  m_api->object->release(m_s2_ck);
}

void CrossNode::setStr1(Chuck_Object *s, KS *str) {
}

Chuck_Object *CrossNode::getStr1() {
  return m_s1_ck;
}

void CrossNode::setStr2(Chuck_Object *s, KS *str) {

}

Chuck_Object* CrossNode::getStr2() {
  return m_s2_ck;
}

Chuck_Object* CrossNode::getSelf() {
  return m_self;
}

void CrossNode::collision() {
  // collision() will be called exactly twice per tick. m_evaluated
  // ensures the collision detection logic only every run on the first
  // call
  if (m_evaluated) {
    m_evaluated = false;
  } else {
    // todo generalize this
    float carr_pos = m_s1->delayLine->getPos(m_pos1);
    float mod_pos = m_s2->delayLine->getPos(m_pos2);
    float mod_pos_offset = mod_pos + m_offset;

    t_CKFLOAT output1 = carr_pos;
    t_CKFLOAT output2 = mod_pos;

    if (m_offset >= 0 && mod_pos_offset < carr_pos) {
      // cout << "COLLISION\n";
      output1 = mod_pos_offset;
      output2 = carr_pos - m_offset;
    }
    if (m_offset < 0 && mod_pos_offset > carr_pos) {
      // cout << "COLLISION\n";
      output1 = mod_pos_offset;
      output2 = carr_pos - m_offset;
    }

    // cout << m_pos1 << ", " << output1 << endl;
    m_s1->delayLine->setPos(m_pos1, output1); // collision 1
    m_s2->delayLine->setPos(m_pos2, output2); // collision 2?? Not sure about this

    m_evaluated = true;
  }
}

int CrossNode::pos1() {
  return m_pos1;
}

// setter
int CrossNode::pos1(int pos) {
  if (pos < 0) {
    cerr << "[KS] pos (" << pos << ") is negative, setting to 0\n";
    m_pos1 = 0;
    return 0;
  }

  if (pos >= m_s1->getDelaySize()) {
    cerr << "[KS] pos (" << pos << ") is greater than the delay line length ("
	 << m_s1->getDelaySize() << "), setting to max position\n";

    m_pos1 = m_s1->getDelaySize()-1;
    return m_pos1;
  }

  m_pos1 = pos;

  return m_pos1;
}

int CrossNode::pos2() {
  return m_pos2;
}

int CrossNode::pos2(int pos) {
  if (pos < 0) {
    cerr << "[KS] pos (" << pos << ") is negative, setting to 0\n";
    m_pos2 = 0;
    return 0;
  }

  if (pos >= m_s1->getDelaySize()) {
    cerr << "[KS] pos (" << pos << ") is greater than the delay line length ("
	 << m_s1->getDelaySize() << "), setting to max position\n";

    m_pos2 = m_s1->getDelaySize()-1;
    return m_pos2;
  }

  m_pos2 = pos;

  return m_pos2;
}

KS* CrossNode::str1() {
  return m_s1;
}

KS* CrossNode::str2() {
  return m_s2;
}

void CrossNode::disconnect() {
  // erase cross from strings (if they exist)
  if (m_s1) {
    m_s1->disconnect(this);
    m_api->object->release(m_s1_ck);
  }
  if (m_s2) {
    m_s2->disconnect(this);
    m_api->object->release(m_s2_ck);
  }

  cout << "releasing\n";

  m_s1 = nullptr;
  m_s2 = nullptr;
  m_s1_ck = nullptr;
  m_s2_ck = nullptr;
}

//-----------------------------------------------------------------------------
// class definition for internal chugin data
// (NOTE this isn't strictly necessary, but is one example of a recommended approach)
//-----------------------------------------------------------------------------
// constructor
Interference::Interference() { m_offset = 0.75; }

// constructor
Interference::Interference(float offset) { m_offset = offset; }

Interference::Interference( Chuck_Object* mod )
{
  m_offset = 0.75;
  m_mod = mod;
}

Interference::Interference( Chuck_Object* mod, float offset )
{
  m_offset = offset;
  m_mod = mod;
}

// for chugins extending UGen
void Interference::tick( SAMPLE * in, SAMPLE * out, t_CKUINT nframes )
{
  // default: this passes whatever input is patched into chugin
  // return in;

  // if (m_mod == nullptr) {
  //   for (int i; i < nframes; i++) {
  //     out[2*i] = in[0];
  //   }
  //   return;
  // }

  for (int i; i < nframes; i++) {
    float carr_pos = in[0];
    float mod_pos_offset = in[1] + m_offset;

    // std::cout << in[0] << ", " << in[1] << ", " << mod_pos_offset << std::endl;

    if (m_offset >= 0 && mod_pos_offset < in[i]) {
      carr_pos = mod_pos_offset;
    }
    if (m_offset < 0 && mod_pos_offset > in[i]) {
      carr_pos = mod_pos_offset;
    }

    // need to send output to both channels because the mono mixdown signal
    // will average the two channels
    out[2 * i] = carr_pos;
    out[2 * i + 1] = carr_pos;
  }
}

// set offseteter example
t_CKFLOAT Interference::setOffset( t_CKFLOAT p )
{
  m_offset = p;
  return p;
}

// get parameter example
t_CKFLOAT Interference::getOffset() { return m_offset; }

Chuck_Object *Interference::setMod(Chuck_Object *mod) {
  m_mod = mod;
  return mod;
}

Chuck_Object* Interference::getMod() { return m_mod; }

KS::KS() {
}

//! Class constructor, taking the lowest desired playing frequency.
KS::KS(t_CKFLOAT lowestFrequency, t_CKFLOAT sr, CK_DL_API api) {
  m_api = api;
  srate = sr;
  length = (long)(srate / lowestFrequency + 1);

  delayLine = new DelayAKS(0.5 * (t_CKFLOAT)length, length);
  // combDelay = new DelayL( 0.2 * length, length);

  filter = new OneZero();
  // noise = new Noise();
  biQuad[0] = new Biquad();
  biQuad[1] = new Biquad();
  biQuad[2] = new Biquad();
  biQuad[3] = new Biquad();


  // pluckAmplitude = 0.3;
  // pickupPosition = (MY_FLOAT) 0.4;
  // lastFrequency = lowestFrequency * 2.0;
  // lastLength = length * 0.5;
  lastFrequency = lowestFrequency;
  lastLength = length;
  stretching = 0.9999;
  baseLoopGain = 0.995;
  loopGain = 0.999;
  // loopGain = 0.997503;

  m_frequency = lowestFrequency;

  filter->setZero(-1);

  clear();
}

//! Class destructor.
KS::~KS() {
  delete delayLine;
  delete filter;
  delete biQuad[0];
  delete biQuad[1];
  delete biQuad[2];
  delete biQuad[3];
}

//! Reset and clear all internal state.
void KS::clear() {
  delayLine->clear();
  filter->clear();
}

// Set instrument parameters for a particular frequency.
float KS::setFrequency(t_CKFLOAT frequency) {
  lastFrequency = frequency;
  if ( frequency <= 0.0 ) {
    std::cerr << "[chuck]: KS: setFrequency parameter is less than or equal to zero!" << std::endl;
    lastFrequency = 220.0;
  }

  lastLength = srate / lastFrequency;
  t_CKFLOAT delay = lastLength - 0.5;
  if (delay <= 0.0) delay = 0.3;
  else if (delay > length) delay = length;
  delayLine->setDelay( delay );

  loopGain = baseLoopGain + (frequency * (t_CKFLOAT) 0.000005);
  if (loopGain >= 1.0) loopGain = (t_CKFLOAT) 0.99999;

  setStretch(stretching);

  // combDelay->setDelay((t_CKFLOAT) 0.5 * pickupPosition * lastLength);

  // chuck
  m_frequency = lastFrequency;

  return frequency;
}

float KS::getFrequency() {
  return m_frequency;
}

void KS::setDelay(t_CKDUR delayLen) {
  double freq = srate / delayLen;
  setFrequency(freq);
}

// Set the stretch "factor" of the string (0.0 - 1.0).
void KS::setStretch(t_CKFLOAT stretch) {
  stretching = stretch;
  t_CKFLOAT coefficient;
  t_CKFLOAT freq = lastFrequency * 2.0;
  t_CKFLOAT dFreq = ( (0.5 * srate) - freq ) * 0.25;
  t_CKFLOAT temp = 0.5 + (stretch * 0.5);
  if (temp > 0.9999) temp = 0.9999;
  for (int i=0; i<4; i++)   {
    coefficient = temp * temp;
    biQuad[i]->setA2( coefficient );
    biQuad[i]->setB0( coefficient );
    biQuad[i]->setB2( 1.0 );

    coefficient = -2.0 * temp * cos(CK_TWO_PI * freq / srate);
    biQuad[i]->setA1( coefficient );
    biQuad[i]->setB1( coefficient );

    freq += dFreq;
  }

}

void KS::addCrossNode(CrossNode* cross, int pos) {
  if (crossNodes.contains(pos)) {
    cerr << "[KS] Crossing for string at sample " << pos
         << " already exists.\n";
    return;
  }

  // TODO add bounds checking
  crossNodes[pos] = cross;

  // increment reference in the chuck vm
  m_api->object->add_ref(cross->m_self);
}

CrossNode* KS::getCrossNode(int pos) {
  if (!crossNodes.contains(pos)) {
    cerr << "[KS] Crossing for string at sample " << pos
         << " does not exist.\n";
    return nullptr;
  }

  return crossNodes[pos];
}

// //! Set the pluck or "excitation" position along the string (0.0 - 1.0).
// void setPickupPosition(t_CKFLOAT position) {

// }

//! Set the base loop gain.
//
//   The actual loop gain is set according to the frequency.
//   Because of high-frequency loop filter roll-off, higher
//   frequency settings have greater loop gains.
//
void KS::setBaseLoopGain(t_CKFLOAT aGain) {
  baseLoopGain = aGain;
  loopGain = baseLoopGain + (lastFrequency * 0.000005);
  if ( loopGain > 0.99999 ) loopGain = (t_CKFLOAT) 0.99999;
}

long KS::getDelaySize() {
  return delayLine->getLength();
}

// Compute one output sample.
t_CKFLOAT KS::tick(t_CKFLOAT in) {
  for (const auto & [ pos, crossNode ] : crossNodes) {
    crossNode->collision();
  }

  t_CKFLOAT temp = delayLine->lastOut() * loopGain + in;
  // Calculate allpass stretching.
  for (int i=0; i<4; i++)
    temp = biQuad[i]->tick(temp);
  temp = filter->tick(temp);
  lastOutput = temp;

  delayLine->tick(temp);

  return lastOutput;
}

CrossNode* KS::addCross(KS *s1, KS *s2, Chuck_Object *sck1, Chuck_Object *sck2,
			t_CKDUR pos1, t_CKDUR pos2, t_CKFLOAT offset, Chuck_Object *cross, CK_DL_API api) {
  int pos1int = (int)pos1;
  int pos2int = (int)pos2;

  if (s1->crossNodes.contains(pos1int)) {
    cerr << "[KS] Crossing for string 1 at sample " << pos1
         << " already exists.\n";
    return nullptr;
  }

  if (s2->crossNodes.contains(pos2int)) {
    cerr << "[KS] Crossing for string 2 at sample " << pos2
         << " already exists.\n";
    return nullptr;
  }

  CrossNode *node = new CrossNode(sck1, sck2, s1, s2, pos1int, pos2int, offset, cross, api);

  return node;
}

bool KS::disconnect(CrossNode *cross) {
  // find the crossNode in the CrossNodes map and remove
  if (crossNodes.contains(cross->pos1()) && crossNodes[cross->pos1()] == cross) {
    crossNodes.erase(cross->pos1());
    m_api->object->release(cross->m_self);
  } else if (crossNodes.contains(cross->pos2()) && crossNodes[cross->pos2()] == cross) {
    crossNodes.erase(cross->pos2());
    m_api->object->release(cross->m_self);
  } else {
    cerr << "[KS] Unable to find CrossNode to disconnect\n";
    return false;
  }

  return true;
}


// info function: ChucK calls this when loading/probing the chugin
// NOTE: please customize these info fields below; they will be used for
// chugins loading, probing, and package management and documentation
//-----------------------------------------------------------------------------
CK_DLL_INFO( KS )
{
  // the version string of this chugin, e.g., "v1.2.1"
  QUERY->setinfo( QUERY, CHUGIN_INFO_CHUGIN_VERSION, "0.0.1" );
  // the author(s) of this chugin, e.g., "Alice Baker & Carl Donut"
  QUERY->setinfo( QUERY, CHUGIN_INFO_AUTHORS, "Nicholas Shaheed" );
  // text description of this chugin; what is it? what does it do? who is it for?
  QUERY->setinfo( QUERY, CHUGIN_INFO_DESCRIPTION, "Interfering string collisions" );
  // (optional) URL of the homepage for this chugin
  QUERY->setinfo( QUERY, CHUGIN_INFO_URL, "" );
  // (optional) contact email
  QUERY->setinfo(QUERY, CHUGIN_INFO_EMAIL, "nshaheed@ccrma.stanford.edu");


}

//-----------------------------------------------------------------------------
// query function: ChucK calls this when loading the chugin
// modify this function to define this chugin's API and language extensions
//-----------------------------------------------------------------------------
CK_DLL_QUERY(KS) {
  QUERY->begin_class( QUERY, "Interference", "UGen" );

  // register default constructor
  QUERY->add_ctor( QUERY, interference_ctor );
  // NOTE constructors can be overloaded like any other functions,
  // each overloaded constructor begins with `QUERY->add_ctor()`
  // followed by a sequence of `QUERY->add_arg()`

  // QUERY->add_ctor(QUERY, interference_ctor_mod);
  // QUERY->add_arg(QUERY, "UGen", "mod");

  QUERY->add_ctor(QUERY, interference_ctor_offset);
  QUERY->add_arg(QUERY, "float", "offset");

  // QUERY->add_ctor(QUERY, interference_ctor_mod_offset);
  // QUERY->add_arg(QUERY, "UGen", "mod");
  // QUERY->add_arg(QUERY, "float", "offset");

  // register the destructor (probably no need to change)
  QUERY->add_dtor(QUERY, interference_dtor);

  // for UGens only: add tick function
  // NOTE a non-UGen class should remove or comment out this next line
  // input chan 0 is carr, chan 1 is mod
  QUERY->add_ugen_funcf( QUERY, interference_tick, NULL, 2, 1 );
  // NOTE: if this is to be a UGen with more than 1 channel,
  // e.g., a multichannel UGen -- will need to use add_ugen_funcf()
  // and declare a tickf function using CK_DLL_TICKF

  // offset getter and setter
  QUERY->add_mfun( QUERY, interference_setOffset, "float", "offset" );
  QUERY->add_arg( QUERY, "float", "value" );

  QUERY->add_mfun(QUERY, interference_getOffset, "float", "offset");

  // mod getter and setter
  // QUERY->add_mfun(QUERY, interference_setMod, "UGen", "mod");
  // QUERY->add_arg(QUERY, "UGen", "mod");

  // QUERY->add_mfun(QUERY, interference_getMod, "UGen", "mod");

  // this reserves a variable in the ChucK internal class to store
  // referene to the c++ class we defined above
  interference_data_offset = QUERY->add_mvar( QUERY, "int", "@i_data", false );

  // ------------------------------------------------------------------------
  // end the class definition
  // IMPORTANT: this MUST be called to each class definition!
  // ------------------------------------------------------------------------
  QUERY->end_class( QUERY );

  // generally, don't change this...
  QUERY->setname( QUERY, "KS" );

  // ------------------------------------------------------------------------
  // begin class definition(s); will be compiled, verified,
  // and added to the chuck host type system for use
  // ------------------------------------------------------------------------
  // NOTE to create a non-UGen class, change the second argument
  // to extend a different ChucK class (e.g., "Object")
  // QUERY->begin_class( QUERY, "CrossNode", "Object" );
  // QUERY->end_class( QUERY );
  QUERY->begin_class( QUERY, "KS", "UGen" );
  QUERY->forward_declare(QUERY, "CrossNode");
  // register default constructor
  QUERY->add_ctor( QUERY, ks_ctor );
  // NOTE constructors can be overloaded like any other functions,
  // each overloaded constructor begins with `QUERY->add_ctor()`
  // followed by a sequence of `QUERY->add_arg()`

  QUERY->add_ctor(QUERY, ks_ctor_freq);
  QUERY->add_arg(QUERY, "float", "freq");

  QUERY->add_mfun(QUERY, ks_getCrossNodeDur, "CrossNode", "crossNode");
  QUERY->add_arg(QUERY, "dur", "pos");

  QUERY->add_mfun(QUERY, ks_getCrossNodeInt, "CrossNode", "crossNode");
  QUERY->add_arg(QUERY, "int", "pos");

  QUERY->add_mfun(QUERY, ks_getCrossNodeProp, "CrossNode", "crossNode");
  QUERY->add_arg(QUERY, "float", "proportion");

  QUERY->add_mfun(QUERY, ks_getCrossNodes, "CrossNode[]", "crossNodes");

  // QUERY->add_ctor(QUERY, ks_ctor_offset);
  // QUERY->add_arg(QUERY, "float", "offset");

  // QUERY->add_ctor(QUERY, ks_ctor_mod_offset);
  // QUERY->add_arg(QUERY, "UGen", "mod");
  // QUERY->add_arg(QUERY, "float", "offset");

  // register the destructor (probably no need to change)
  QUERY->add_dtor(QUERY, ks_dtor);

  // for UGens only: add tick function
  // NOTE a non-UGen class should remove or comment out this next line
  // input chan 0 is carr, chan 1 is mod
  QUERY->add_ugen_func( QUERY, ks_tick, NULL, 1, 1 );
  // NOTE: if this is to be a UGen with more than 1 channel,
  // e.g., a multichannel UGen -- will need to use add_ugen_funcf()
  // and declare a tickf function using CK_DLL_TICKF

  // // offset getter and setter
  QUERY->add_mfun(QUERY, ks_getBuffer, "void", "buffer");
  QUERY->add_arg(QUERY, "float[]", "bufArr");
  QUERY->doc_func(QUERY, "fill bufArr with the contents of the delay line "
                         "(must be the same size as the delay line)");

  QUERY->add_mfun(QUERY, ks_getBufferSize, "int", "bufferSize");
  QUERY->doc_func(QUERY, "Get size of delay line");

  QUERY->add_mfun(QUERY, ks_setDelay, "dur", "delay");
  QUERY->add_arg(QUERY, "dur", "delay");

  QUERY->add_mfun(QUERY, ks_getDelay, "dur", "delay");

  // freq getter and setter
  QUERY->add_mfun(QUERY, ks_setFreq, "float", "freq" );
  QUERY->add_arg(QUERY, "float", "freq" );

  QUERY->add_mfun(QUERY, ks_getFreq, "float", "freq");

  // QUERY->add_mfun(QUERY, ks_getCrossNodeInt, "CrossNode", "crossNode");
  // QUERY->add_arg(QUERY, "int", "pos");

  // QUERY->add_mfun(QUERY, ks_getOffset, "float", "offset");

  // mod getter and setter
  // QUERY->add_mfun(QUERY, ks_setMod, "UGen", "mod");
  // QUERY->add_arg(QUERY, "UGen", "mod");

  // QUERY->add_mfun(QUERY, ks_getMod, "UGen", "mod");

  // this reserves a variable in the ChucK internal class to store
  // referene to the c++ class we defined above
  ks_data_offset = QUERY->add_mvar(QUERY, "int", "@i_data", false);

  QUERY->end_class( QUERY );

  QUERY->begin_class( QUERY, "CrossNode", "Object" );

  // CrossNode Definition
  QUERY->add_ctor(QUERY, crossnode_ctor);
  QUERY->add_ctor(QUERY, crossnode_ctor_args);
  QUERY->add_arg(QUERY, "KS", "str1");
  QUERY->add_arg(QUERY, "KS", "str2");
  QUERY->add_arg(QUERY, "dur", "pos1");
  QUERY->add_arg(QUERY, "dur", "pos2");
  QUERY->add_arg(QUERY, "float", "offset");

  QUERY->add_dtor(QUERY, crossnode_dtor);

  QUERY->add_sfun(QUERY, crossnode_addCross, "CrossNode", "addCross");
  QUERY->add_arg(QUERY, "KS", "string1");
  QUERY->add_arg(QUERY, "dur", "pos1");
  QUERY->add_arg(QUERY, "KS", "string2");
  QUERY->add_arg(QUERY, "dur", "pos2");
  QUERY->add_arg(QUERY, "float", "offset");

  QUERY->add_sfun(QUERY, crossnode_addCrossProp, "CrossNode", "addCross");
  QUERY->add_arg(QUERY, "KS", "string1");
  QUERY->add_arg(QUERY, "float", "pos1");
  QUERY->add_arg(QUERY, "KS", "string2");
  QUERY->add_arg(QUERY, "float", "pos2");
  QUERY->add_arg(QUERY, "float", "offset");

  QUERY->add_mfun(QUERY, crossnode_disconnect, "void", "disconnect");
  QUERY->doc_func(QUERY, "Remove the coupling between the two strings in CrossNode");

  QUERY->add_mfun(QUERY, crossnode_connect, "void", "connect");
  QUERY->add_arg(QUERY, "KS", "str1");
  QUERY->add_arg(QUERY, "KS", "str2");
  QUERY->add_arg(QUERY, "dur", "pos1");
  QUERY->add_arg(QUERY, "dur", "pos2");
  QUERY->add_arg(QUERY, "float", "offset");
  QUERY->doc_func(QUERY, "Connect two KS strings at a specific position "
                         "with a specific offset between them");

  QUERY->add_mfun(QUERY, crossnode_set_pos1, "dur", "pos1");
  QUERY->add_arg(QUERY, "dur", "pos");
  QUERY->doc_func(QUERY, "Set position along KS string 1");

  QUERY->add_mfun(QUERY, crossnode_set_pos1_prop, "float", "pos1");
  QUERY->add_arg(QUERY, "float", "pos");
  QUERY->doc_func(QUERY, "Set proportional position along KS string 1 (0.0-1.0)");

  QUERY->add_mfun(QUERY, crossnode_get_pos1, "dur", "pos1");
  QUERY->doc_func(QUERY, "Get position along KS string 1");

  QUERY->add_mfun(QUERY, crossnode_set_pos2, "dur", "pos2");
  QUERY->add_arg(QUERY, "dur", "pos");
  QUERY->doc_func(QUERY, "Set position along KS string 2");

  QUERY->add_mfun(QUERY, crossnode_set_pos2_prop, "float", "pos2");
  QUERY->add_arg(QUERY, "float", "pos");
  QUERY->doc_func(QUERY, "Set proportional position along KS string 2 (0.0-1.0)");

  QUERY->add_mfun(QUERY, crossnode_get_pos2, "dur", "pos2");
  QUERY->doc_func(QUERY, "Get position along KS string 2");

  QUERY->add_mfun(QUERY, crossnode_set_str1, "KS", "str1");
  QUERY->add_arg(QUERY, "KS", "str");
  QUERY->add_arg(QUERY, "dur", "pos");
  QUERY->doc_func(QUERY, "Set first KS string in CrossNode");

  QUERY->add_mfun(QUERY, crossnode_get_str1, "KS", "str1");
  QUERY->doc_func(QUERY, "Get first KS string in CrossNode");


  QUERY->add_mfun(QUERY, crossnode_set_str2, "KS", "str2");
  QUERY->add_arg(QUERY, "KS", "str");
  QUERY->add_arg(QUERY, "dur", "pos");
  QUERY->doc_func(QUERY, "Set first KS string in CrossNode");

  QUERY->add_mfun(QUERY, crossnode_get_str2, "KS", "str2");
  QUERY->doc_func(QUERY, "Get first KS string in CrossNode");


  QUERY->add_mfun(QUERY, crossnode_set_offset, "float", "offset");
  QUERY->add_arg(QUERY, "float", "offset");
  QUERY->doc_func(QUERY, "Set offset of CrossNode");

  QUERY->add_mfun(QUERY, crossnode_get_offset, "float", "offset");
  QUERY->doc_func(QUERY, "Get offset of CrossNode");

  crossnode_data_offset = QUERY->add_mvar(QUERY, "int", "@i_data", false);
  // ------------------------------------------------------------------------
  // end the class definition
  // IMPORTANT: this MUST be called to each class definition!
  // ------------------------------------------------------------------------
  QUERY->end_class(QUERY);

  // wasn't that a breeze?
  return TRUE;
}

// implementation for the default constructor
CK_DLL_CTOR( ks_ctor )
{
  // get the offset where we'll store our internal c++ class pointer
  OBJ_MEMBER_INT( SELF, ks_data_offset ) = 0;

  // instantiate our internal c++ class representation
  // KS * i_obj = new KS( 220, API->vm->srate(VM));
  KS * i_obj = new KS( 220, API->vm->srate(VM), API);

  // store the pointer in the ChucK object member
  OBJ_MEMBER_INT( SELF, ks_data_offset ) = (t_CKINT)i_obj;
}

CK_DLL_CTOR(ks_ctor_freq) {
  // get the offset where we'll store our internal c++ class pointer
  OBJ_MEMBER_INT(SELF, ks_data_offset) = 0;

  t_CKFLOAT freq = GET_NEXT_FLOAT( ARGS );

  // instantiate our internal c++ class representation
  // KS * i_obj = new KS( 220, API->vm->srate(VM));
  KS * i_obj = new KS( freq, API->vm->srate(VM), API);

  // store the pointer in the ChucK object member
  OBJ_MEMBER_INT(SELF, ks_data_offset) = (t_CKINT)i_obj;
}


// implementation for the destructor
CK_DLL_DTOR( ks_dtor )
{
  // get our c++ class pointer
  KS * i_obj = (KS *)OBJ_MEMBER_INT( SELF, ks_data_offset );
  // clean up (this macro tests for NULL, deletes, and zeros out the variable)
  CK_SAFE_DELETE( i_obj );
  // set the data field to 0
  OBJ_MEMBER_INT( SELF, ks_data_offset ) = 0;
}


// implementation for tick function (relevant only for UGens)
CK_DLL_TICK( ks_tick )
{
  // cout << "tick\n";
  // get our c++ class pointer
  KS *i_obj = (KS *)OBJ_MEMBER_INT(SELF, ks_data_offset);

  // invoke our tick function; store in the magical out variable
  if (i_obj)
    *out = i_obj->tick(in);

  // yes
  return TRUE;
}

CK_DLL_SFUN(crossnode_addCross) {
  Chuck_Object *ck_string1 = (Chuck_Object *)GET_NEXT_OBJECT(ARGS);
  t_CKDUR pos1 = GET_NEXT_DUR(ARGS);
  Chuck_Object *ck_string2 = (Chuck_Object *)GET_NEXT_OBJECT(ARGS);
  t_CKDUR pos2 = GET_NEXT_DUR(ARGS);
  t_CKFLOAT offset = GET_NEXT_FLOAT(ARGS);

  KS *string1 = (KS *)OBJ_MEMBER_INT(ck_string1, ks_data_offset);
  KS *string2 = (KS *)OBJ_MEMBER_INT(ck_string2, ks_data_offset);

  // create crossnode object (to be populated);
  Chuck_DL_Api::Object cross = API->object->create(SHRED, API->type->lookup(VM, "CrossNode"), true);

  CrossNode* node = KS::addCross(string1, string2, ck_string1, ck_string2, (int)pos1, (int)pos2, offset, cross, API);

  // either attched the crossnode to the chuck object cross, or release cross
  if (node) {
    OBJ_MEMBER_INT(cross, crossnode_data_offset) = (t_CKINT)node;
    RETURN->v_object = cross;
  } else {
    API->object->release(cross);
  }
}

CK_DLL_SFUN(crossnode_addCrossProp) {
  Chuck_Object *ck_string1 = (Chuck_Object *)GET_NEXT_OBJECT(ARGS);
  t_CKFLOAT pos1 = GET_NEXT_DUR(ARGS);
  Chuck_Object *ck_string2 = (Chuck_Object *)GET_NEXT_OBJECT(ARGS);
  t_CKFLOAT pos2 = GET_NEXT_DUR(ARGS);
  t_CKFLOAT offset = GET_NEXT_FLOAT(ARGS);

  if (pos1 < 0 || pos1 > 1) {
    std::cerr << "[KS] pos1 should be between 0 and 1\n";
    return;
  }
  if (pos2 < 0 || pos2 > 1) {
    std::cerr << "[KS] pos2 should be between 0 and 1\n";
    return;
  }

  KS *string1 = (KS *)OBJ_MEMBER_INT(ck_string1, ks_data_offset);
  KS *string2 = (KS *)OBJ_MEMBER_INT(ck_string2, ks_data_offset);

  // create crossnode object (to be populated);
  Chuck_DL_Api::Object cross = API->object->create(SHRED, API->type->lookup(VM, "CrossNode"), true);

  CrossNode* node = KS::addCross(string1, string2, ck_string1, ck_string2, (int)(pos1 * string1->getDelaySize()), (int)(pos2*string2->getDelaySize()), offset, cross, API);

  // either attched the crossnode to the chuck object cross, or release cross
  if (node) {
    OBJ_MEMBER_INT(cross, crossnode_data_offset) = (t_CKINT)node;
    RETURN->v_object = cross;
  } else {
    API->object->release(cross);
  }
}

CK_DLL_MFUN(ks_getBuffer) {
  KS *ks = (KS *)OBJ_MEMBER_INT(SELF, ks_data_offset);

  Chuck_ArrayFloat *buf = (Chuck_ArrayFloat *)GET_NEXT_OBJECT(ARGS);
  // bool result = KS->popBuf(*buf);

  // // todo error handle

  // bounds checking
  long buf_size = API->object->array_float_size(buf);

  for (int i; i < ks->getDelaySize(); i++) {
    t_CKFLOAT val = ks->delayLine->getPos(i);
    if (i < buf_size) {
      API->object->array_float_set_idx(buf, i, val);
    } else {
      API->object->array_float_push_back(buf, val);
    }
  }
}

CK_DLL_MFUN(ks_getBufferSize) {
  KS *ks = (KS *)OBJ_MEMBER_INT(SELF, ks_data_offset);

  t_CKINT size = ks->getDelaySize();
  RETURN->v_int = size;
}

CK_DLL_MFUN(ks_setDelay) {
  KS *ks = (KS *)OBJ_MEMBER_INT(SELF, ks_data_offset);

  t_CKDUR durlay = GET_NEXT_DUR(ARGS);

  ks->setDelay(durlay);

  RETURN->v_dur = durlay;
}

CK_DLL_MFUN(ks_getDelay) {
  KS *ks = (KS *)OBJ_MEMBER_INT(SELF, ks_data_offset);

  t_CKDUR durlay = ks->getDelaySize();

  RETURN->v_dur = durlay;
}



// example implementation for setter
CK_DLL_MFUN( ks_setFreq )
{
  // get our c++ class pointer
  KS * i_obj = (KS *)OBJ_MEMBER_INT( SELF, ks_data_offset );

  // get next argument
  // NOTE argument type must match what is specified above in CK_DLL_QUERY
  // NOTE this advances the ARGS pointer, so save in variable for re-use
  t_CKFLOAT arg1 = GET_NEXT_FLOAT( ARGS );

  // call setOffset() and set the return value
  RETURN->v_float = i_obj->setFrequency( arg1 );
}


// example implementation for getter
CK_DLL_MFUN(ks_getFreq)
{
  // get our c++ class pointer
  KS * i_obj = (KS *)OBJ_MEMBER_INT( SELF, ks_data_offset );

  // call getOffset() and set the return value
  RETURN->v_float = i_obj->getFrequency();
}

CK_DLL_MFUN(ks_getCrossNodeDur) {
  KS * i_obj = (KS *)OBJ_MEMBER_INT( SELF, ks_data_offset );

  t_CKDUR pos = GET_NEXT_DUR( ARGS );

  CrossNode* node = i_obj->getCrossNode((int)pos);

  if (node)
    RETURN->v_object = node->getSelf();
}

CK_DLL_MFUN(ks_getCrossNodeInt) {
  KS * i_obj = (KS *)OBJ_MEMBER_INT( SELF, ks_data_offset );

  t_CKINT pos = GET_NEXT_INT( ARGS );

  CrossNode* node = i_obj->getCrossNode(pos);

  if (node)
    RETURN->v_object = node->getSelf();
}



CK_DLL_MFUN(ks_getCrossNodeProp) {
  KS * i_obj = (KS *)OBJ_MEMBER_INT( SELF, ks_data_offset );

  t_CKFLOAT pos = GET_NEXT_FLOAT( ARGS );

  if (pos < 0 || pos > 1.0) {
    std::cerr << "[KS] proportional positions should be between 0 and 1\n";
    return;
  }

  int pos_int = pos * i_obj->getDelaySize();

  CrossNode* node = i_obj->getCrossNode(pos_int);

  if (node)
    RETURN->v_object = node->getSelf();
}



CK_DLL_MFUN(ks_getCrossNodes) {
  KS * str = (KS *)OBJ_MEMBER_INT( SELF, ks_data_offset );

  // get crossnodes attached to str and sort them
  std::vector<int> keys;
  keys.reserve(str->crossNodes.size());

  for(auto kv : str->crossNodes) {
    keys.push_back(kv.first);
  }

  // sort keys before extracting values
  std::sort(keys.begin(), keys.end());

  // push to chuck array
  Chuck_DL_Api::Object nodes = API->object->create(SHRED, API->type->lookup(VM, "CrossNode[]"), false);
  Chuck_ArrayInt* nodes_arr = (Chuck_ArrayInt*)nodes;

  for(auto key: keys) {
    API->object->array_int_push_back(nodes_arr, (t_CKINT)str->getCrossNode(key)->getSelf());
  }

  RETURN->v_object = (Chuck_Object*) nodes_arr;
}


// example implementation for setter
// CK_DLL_MFUN( ks_setOffset )
// {
//   // get our c++ class pointer
//   KS* i_obj = (KS *)OBJ_MEMBER_INT( SELF, ks_data_offset );

//   // get next argument
//   // NOTE argument type must match what is specified above in CK_DLL_QUERY
//   // NOTE this advances the ARGS pointer, so save in variable for re-use
//   t_CKFLOAT arg1 = GET_NEXT_FLOAT( ARGS );

//   // call setOffset() and set the return value
//   RETURN->v_float = i_obj->setOffset( arg1 );
// }


// // example implementation for getter
// CK_DLL_MFUN(ks_getOffset)
// {
//   // get our c++ class pointer
//   KS * i_obj = (KS *)OBJ_MEMBER_INT( SELF, ks_data_offset );

//   // call getOffset() and set the return value
//   RETURN->v_float = i_obj->getOffset();
// }


// implementation for the default constructor
CK_DLL_CTOR( interference_ctor )
{
  // get the offset where we'll store our internal c++ class pointer
  OBJ_MEMBER_INT( SELF, interference_data_offset ) = 0;

  // instantiate our internal c++ class representation
  Interference * i_obj = new Interference( );

  // store the pointer in the ChucK object member
  OBJ_MEMBER_INT( SELF, interference_data_offset ) = (t_CKINT)i_obj;
}

CK_DLL_CTOR( interference_ctor_offset )
{
  // get the offset where we'll store our internal c++ class pointer
  OBJ_MEMBER_INT(SELF, interference_data_offset) = 0;

  t_CKFLOAT offset = GET_NEXT_FLOAT( ARGS );

  // instantiate our internal c++ class representation
  Interference *i_obj = new Interference(offset);

  // store the pointer in the ChucK object member
  OBJ_MEMBER_INT( SELF, interference_data_offset ) = (t_CKINT)i_obj;
}


// implementation for the destructor
CK_DLL_DTOR( interference_dtor )
{
  // get our c++ class pointer
  Interference * i_obj = (Interference *)OBJ_MEMBER_INT( SELF, interference_data_offset );
  // clean up (this macro tests for NULL, deletes, and zeros out the variable)
  CK_SAFE_DELETE( i_obj );
  // set the data field to 0
  OBJ_MEMBER_INT( SELF, interference_data_offset ) = 0;
}


// implementation for tick function (relevant only for UGens)
CK_DLL_TICKF( interference_tick )
{
  // get our c++ class pointer
  Interference * i_obj = (Interference *)OBJ_MEMBER_INT(SELF, interference_data_offset);

  // invoke our tick function; store in the magical out variable
  if (i_obj)
    i_obj->tick(in, out, nframes);

  // yes
  return TRUE;
}


// example implementation for setter
CK_DLL_MFUN( interference_setOffset )
{
  // get our c++ class pointer
  Interference * i_obj = (Interference *)OBJ_MEMBER_INT( SELF, interference_data_offset );

  // get next argument
  // NOTE argument type must match what is specified above in CK_DLL_QUERY
  // NOTE this advances the ARGS pointer, so save in variable for re-use
  t_CKFLOAT arg1 = GET_NEXT_FLOAT( ARGS );

  // call setOffset() and set the return value
  RETURN->v_float = i_obj->setOffset( arg1 );
}


// example implementation for getter
CK_DLL_MFUN(interference_getOffset)
{
  // get our c++ class pointer
  Interference * i_obj = (Interference *)OBJ_MEMBER_INT( SELF, interference_data_offset );

  // call getOffset() and set the return value
  RETURN->v_float = i_obj->getOffset();
}




CK_DLL_CTOR(crossnode_ctor) {
   // get the offset where we'll store our internal c++ class pointer
  OBJ_MEMBER_INT( SELF, crossnode_data_offset ) = 0;

  // instantiate our internal c++ class representation
  // KS * i_obj = new KS( 220, API->vm->srate(VM));
  CrossNode * i_obj = new CrossNode(SELF, API);

  // store the pointer in the ChucK object member
  OBJ_MEMBER_INT( SELF, crossnode_data_offset ) = (t_CKINT)i_obj;
}




CK_DLL_CTOR(crossnode_ctor_args) {
  OBJ_MEMBER_INT( SELF, crossnode_data_offset ) = 0;

  // get arguments
  Chuck_Object *string1_ck = (Chuck_Object*) GET_NEXT_OBJECT( ARGS );
  KS *string1 = (KS *)OBJ_MEMBER_INT(string1_ck, ks_data_offset);

  Chuck_Object *string2_ck = (Chuck_Object*) GET_NEXT_OBJECT( ARGS );
  KS *string2 = (KS *)OBJ_MEMBER_INT(string2_ck, ks_data_offset);

  t_CKDUR pos1 = GET_NEXT_DUR( ARGS );
  t_CKDUR pos2 = GET_NEXT_DUR( ARGS );

  t_CKFLOAT offset = GET_NEXT_FLOAT( ARGS );

  CrossNode * i_obj = new CrossNode(string1_ck, string2_ck, string1, string2, (int)pos1, (int)pos2, offset, SELF, API);

  OBJ_MEMBER_INT( SELF, crossnode_data_offset ) = (t_CKINT)i_obj;
}



CK_DLL_DTOR(crossnode_dtor) {
  // get our c++ class pointer
  CrossNode * i_obj = (CrossNode *)OBJ_MEMBER_INT( SELF, crossnode_data_offset );
  // clean up (this macro tests for NULL, deletes, and zeros out the variable)
  CK_SAFE_DELETE( i_obj );
  // set the data field to 0
  OBJ_MEMBER_INT( SELF, crossnode_data_offset ) = 0;
}

CK_DLL_MFUN(crossnode_disconnect) {
  CrossNode *i_obj = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);

  i_obj->disconnect();
}

CK_DLL_MFUN(crossnode_set_pos1) {
  CrossNode *i_obj = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);

  t_CKDUR pos = GET_NEXT_DUR( ARGS );

  RETURN->v_dur = i_obj->pos1((int)pos);
}


CK_DLL_MFUN(crossnode_set_pos1_prop) {
  CrossNode *node = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);

  t_CKFLOAT pos = GET_NEXT_DUR( ARGS );

  if (pos < 0 || pos > 1) {
    std::cerr << "[KS] pos1 should be between 0 and 1\n";
    return;
  }

  int pos_samp = (int)(pos*node->str1()->getDelaySize());
  node->pos1(pos_samp);

  RETURN->v_float = pos;
}


CK_DLL_MFUN(crossnode_get_pos1) {
  std::cout << "get pos 1 \n";
  CrossNode *i_obj = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);

  std::cout << "get pos 1 getter\n";
  RETURN->v_dur = i_obj->pos1();
}

CK_DLL_MFUN(crossnode_set_pos2) {
  CrossNode *i_obj = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);

  t_CKDUR pos = GET_NEXT_DUR( ARGS );

  RETURN->v_dur = i_obj->pos2((int)pos);
}



CK_DLL_MFUN(crossnode_set_pos2_prop) {
  CrossNode *node = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);

  t_CKFLOAT pos = GET_NEXT_DUR( ARGS );

  if (pos < 0 || pos > 1) {
    std::cerr << "[KS] pos1 should be between 0 and 1\n";
    return;
  }

  int pos_samp = (int)(pos*node->str2()->getDelaySize());
  node->pos2(pos_samp);

  RETURN->v_float = pos;
}


CK_DLL_MFUN(crossnode_get_pos2) {
  CrossNode *i_obj = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);

  RETURN->v_dur = i_obj->pos2();
}

CK_DLL_MFUN(crossnode_set_str1) {
  // CrossNode *i_obj = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);

  // t_CKFLOAT arg1 = GET_NEXT_FLOAT(ARGS);
  // i_obj->m_offset = arg1;

  // RETURN->v_float = arg1;
}
CK_DLL_MFUN(crossnode_get_str1) {
  CrossNode *i_obj = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);
  RETURN->v_object = i_obj->getStr1();
}

CK_DLL_MFUN(crossnode_set_str2) { }
CK_DLL_MFUN(crossnode_get_str2) {
  CrossNode *i_obj = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);
  RETURN->v_object = i_obj->getStr2();
}

CK_DLL_MFUN(crossnode_connect) { }

CK_DLL_MFUN(crossnode_set_offset) {
  CrossNode *i_obj = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);

  t_CKFLOAT arg1 = GET_NEXT_FLOAT(ARGS);
  i_obj->m_offset = arg1;

  RETURN->v_float = arg1;
}
CK_DLL_MFUN(crossnode_get_offset) {
  CrossNode *i_obj = (CrossNode *)OBJ_MEMBER_INT(SELF, crossnode_data_offset);

  RETURN->v_float = i_obj->m_offset;
}
