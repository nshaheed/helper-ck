// karplus strong (semi-extended)

#include <iostream>

#include "chugin.h"
#include "DelayA.cpp"
#include "BiQuad.cpp"
#include "OneZero.h"

using namespace std;

CK_DLL_CTOR(ks_ctor);
// CK_DLL_CTOR(ks_ctor_mod);
// CK_DLL_CTOR(ks_ctor_offset);
// CK_DLL_CTOR(ks_ctor_mod_offset);
// declaration of chugin desctructor
CK_DLL_DTOR(ks_dtor);

// example of getter/setter
// CK_DLL_MFUN(ks_setOffset);
// CK_DLL_MFUN(ks_getOffset);

// CK_DLL_MFUN(ks_setMod);
// CK_DLL_MFUN(ks_getMod);

// for chugins extending UGen, this is mono synthesis function for 1 sample
CK_DLL_TICK(ks_tick);

// this is a special offset reserved for chugin internal data
t_CKINT ks_data_offset = 0;

// declaration of chugin constructor
CK_DLL_CTOR(interference_ctor);
CK_DLL_CTOR(interference_ctor_offset);

// declaration of chugin desctructor
CK_DLL_DTOR(interference_dtor);

// example of getter/setter
CK_DLL_MFUN(interference_setOffset);
CK_DLL_MFUN(interference_getOffset);

// for chugins extending UGen, this is mono synthesis function for 1 sample
CK_DLL_TICKF(interference_tick);

// this is a special offset reserved for chugin internal data
t_CKINT interference_data_offset = 0;

//-----------------------------------------------------------------------------
// class definition for internal chugin data
// (NOTE this isn't strictly necessary, but is one example of a recommended approach)
//-----------------------------------------------------------------------------
class Interference
{
public:
  // constructor
  Interference() { m_offset = 0.75; }

  // constructor
  Interference(float offset) { m_offset = offset; }

  Interference( Chuck_Object* mod )
  {
    m_offset = 0.75;
    m_mod = mod;
  }

  Interference( Chuck_Object* mod, float offset )
  {
    m_offset = offset;
    m_mod = mod;
  }

  // for chugins extending UGen
  void tick( SAMPLE * in, SAMPLE * out, t_CKUINT nframes )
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
  t_CKFLOAT setOffset( t_CKFLOAT p )
  {
    m_offset = p;
    return p;
  }

  // get parameter example
  t_CKFLOAT getOffset() { return m_offset; }

  Chuck_Object *setMod(Chuck_Object *mod) {
    m_mod = mod;
    return mod;
  }
  
  Chuck_Object* getMod() { return m_mod; }
  
    
private:
  // instance data
  t_CKFLOAT m_offset;
  Chuck_Object* m_mod; // modulator
};


class KS
{
public:
  //! Class constructor, taking the lowest desired playing frequency.
  KS(t_CKFLOAT lowestFrequency, t_CKFLOAT srate) {
    srate = srate;
    length = (long) (srate / lowestFrequency + 1);
    delayLine = new DelayAKS(0.5 * length, length);
    // combDelay = new DelayL( 0.2 * length, length);

    filter = new OneZero();
    // noise = new Noise();
    biQuad[0] = new Biquad();
    biQuad[1] = new Biquad();
    biQuad[2] = new Biquad();
    biQuad[3] = new Biquad();

    // pluckAmplitude = 0.3;
    // pickupPosition = (MY_FLOAT) 0.4;
    lastFrequency = lowestFrequency * 2.0;
    lastLength = length * 0.5;
    stretching = 0.9999;
    baseLoopGain = 0.995;
    loopGain = 0.999;

    clear();
  }

  //! Class destructor.
  ~KS() {
    delete delayLine;
    delete filter;
    delete biQuad[0];
    delete biQuad[1];
    delete biQuad[2];
    delete biQuad[3];
  }

  //! Reset and clear all internal state.
  void clear() {
    delayLine->clear();
    filter->clear();
  }
  
