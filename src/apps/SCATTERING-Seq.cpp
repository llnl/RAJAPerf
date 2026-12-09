// Copyright (c) Lawrence Livermore National Security, LLC and RAJA/Kripke contributors.
// Derived from Kripke; see KRIPKE-Kernels.md for attribution and scope.
// SPDX-License-Identifier: BSD-3-Clause
#include "SCATTERING.hpp"
namespace rajaperf { namespace apps {
void SCATTERING::runSeq(VariantID vid) {
 auto a=m_a;startTimer();
 for(RepIndex_type rep=0;rep<getRunReps();RP_REPCOUNTINC(rep)) {
#if defined(RUN_RAJA_SEQ)
  if(vid==RAJA_Seq) RAJA::kernel_resource<transport::ScatterSeqPolicy>(transport::scatterSegments(a),getHostResource(),
   [=](Index_type m,Index_type g,Index_type gp,Index_type z){a(m,g,gp,z);});
  else
#endif
  transport::scatterSerial(a);
 }
 stopTimer();
}
void SCATTERING::defineSeqVariantTunings() {
 for(VariantID vid:{Base_Seq,Lambda_Seq,RAJA_Seq}) addVariantTuning<&SCATTERING::runSeq>(vid,"ZGD");
}
}}
