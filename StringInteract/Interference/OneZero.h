#ifndef ONEZERO_H
#define ONEZERO_H

#include "chugin.h"

class OneZero {
public:
    //! Default constructor creates a first-order low-pass filter.
    OneZero();

    //! Overloaded constructor which sets the zero position during instantiation.
    OneZero(t_CKFLOAT theZero);

    //! Class destructor.
    ~OneZero();

    //! Clears the internal state of the filter.
    void clear();

    //! Set the b[0] coefficient value.
    void setB0(t_CKFLOAT b0);

    //! Set the b[1] coefficient value.
    void setB1(t_CKFLOAT b1);

    //! Set the zero position in the z-plane.
    void setZero(t_CKFLOAT theZero);

    //! Set the filter gain.
    void setGain(t_CKFLOAT theGain);

    //! Return the current filter gain.
    t_CKFLOAT getGain() const;

    //! Return the last computed output value.
    t_CKFLOAT lastOut() const;

    //! Input one sample to the filter and return one output.
    t_CKFLOAT tick(t_CKFLOAT sample);

    //! Input vectorSize samples to the filter and return an equal number of outputs in vector.
    t_CKFLOAT* tick(t_CKFLOAT* vector, unsigned int vectorSize);

private:
    t_CKFLOAT gain_;
    t_CKFLOAT b0_;
    t_CKFLOAT b1_;
    t_CKFLOAT lastInput_;
    t_CKFLOAT lastOutput_;
};

#endif // ONEZERO_H
