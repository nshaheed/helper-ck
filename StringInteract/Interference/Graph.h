#ifndef GRAPH_H
#define GRAPH_H


#include <map>
#include <set>
#include <utility>
#include <iostream>
#include <vector>

#include "chugin.h"
#include "KS.h"

using namespace std;

class Node;
class Graph;
class KS;

/*
  How to handle case where a string has multiple intersections from same string

  Node A:
  - B@50::ms, B@80::ms, C@30::ms

  embed they pair as a key
*/

/*
 */

class Node {
  // this is the pos for this string
  /* map<KS*, t_CKDUR> string_pos; */
  /* map<pair<KS *, t_CKDUR>, t_CKFLOAT> offset; */
  Node(KS* ks1, KS* ks2, t_CKDUR pos1, t_CKDUR pos2, t_CKFLOAT offset);
  ~Node();

  Graph *g; // can get top sort from here

  KS *m_ks1;
  KS *m_ks2;
  t_CKDUR m_pos1, m_pos2;
  t_CKFLOAT m_offset;

  Node *next1;
  Node *next2;
};

// should graph be static?
class Graph {
  ~Graph();
  set<Node*> nodes;
  vector<vector<Node *> >
    top_sorts; // all of the top sorts? not sure what this should be

  void top_sort();
};



#endif
