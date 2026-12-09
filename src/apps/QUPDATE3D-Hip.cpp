// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#include "QUPDATE3D.hpp"
#if defined(RAJA_ENABLE_HIP)
#include "common/HipDataUtils.hpp"
#include <iostream>
namespace rajaperf { namespace apps {
constexpr size_t QUPDATE_BLOCK_SIZE=256;
__launch_bounds__(QUPDATE_BLOCK_SIZE)
__global__ void QUpdate3DPhysics(qupdate::Data d, Index_type n) {
  const Index_type i=blockIdx.x*QUPDATE_BLOCK_SIZE+threadIdx.x;
  if (i<n) d(i);
}
__launch_bounds__(QUPDATE_BLOCK_SIZE)
__global__ void QUpdate3DMinDt(const Real_type *dt, Index_type n, Real_ptr minimum) {
  __shared__ Real_type values[QUPDATE_BLOCK_SIZE];
  Real_type value=std::numeric_limits<Real_type>::infinity();
  for (Index_type i=blockIdx.x*QUPDATE_BLOCK_SIZE+threadIdx.x;i<n;
       i+=gridDim.x*QUPDATE_BLOCK_SIZE) value=fmin(value,dt[i]);
  values[threadIdx.x]=value;
  __syncthreads();
  for (int stride=QUPDATE_BLOCK_SIZE/2;stride>0;stride/=2) {
    if (threadIdx.x<stride) values[threadIdx.x]=fmin(values[threadIdx.x],values[threadIdx.x+stride]);
    __syncthreads();
  }
  if (threadIdx.x==0) RAJA::atomicMin<RAJA::hip_atomic>(minimum,values[0]);
}
void QUPDATE3D::runHipVariant(VariantID vid) {
  setBlockSize(QUPDATE_BLOCK_SIZE);
  const auto d=data();
  const Real_type *dt=d.dt;
  const Index_type n=getActualProblemSize(), reps=getRunReps();
  auto res=getHipResource();
  if (vid==Base_HIP) {
    RAJAPERF_HIP_REDUCER_SETUP(Real_ptr, minimum, host_minimum, 1, 1);
    startTimer();
    for (RepIndex_type rep=0;rep<reps;RP_REPCOUNTINC(rep)) {
      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
      RPlaunchHipKernel(QUpdate3DPhysics,RAJA_DIVIDE_CEILING_INT(n,QUPDATE_BLOCK_SIZE),
        QUPDATE_BLOCK_SIZE,0,res.get_stream(),d,n);
      RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");
      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
      RAJAPERF_HIP_REDUCER_INITIALIZE_VALUE(std::numeric_limits<Real_type>::infinity(),
        minimum,host_minimum,1,1);
      RPlaunchHipKernel(QUpdate3DMinDt,std::min(size_t(1024),size_t(RAJA_DIVIDE_CEILING_INT(n,QUPDATE_BLOCK_SIZE))),
        QUPDATE_BLOCK_SIZE,0,res.get_stream(),dt,n,minimum);
      RAJAPERF_HIP_REDUCER_COPY_BACK(minimum,host_minimum,1,1);
      m_min_dt=host_minimum[0];
      RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");
    }
    stopTimer();
    RAJAPERF_HIP_REDUCER_TEARDOWN(minimum,host_minimum);
  } else if (vid==RAJA_HIP) {
    startTimer();
    for (RepIndex_type rep=0;rep<reps;RP_REPCOUNTINC(rep)) {
      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
      RAJA::forall<RAJA::hip_exec<QUPDATE_BLOCK_SIZE,true>>(res,RAJA::RangeSegment(0,n),
        [=] __device__(Index_type i){d(i);});
      RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");
      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
      RAJA::ReduceMin<RAJA::hip_reduce,Real_type> minimum(std::numeric_limits<Real_type>::infinity());
      RAJA::forall<RAJA::hip_exec<QUPDATE_BLOCK_SIZE,true>>(res,RAJA::RangeSegment(0,n),
        [=] __device__(Index_type i){minimum.min(d.dt[i]);});
      m_min_dt=minimum.get();
      RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");
    }
    stopTimer();
  } else getCout()<<"Unknown QUPDATE3D HIP variant: "<<vid<<std::endl;
}
RAJAPERF_DEFAULT_TUNING_DEFINE_BOILERPLATE(QUPDATE3D, Hip, Base_HIP, RAJA_HIP)
}}
#endif
