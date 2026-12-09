// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#include "RESTRICTIONTRANSPOSE.hpp"
namespace rajaperf { namespace apps {
template<bool ADD,bool byvdim> void RESTRICTIONTRANSPOSE::runSeq(VariantID vid) {
 m_add=ADD;m_byvdim=byvdim;const Index_type ne=m_NE,n=m_ndofs,reps=getRunReps();
 const Int_type *offsets=m_offsets,*indices=m_indices;const Real_type *X=m_X;Real_ptr Y=m_Y;
 auto body=[=](Index_type i){restriction::apply<ADD,byvdim>(i,ne,n,offsets,indices,X,Y);};
 startTimer();
 for(RepIndex_type rep=0;rep<reps;RP_REPCOUNTINC(rep)) {
#if defined(RUN_RAJA_SEQ)
  if(vid==RAJA_Seq) RAJA::forall<RAJA::seq_exec>(getHostResource(),RAJA::RangeSegment(0,n),body);
  else
#endif
  for(Index_type i=0;i<n;++i) body(i);
 }
 stopTimer();
}
void RESTRICTIONTRANSPOSE::defineSeqVariantTunings() {
 for(VariantID vid:{Base_Seq,Lambda_Seq,RAJA_Seq}) {
  addVariantTuning<&RESTRICTIONTRANSPOSE::runSeq<false,false>>(vid,"byNODES");
  addVariantTuning<&RESTRICTIONTRANSPOSE::runSeq<false,true>>(vid,"byVDIM");
  addVariantTuning<&RESTRICTIONTRANSPOSE::runSeq<true,false>>(vid,"add_byNODES");
  addVariantTuning<&RESTRICTIONTRANSPOSE::runSeq<true,true>>(vid,"add_byVDIM");
 }
}
}}
