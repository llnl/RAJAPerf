// Copyright (c) Lawrence Livermore National Security, LLC and RAJA/Kripke contributors.
// Derived from Kripke; see KRIPKE-Kernels.md for attribution and scope.
// SPDX-License-Identifier: BSD-3-Clause
#include "SWEEPSUBDOMAIN.hpp"
#if defined(RAJA_ENABLE_HIP)
#include "common/HipDataUtils.hpp"
namespace rajaperf { namespace apps {
void SWEEPSUBDOMAIN::runHip(VariantID vid) {
 auto a=m_a;auto res=getHipResource();Index_type bx=std::min(a.ni,Index_type(1024)),by=std::min(a.nj,Index_type(1024)/bx);setBlockSize(bx*by);
 startTimer();
 for(RepIndex_type rep=0;rep<getRunReps();RP_REPCOUNTINC(rep)) {
  RP_CALI_SUBKERNEL_BEGIN("SWEEPSUBDOMAIN_1");
  if(vid==Base_HIP) RPlaunchHipKernel(transport::sweepHipBase,
   dim3(a.nd,a.ng),dim3(bx,by),0,res.get_stream(),a);
  else RAJA::kernel_resource<transport::SweepHipPolicy>(transport::sweepSegments(a),res,
   [=] __device__ (Index_type d,Index_type g,Index_type k,Index_type j,Index_type i){a(d,g,k,j,i);});
  RP_CALI_SUBKERNEL_END("SWEEPSUBDOMAIN_1");
 }
 stopTimer();
}
void SWEEPSUBDOMAIN::defineHipVariantTunings() {
 for(VariantID vid:{Base_HIP,RAJA_HIP}) addVariantTuning<&SWEEPSUBDOMAIN::runHip>(vid,"ZGD");
}
}}
#endif
