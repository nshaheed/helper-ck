#ifndef KS_H
#define KS_H

#include <vector>
#include <unordered_map>

#include "DelayA.cpp"
#include "BiQuad.cpp"
#include "OneZero.h"
/* #include "Graph.h" */

/* class Graph; */
/* class Node; */

using namespace std;

// forward declarations
class KS;

class CrossNode {
 public:
  CrossNode();
  CrossNode(Chuck_Object* self, CK_DL_API api);
  CrossNode(Chuck_Object *s1, Chuck_Object *s2, KS *str1, KS *str2, int pos1, int pos2, t_CKFLOAT offset, Chuck_Object* self, CK_DL_API api);
  ~CrossNode();

  void setStr1(Chuck_Object *s, KS *str);
  Chuck_Object *getStr1();

  void setStr2(Chuck_Object *s, KS *str);
  Chuck_Object *getStr2();

  Chuck_Object* getSelf();

  void disconnect();

  void collision();

  int pos1();
  int pos1(int pos);
  int pos2();
  int pos2(int pos);
  KS *str1();
  KS *str2();
  
  KS *m_s1;
  KS *m_s2;

  Chuck_Object *m_s1_ck;
  Chuck_Object *m_s2_ck;
  Chuck_Object *m_self; // referece to CK instantiation of this object

  int m_pos1;
  int m_pos2;
  
  t_CKFLOAT m_offset;

  bool m_evaluated;

private:
  CK_DL_API m_api;
};

class Interference
{
 public:
  // constructor
  Interference();

  // constructor
  Interference(float offset);

  Interference( Chuck_Object* mod );

  Interference( Chuck_Object* mod, float offset );

  // for chugins extending UGen
  void tick( SAMPLE * in, SAMPLE * out, t_CKUINT nframes );

  // set offseteter example
  t_CKFLOAT setOffset( t_CKFLOAT p );

  // get parameter example
  t_CKFLOAT getOffset();

  Chuck_Object *setMod(Chuck_Object *mod);

  Chuck_Object* getMod();

private:
  // instance data
  t_CKFLOAT m_offset;
  Chuck_Object *m_mod; // modulator
  CK_DL_API m_api;
};


class KS
{
public:
  //! Class constructor, taking the lowest desired playing frequency.
  KS();
  KS(t_CKFLOAT lowestFrequency, t_CKFLOAT srate, CK_DL_API api);

  //! Class destructor.
  ~KS();

  //! Reset and clear all internal state.
  void clear();

  //! Set instrument parameters for a particular frequency.
  float setFrequency(t_CKFLOAT frequency);
  float getFrequency();
  void setDelay(t_CKDUR delayLen);

  //! Set the stretch "factor" of the string (0.0 - 1.0).
  void setStretch(t_CKFLOAT stretch);

  // //! Set the pluck or "excitation" position along the string (0.0 - 1.0).
  // void setPickupPosition(t_CKFLOAT position) {
  // }


  // Add CrossNode to CrossNodes map and update reference count
  void addCrossNode(CrossNode* cross, int pos);

  CrossNode* getCrossNode(int pos);

  // Create a crossing and add it to each KS at position
  static CrossNode* addCross(KS *s1, KS *s2, Chuck_Object *sck1, Chuck_Object *sck2,
			     t_CKDUR pos1, t_CKDUR pos2, t_CKFLOAT offset, Chuck_Object *cross, CK_DL_API api);

  //! Set the base loop gain.
  //
  //   The actual loop gain is set according to the frequency.
  //   Because of high-frequency loop filter roll-off, higher
  //   frequency settings have greater loop gains.
  //
  void setBaseLoopGain(t_CKFLOAT aGain);

  long getDelaySize();

  /* static Node* intersect(KS* s1, t_CKDUR pos1, KS* s2, t_CKDUR pos2, t_CKFLOAT offset); */

  // //! Pluck the string with the given amplitude using the current frequency.
  // void pluck(t_CKFLOAT amplitude);

  // //! Start a note with the given frequency and amplitude.
  // void noteOn(t_CKFLOAT frequency, t_CKFLOAT amplitude);

  // //! Stop a note with the given amplitude (speed of decay).
  // void noteOff(t_CKFLOAT amplitude);

  // Compute one output sample.
  t_CKFLOAT tick(t_CKFLOAT in);

  bool disconnect(CrossNode* cross);

public: // SWAP formerly protected
  // chuck
  t_CKFLOAT m_sustain;

  DelayAKS *delayLine; // the full delay line of the string
  // DelayL *combDelay; // pick position
  OneZero *filter;
  // TODO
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

  CK_DL_API m_api;

  // t_CKFLOAT pluckAmplitude;
  // t_CKFLOAT pickupPosition;

  // collisions
  // vector<CrossNode *> crossNodes;
  unordered_map<int, CrossNode *> crossNodes;
};

#endif