  //! Set instrument parameters for a particular frequency.
  void setFrequency(t_CKFLOAT frequency) {
    lastFrequency = frequency;
    if ( frequency <= 0.0 ) {
      std::cerr << "[chuck](via STK): StifKarp: setFrequency parameter is less than or equal to zero!" << std::endl;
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
  
  }

  //! Set the stretch "factor" of the string (0.0 - 1.0).
  void setStretch(t_CKFLOAT stretch) {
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

  // //! Set the pluck or "excitation" position along the string (0.0 - 1.0).
  // void setPickupPosition(t_CKFLOAT position) {
    
  // }

  //! Set the base loop gain.
  // 
  //   The actual loop gain is set according to the frequency.
  //   Because of high-frequency loop filter roll-off, higher
  //   frequency settings have greater loop gains.
  // 
  void setBaseLoopGain(t_CKFLOAT aGain) {
    baseLoopGain = aGain;
    loopGain = baseLoopGain + (lastFrequency * 0.000005);
    if ( loopGain > 0.99999 ) loopGain = (t_CKFLOAT) 0.99999;
  }

  // //! Pluck the string with the given amplitude using the current frequency.
  // void pluck(t_CKFLOAT amplitude);

  // //! Start a note with the given frequency and amplitude.
  // void noteOn(t_CKFLOAT frequency, t_CKFLOAT amplitude);

  // //! Stop a note with the given amplitude (speed of decay).
  // void noteOff(t_CKFLOAT amplitude);

  // Compute one output sample.
  t_CKFLOAT tick(t_CKFLOAT in) {
    t_CKFLOAT temp = delayLine->lastOut() * loopGain;
    // cout << "lastout " << delayLine->lastOut() << "\n";
    // Calculate allpass stretching.
    for (int i=0; i<4; i++)
      temp = biQuad[i]->tick(temp);

    // Moving average filter.
    temp = filter->tick(temp);

    lastOutput = delayLine->tick(temp + in);
    cout << in << ", " << lastOutput << "\n";
    // lastOutput = lastOutput - combDelay->tick(lastOutput);
    return lastOutput;
  }


public: // SWAP formerly protected
  // chuck
  t_CKFLOAT m_sustain;

  DelayAKS *delayLine; // the full delay line of the string
  // DelayL *combDelay; // pick position
  OneZero *filter;
  // Noise *noise; // pluck
  Biquad *biQuad[4]; // allpass filters for tunign?
  long length;
  t_CKFLOAT loopGain;
  t_CKFLOAT baseLoopGain;
  t_CKFLOAT lastFrequency;
  t_CKFLOAT lastLength;
  t_CKFLOAT stretching;
  t_CKFLOAT srate;

  t_CKFLOAT m_frequency;
  t_CKFLOAT lastOutput;

  // t_CKFLOAT pluckAmplitude;
  // t_CKFLOAT pickupPosition;

};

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
CK_DLL_QUERY( KS )
{
  // generally, don't change this...
  QUERY->setname( QUERY, "KS" );

  // ------------------------------------------------------------------------
  // begin class definition(s); will be compiled, verified,
  // and added to the chuck host type system for use
  // ------------------------------------------------------------------------
  // NOTE to create a non-UGen class, change the second argument
  // to extend a different ChucK class (e.g., "Object")
  QUERY->begin_class( QUERY, "KS", "UGen" );

  // register default constructor
  QUERY->add_ctor( QUERY, ks_ctor );
  // NOTE constructors can be overloaded like any other functions,
  // each overloaded constructor begins with `QUERY->add_ctor()`
  // followed by a sequence of `QUERY->add_arg()`

  // QUERY->add_ctor(QUERY, ks_ctor_mod);
  // QUERY->add_arg(QUERY, "UGen", "mod");
  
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
  QUERY->add_ugen_func( QUERY, ks_tick, NULL, 2, 1 );
  // NOTE: if this is to be a UGen with more than 1 channel,
  // e.g., a multichannel UGen -- will need to use add_ugen_funcf()
  // and declare a tickf function using CK_DLL_TICKF

  // // offset getter and setter
  // QUERY->add_mfun( QUERY, ks_setOffset, "float", "offset" );
  // QUERY->add_arg( QUERY, "float", "value" );

  // QUERY->add_mfun(QUERY, ks_getOffset, "float", "offset");

  // mod getter and setter
  // QUERY->add_mfun(QUERY, ks_setMod, "UGen", "mod");
  // QUERY->add_arg(QUERY, "UGen", "mod");

  // QUERY->add_mfun(QUERY, ks_getMod, "UGen", "mod");
    
  // this reserves a variable in the ChucK internal class to store 
  // referene to the c++ class we defined above
  ks_data_offset = QUERY->add_mvar( QUERY, "int", "@i_data", false );

  // ------------------------------------------------------------------------
  // end the class definition
  // IMPORTANT: this MUST be called to each class definition!
  // ------------------------------------------------------------------------
  QUERY->end_class(QUERY);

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

  // wasn't that a breeze?
  return TRUE;
}

// implementation for the default constructor
CK_DLL_CTOR( ks_ctor )
{
  cout << "ctor\n";
  // get the offset where we'll store our internal c++ class pointer
  OBJ_MEMBER_INT( SELF, ks_data_offset ) = 0;
    
  // instantiate our internal c++ class representation
  KS * i_obj = new KS( 220, API->vm->srate(VM));
  // KS * i_obj = new KS( 44100, API->vm->srate(VM));
    
  // store the pointer in the ChucK object member
  OBJ_MEMBER_INT( SELF, ks_data_offset ) = (t_CKINT)i_obj;
}

// CK_DLL_CTOR( ks_ctor_offset )
// {
//   // get the offset where we'll store our internal c++ class pointer
//   OBJ_MEMBER_INT(SELF, ks_data_offset) = 0;

//   t_CKFLOAT offset = GET_NEXT_FLOAT( ARGS );
    
//   // instantiate our internal c++ class representation
//   KS *i_obj = new KS(offset);
    
//   // store the pointer in the ChucK object member
//   OBJ_MEMBER_INT( SELF, ks_data_offset ) = (t_CKINT)i_obj;
// }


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
  KS * i_obj = (KS *)OBJ_MEMBER_INT(SELF, ks_data_offset);
 
  // invoke our tick function; store in the magical out variable
  if (i_obj)
    *out = i_obj->tick(in);

  // yes
  return TRUE;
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


// CK_DLL_MFUN( interference_setMod )
// {
//   // get our c++ class pointer
//   Interference * i_obj = (Interference *)OBJ_MEMBER_INT( SELF, interference_data_offset );

//   // get next argument
//   // NOTE argument type must match what is specified above in CK_DLL_QUERY
//   // NOTE this advances the ARGS pointer, so save in variable for re-use
//   Chuck_Object * mod = (Chuck_Object *)GET_NEXT_OBJECT(ARGS);
    
//   // call setOffset() and set the return value
//   RETURN->v_float = i_obj->setOffset( arg1 );
// }


// CK_DLL_MFUN(interference_getMod)
// {
//   // get our c++ class pointer
//   Interference * i_obj = (Interference *)OBJ_MEMBER_INT( SELF, interference_data_offset );

//   // call getOffset() and set the return value
//   RETURN->v_float = i_obj->getOffset();
// }
