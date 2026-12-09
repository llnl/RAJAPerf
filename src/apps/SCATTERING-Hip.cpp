// Copyright (c) Lawrence Livermore National Security, LLC and RAJA/Kripke contributors.
// Derived from Kripke; see KRIPKE-Kernels.md for attribution and scope.
// SPDX-License-Identifier: BSD-3-Clause
#include "SCATTERING.hpp"
#if defined(RAJA_ENABLE_HIP)
#include "common/HipDataUtils.hpp"
namespace rajaperf { namespace apps {
void SCATTERING::runHip(VariantID vid) {
 auto a=m_a;auto res=getHipResource();setBlockSize(1024);
 startTimer();
 for(RepIndex_type rep=0;rep<getRunReps();RP_REPCOUNTINC(rep)) {
  RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
  if(vid==Base_HIP) RPlaunchHipKernel(transport::scatterHipBase,
   dim3(a.nm,a.gd),dim3(1024),0,res.get_stream(),a);
  else RAJA::kernel_resource<transport::ScatterHipPolicy>(transport::scatterSegments(a),res,
   [=] __device__ (Index_type m,Index_type g,Index_type gp,Index_type z){a(m,g,gp,z);});
  RP_CALI_SUBKERNEL_END("SCATTERING_1");
 }
 stopTimer();
}
void SCATTERING::defineHipVariantTunings() {
 for(VariantID vid:{Base_HIP,RAJA_HIP}) addVariantTuning<&SCATTERING::runHip>(vid,"ZGD");
}
}}
#endif
