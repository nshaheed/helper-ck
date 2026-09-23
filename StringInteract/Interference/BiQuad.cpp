#ifndef BIQUAD_H
#define BIQUAD_H

#include <math.h>
#include "chugin.h"

// set de-denormal method
#define CK_STK_DDN CK_DDN_DOUBLE


// Assuming MY_FLOAT, CK_TWO_PI, and CK_STK_DDN are defined externally as in the original context.
// typedef double MY_FLOAT;

class Biquad {
public:
    //! Default constructor creates a second-order pass-through filter.
    Biquad() {
      gain = 1.0;
      // MY_FLOAT B[3] = {1.0, 0.0, 0.0};
      // MY_FLOAT A[3] = {1.0, 0.0, 0.0};

      a[0] = 1;
      a[1] = 0;
      a[2] = 0;

      b[0] = 1;
      b[1] = 0;
      b[2] = 0;
    }

    ~Biquad() {}

    // Clears all internal states of the filter.
    void clear() {
        for (int i = 0; i < 3; i++) {
            inputs[i] = 0.0;
            outputs[i] = 0.0;
        }
    }

    void setB0(t_CKFLOAT b0) { b[0] = b0; }
    void setB1(t_CKFLOAT b1) { b[1] = b1; }
    void setB2(t_CKFLOAT b2) { b[2] = b2; }
    void setA1(t_CKFLOAT a1) { a[1] = a1; }
    void setA2(t_CKFLOAT a2) { a[2] = a2; }

    // Sets the filter coefficients for a resonance at frequency (in Hz).
    void setResonance(t_CKFLOAT frequency, t_CKFLOAT radius, bool normalize = false) {
        a[2] = radius * radius;
        a[1] = -2.0 * radius * cos(CK_TWO_PI * frequency / srate);

        if (normalize) {
            b[0] = 0.5 - 0.5 * a[2];
            b[1] = 0.0;
            b[2] = -b[0];
        }
    }

    //! Set the filter coefficients for a notch at frequency (in Hz).
    void setNotch(t_CKFLOAT frequency, t_CKFLOAT radius) {
        b[2] = radius * radius;
        b[1] = (t_CKFLOAT)-2.0 * radius * cos(CK_TWO_PI * (double)frequency / srate);
    }

    //! Sets the filter zeroes for equal resonance gain.
    void setEqualGainZeroes() {
        b[0] = 1.0;
        b[1] = 0.0;
        b[2] = -1.0;
    }

    //! Set the filter gain.
    void setGain(t_CKFLOAT theGain) { gain = theGain; }

    //! Return the current filter gain.
    t_CKFLOAT getGain() const { return gain; }

    //! Return the last computed output value.
    t_CKFLOAT lastOut() const { return outputs[0]; }

    //! Input one sample to the filter and return one output.
    t_CKFLOAT tick(t_CKFLOAT sample) {
        inputs[0] = gain * sample;
        outputs[0] = b[0] * inputs[0] + b[1] * inputs[1] + b[2] * inputs[2];
        outputs[0] -= a[2] * outputs[2] + a[1] * outputs[1];
        
        inputs[2] = inputs[1];
        inputs[1] = inputs[0];
        outputs[2] = outputs[1];
        outputs[1] = outputs[0];

        // gewang: dedenormal
        CK_STK_DDN(outputs[1]);
        CK_STK_DDN(outputs[2]);

        return outputs[0];
    }

    //! Input vectorSize samples to the filter and return an equal number of outputs in vector.
    t_CKFLOAT* tick(t_CKFLOAT* vector, unsigned int vectorSize) {
        for (unsigned int i = 0; i < vectorSize; i++) {
            vector[i] = tick(vector[i]);
        }
        return vector;
    }

    // Static sample rate handling (formerly in Stk base class)
    static void setSampleRate(t_CKFLOAT newRate) {
        if (newRate > 0) srate = newRate;
    }
    
    static t_CKFLOAT sampleRate() {
        return srate;
    }

private:
    t_CKFLOAT gain;
    t_CKFLOAT b[3];
    t_CKFLOAT a[3];
    t_CKFLOAT inputs[3];
    t_CKFLOAT outputs[3];

    static t_CKFLOAT srate;
};

// Initialize static sample rate (equivalent to Stk::srate in stk_body.txt)
// t_CKFLOAT Biquad::srate = (t_CKFLOAT) 44100.0; 

#endif // BIQUAD_H
