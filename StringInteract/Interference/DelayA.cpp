#ifndef DELAYA
#define DELAYA

#include <iostream>
#include "chugin.h"

class DelayAKS
{
 public:

  // Default constructor creates a delay-line with maximum length of 4095 samples and zero delay.
  DelayAKS() {
    this->setDelay( 0.5 );
    apInput = 0.0;
    doNextOut = true;
  }

  // Overloaded constructor which specifies the current and maximum delay-line lengths.
  DelayAKS(t_CKFLOAT theDelay, long maxDelay) {
    // Writing before reading allows delays from 0 to length-1.
    length = maxDelay+1;

    // delete [] inputs;
    inputs = new t_CKFLOAT[length];
    outputs = new t_CKFLOAT[1];
    this->clear();

    // std::cout << "lingth " << length << "\n";

    inPoint = 0;
    this->setDelay(theDelay);
    apInput = 0.0;
    doNextOut = true;
  }

  //! Class destructor.
  ~DelayAKS() {
    delete [] b;
    delete [] a;
    delete [] inputs;
    delete [] outputs;
  }

  // void DelayAKS::setCoefficients(float a0, float a1, float a2, float b0, float b1, float b2  ) {

  // }

  //! Clears the internal state of the delay line.
   void clear() {
    long i;
    for (i=0;i<length;i++) inputs[i] = 0.0;
    outputs[0] = 0.0;
    apInput = 0.0;
  }

  //! Set the delay-line length
  /*!
    The valid range for \e theDelay is from 0.5 to the maximum delay-line length.
  */
  void setDelay(t_CKFLOAT theDelay) {
    // std::cout << "the delay " << theDelay << " length " << length << "\n";
    if (theDelay > length-1) { // The value is too big.
      std::cerr << "[chuck]: Delay: setDelay(" << theDelay << ") too big!" << std::endl;
      // Force delay to maxLength.
      outPoint = inPoint + 1;
      delay = length - 1;
    }
    else if (theDelay < 0 ) {
      std::cerr << "[chuck]: Delay: setDelay(" << theDelay << ") less than zero!" << std::endl;
      outPoint = inPoint;
      delay = 0;
    }
    else {
      outPoint = inPoint - (long) theDelay;  // read chases write
      delay = theDelay;
    }

    while (outPoint < 0) outPoint += length;  // modulo maximum length
  }

  t_CKFLOAT lastOut(void) const { return outputs[0]; }

  t_CKFLOAT getPos(int pos) {
    // the head of the delay line is advancing forward, so to
    // get a point behind the delay line you need to subtract (in a modulo fashion)
    int idx = (inPoint - pos) % length;
    if (idx < 0) idx = length + idx;

    t_CKFLOAT val = inputs[idx];

    return val;
  }


  t_CKFLOAT setPos(int pos, t_CKFLOAT val) {
    int idx = (inPoint - pos) % length;
    if (idx < 0)
      idx = length + idx;

    inputs[idx] = val;

    return val;
  }

  void set(t_CKFLOAT theDelay, long max) {
    // Writing before reading allows delays from 0 to length-1.
    // If we want to allow a delay of maxDelay, we need a
    // delay-line of length = maxDelay+1.
    length = max+1;

    // We need to delete the previously allocated inputs.
    if( inputs ) delete [] inputs;
    inputs = new t_CKFLOAT[length];
    this->clear();

    inPoint = 0;
    this->setDelay(theDelay);
    apInput = 0.0;
    doNextOut = true;
  }

  //! Return the value which will be output by the next call to tick().
  /*!
    This method is valid only for delay settings greater than zero!
  */
  t_CKFLOAT nextOut(void) {
    if ( doNextOut ) {
      // Do allpass interpolation delay.
      nextOutput = -coeff * outputs[0];
      nextOutput += apInput + (coeff * inputs[outPoint]);
      doNextOut = false;
    }

    return nextOutput;
  }

  long getLength() {
    return length;
  }

  //! Input one sample to the delay-line and return one output.
  t_CKFLOAT tick(t_CKFLOAT sample) {
    inputs[inPoint++] = sample;

    // Increment input pointer modulo length.
    if (inPoint == length)
      inPoint -= length;

    outputs[0] = nextOut();
    doNextOut = true;

    // Save the allpass input and increment modulo length.
    apInput = inputs[outPoint++];
    if (outPoint == length)
      outPoint -= length;

    return outputs[0];
  }

 public: // SWAP formerly protected
  t_CKFLOAT alpha;
  t_CKFLOAT coeff;
  t_CKFLOAT apInput;
  t_CKFLOAT nextOutput;
  bool doNextOut;
  t_CKFLOAT gain;
  int     nB;
  int     nA;
  t_CKFLOAT *b;
  t_CKFLOAT *a;
  t_CKFLOAT *outputs;
  t_CKFLOAT *inputs;
  long inPoint;
  long outPoint;
  long length;
  t_CKFLOAT delay;
};

#endif
