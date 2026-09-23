#include "OneZero.h"

OneZero::OneZero() {
    gain_ = 1.0;
    b0_ = 0.5;
    b1_ = 0.5;
    this->clear();
}

OneZero::OneZero(t_CKFLOAT theZero) {
    gain_ = 1.0;
    this->clear();
    this->setZero(theZero);
}

OneZero::~OneZero() {
    // No dynamic memory to clean up now that FilterStk is removed
}

void OneZero::clear() {
    lastInput_ = 0.0;
    lastOutput_ = 0.0;
}

void OneZero::setB0(t_CKFLOAT b0) {
    b0_ = b0;
}

void OneZero::setB1(t_CKFLOAT b1) {
    b1_ = b1;
}

void OneZero::setZero(t_CKFLOAT theZero) {
    // Normalize coefficients for unity gain.
    if (theZero > 0.0)
        b0_ = 1.0 / ((t_CKFLOAT) 1.0 + theZero);
    else
        b0_ = 1.0 / ((t_CKFLOAT) 1.0 - theZero);

    b1_ = -theZero * b0_;
}

void OneZero::setGain(t_CKFLOAT theGain) {
    gain_ = theGain;
}

t_CKFLOAT OneZero::getGain() const {
    return gain_;
}

t_CKFLOAT OneZero::lastOut() const {
    return lastOutput_;
}

t_CKFLOAT OneZero::tick(t_CKFLOAT sample) {
    // Replaces the dynamic array loop from the original code
    t_CKFLOAT input = gain_ * sample;
    lastOutput_ = b1_ * lastInput_ + b0_ * input;
    lastInput_ = input;

    return lastOutput_;
}

t_CKFLOAT* OneZero::tick(t_CKFLOAT* vec, unsigned int vectorSize) {
    for (unsigned int i = 0; i < vectorSize; i++) {
        vec[i] = tick(vec[i]);
    }
    return vec;
}
