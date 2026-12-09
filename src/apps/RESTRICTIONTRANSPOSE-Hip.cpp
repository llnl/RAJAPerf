// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#include "RESTRICTIONTRANSPOSE.hpp"
#if defined(RAJA_ENABLE_HIP)
#include "common/HipDataUtils.hpp"
namespace rajaperf { namespace apps {
template<bool ADD,bool byvdim> __launch_bounds__(256) __global__ void RestrictionTranspose3D(
 Index_type ne,Index_type n,const Int_type *offsets,const Int_type *indices,const Real_type *X,Real_type *Y) {
 Index_type i=blockIdx.x*256+threadIdx.x;
 if(i<n) restriction::apply<ADD,byvdim>(i,ne,n,offsets,indices,X,Y);
}
template<bool ADD,bool byvdim> void RESTRICTIONTRANSPOSE::runHip(VariantID vid) {
 m_add=ADD;m_byvdim=byvdim;setBlockSize(256);
 const Index_type ne=m_NE,n=m_ndofs,reps=getRunReps();
 const Int_type *offsets=m_offsets,*indices=m_indices;const Real_type *X=m_X;Real_ptr Y=m_Y;auto res=getHipResource();
 startTimer();
 for(RepIndex_type rep=0;rep<reps;RP_REPCOUNTINC(rep)) {
  RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
  if(vid==Base_HIP) RPlaunchHipKernel((RestrictionTranspose3D<ADD,byvdim>),RAJA_DIVIDE_CEILING_INT(n,256),256,0,res.get_stream(),ne,n,offsets,indices,X,Y);
  else RAJA::forall<RAJA::hip_exec<256,true>>(res,RAJA::RangeSegment(0,n),
   [=] __device__(Index_type i){restriction::apply<ADD,byvdim>(i,ne,n,offsets,indices,X,Y);});
  RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");
 }
 stopTimer();
}
void RESTRICTIONTRANSPOSE::defineHipVariantTunings() {
 for(VariantID vid:{Base_HIP,RAJA_HIP}) {
  addVariantTuning<&RESTRICTIONTRANSPOSE::runHip<false,false>>(vid,"byNODES");
  addVariantTuning<&RESTRICTIONTRANSPOSE::runHip<false,true>>(vid,"byVDIM");
  addVariantTuning<&RESTRICTIONTRANSPOSE::runHip<true,false>>(vid,"add_byNODES");
  addVariantTuning<&RESTRICTIONTRANSPOSE::runHip<true,true>>(vid,"add_byVDIM");
 }
}
}}
#endif
