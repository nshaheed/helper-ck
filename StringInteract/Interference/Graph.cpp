#include "Graph.h"

Node::Node(KS *ks1, KS *ks2, t_CKDUR pos1, t_CKDUR pos2, t_CKFLOAT offset) {
  m_ks1 = ks1;
  m_ks2 = ks2;
  m_pos1 = pos1;
  m_pos2 = pos2;
  m_offset = offset;
}

Node::~Node() {
  // do i need to do anything here?
}

