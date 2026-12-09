// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#include "QINTERP3D.hpp"
namespace rajaperf { namespace apps {
template<qinterp::Operation op,qinterp::QVectorLayout layout>
void QINTERP3D::runSeq(VariantID vid) {
 m_layout=layout;const Index_type NE=m_NE,reps=getRunReps();
 const Real_type *B=m_B,*G=m_G,*X=m_X;Real_ptr Y=m_Y;
 auto body=[=](Index_type e){typename qinterp::ScratchType<op>::type scratch;
  qinterp::apply<op,layout>(qinterp::SerialContext{},scratch,e,NE,B,G,X,Y);};
 startTimer();
 for(RepIndex_type rep=0;rep<reps;RP_REPCOUNTINC(rep)) {
#if defined(RUN_RAJA_SEQ)
  if(vid==RAJA_Seq) RAJA::forall<RAJA::seq_exec>(getHostResource(),RAJA::RangeSegment(0,NE),body);
  else
#endif
  for(Index_type e=0;e<NE;++e) body(e);
 }
 stopTimer();
}
void QINTERP3D::defineSeqVariantTunings() {
 using O=qinterp::Operation;using L=qinterp::QVectorLayout;
 for(VariantID vid:{Base_Seq,Lambda_Seq,RAJA_Seq}) {
  if(m_op==O::Values) {
   addVariantTuning<&QINTERP3D::runSeq<O::Values,L::byNODES>>(vid,"byNODES");
   addVariantTuning<&QINTERP3D::runSeq<O::Values,L::byVDIM>>(vid,"byVDIM");
  } else if(m_op==O::Derivatives) {
   addVariantTuning<&QINTERP3D::runSeq<O::Derivatives,L::byNODES>>(vid,"byNODES");
   addVariantTuning<&QINTERP3D::runSeq<O::Derivatives,L::byVDIM>>(vid,"byVDIM");
  } else addVariantTuning<&QINTERP3D::runSeq<O::Determinants,L::byNODES>>(vid,"default");
 }
}
}}
