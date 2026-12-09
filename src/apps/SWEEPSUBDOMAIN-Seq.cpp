// Copyright (c) Lawrence Livermore National Security, LLC and RAJA/Kripke contributors.
// Derived from Kripke; see KRIPKE-Kernels.md for attribution and scope.
// SPDX-License-Identifier: BSD-3-Clause
#include "SWEEPSUBDOMAIN.hpp"
namespace rajaperf { namespace apps {
void SWEEPSUBDOMAIN::runSeq(VariantID vid) {
 auto a=m_a;startTimer();
 for(RepIndex_type rep=0;rep<getRunReps();RP_REPCOUNTINC(rep)) {
#if defined(RUN_RAJA_SEQ)
  if(vid==RAJA_Seq) RAJA::kernel_resource<transport::SweepSeqPolicy>(transport::sweepSegments(a),getHostResource(),
   [=](Index_type d,Index_type g,Index_type k,Index_type j,Index_type i){a(d,g,k,j,i);});
  else
#endif
  transport::sweepSerial(a);
 }
 stopTimer();
}
void SWEEPSUBDOMAIN::defineSeqVariantTunings() {
 for(VariantID vid:{Base_Seq,Lambda_Seq,RAJA_Seq}) addVariantTuning<&SWEEPSUBDOMAIN::runSeq>(vid,"ZGD");
}
}}
