//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "QUPDATE3D.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_CUDA)

#include "common/CudaDataUtils.hpp"

#include <algorithm>
#include <iostream>
#include <limits>

namespace rajaperf {
namespace apps {

template < size_t block_size >
__launch_bounds__(block_size)
__global__ void QUpdate3DPhysics(Real_ptr gamma, Real_ptr weights, Real_ptr J,
                                 Real_ptr rho0DetJ0w, Real_ptr energy,
                                 Real_ptr grad_v, Real_ptr J0inv,
                                 Real_ptr dt, Real_ptr stress,
                                 bool use_viscosity, bool use_vorticity,
                                 Real_type h0, Real_type h1order, Real_type cfl,
                                 Index_type NE, Index_type iend)
{
  const Index_type i = blockIdx.x * block_size + threadIdx.x;
  if (i < iend) {
    QUPDATE3D_BODY;
  }
}

template < size_t block_size >
__launch_bounds__(block_size)
__global__ void QUpdate3DMinDt(Real_ptr dt, Real_ptr dev_min_dt, Index_type iend)
{
  __shared__ Real_type values[block_size];
  Real_type min_dt = std::numeric_limits<Real_type>::infinity();
  for (Index_type i = blockIdx.x * block_size + threadIdx.x; i < iend;
       i += gridDim.x * block_size) {
    QUPDATE3D_MINDT_BODY_BASE;
  }
  values[threadIdx.x] = min_dt;
  __syncthreads();
  for (int stride = block_size / 2; stride > 0; stride /= 2) {
    if (threadIdx.x < stride) {
      values[threadIdx.x] = fmin(values[threadIdx.x], values[threadIdx.x + stride]);
    }
    __syncthreads();
  }
  if (threadIdx.x == 0) {
    RAJA::atomicMin<RAJA::cuda_atomic>(dev_min_dt, values[0]);
  }
}

void QUPDATE3D::runCudaVariant(VariantID vid)
{
  constexpr size_t block_size = default_gpu_block_size;
  setBlockSize(block_size);

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = getActualProblemSize();

  auto res{getCudaResource()};

  QUPDATE3D_DATA_SETUP;

  const size_t grid_size = RAJA_DIVIDE_CEILING_INT(iend, block_size);
  const size_t min_dt_grid_size = std::min(size_t(1024), grid_size);
  constexpr size_t shmem = 0;

  if ( vid == Base_CUDA ) {

    RAJAPERF_CUDA_REDUCER_SETUP(Real_ptr, dev_min_dt, host_min_dt, 1, 1);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
      RPlaunchCudaKernel( (QUpdate3DPhysics<block_size>),
                         grid_size, block_size,
                         shmem, res.get_stream(),
                         gamma, weights, J, rho0DetJ0w, energy, grad_v, J0inv,
                         dt, stress, use_viscosity, use_vorticity,
                         h0, h1order, cfl, NE, iend );
      RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
      RAJAPERF_CUDA_REDUCER_INITIALIZE_VALUE(std::numeric_limits<Real_type>::infinity(),
                                          dev_min_dt, host_min_dt, 1, 1);
      RPlaunchCudaKernel( (QUpdate3DMinDt<block_size>),
                         min_dt_grid_size, block_size,
                         shmem, res.get_stream(),
                         dt, dev_min_dt, iend );
      RAJAPERF_CUDA_REDUCER_COPY_BACK(dev_min_dt, host_min_dt, 1, 1);
      m_min_dt = host_min_dt[0];
      RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");

    }
    stopTimer();

    RAJAPERF_CUDA_REDUCER_TEARDOWN(dev_min_dt, host_min_dt);

  } else if ( vid == Lambda_CUDA ) {

    RAJAPERF_CUDA_REDUCER_SETUP(Real_ptr, dev_min_dt, host_min_dt, 1, 1);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
      auto qupdate3d_lambda = [=] __device__ (Index_type i) {
        QUPDATE3D_BODY;
      };

      RPlaunchCudaKernel( (lambda_cuda_forall<block_size,
                                            decltype(qupdate3d_lambda)>),
                         grid_size, block_size,
                         shmem, res.get_stream(),
                         ibegin, iend, qupdate3d_lambda );
      RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
      RAJAPERF_CUDA_REDUCER_INITIALIZE_VALUE(std::numeric_limits<Real_type>::infinity(),
                                          dev_min_dt, host_min_dt, 1, 1);
      RPlaunchCudaKernel( (QUpdate3DMinDt<block_size>),
                         min_dt_grid_size, block_size,
                         shmem, res.get_stream(),
                         dt, dev_min_dt, iend );
      RAJAPERF_CUDA_REDUCER_COPY_BACK(dev_min_dt, host_min_dt, 1, 1);
      m_min_dt = host_min_dt[0];
      RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");

    }
    stopTimer();

    RAJAPERF_CUDA_REDUCER_TEARDOWN(dev_min_dt, host_min_dt);

  } else if ( vid == RAJA_CUDA ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
      RAJA::forall< RAJA::cuda_exec<block_size, true /*async*/> >( res,
        RAJA::RangeSegment(ibegin, iend), [=] __device__ (Index_type i) {
        QUPDATE3D_BODY;
      });
      RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
      RAJA::ReduceMin<RAJA::cuda_reduce, Real_type>
          min_dt(std::numeric_limits<Real_type>::infinity());
      RAJA::forall< RAJA::cuda_exec<block_size, true /*async*/> >( res,
        RAJA::RangeSegment(ibegin, iend), [=] __device__ (Index_type i) {
        QUPDATE3D_MINDT_BODY_RAJA;
      });
      m_min_dt = min_dt.get();
      RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");

    }
    stopTimer();

  } else {
     getCout() << "\n  QUPDATE3D : Unknown Cuda variant id = " << vid << std::endl;
  }
}

RAJAPERF_DEFAULT_TUNING_DEFINE_BOILERPLATE(QUPDATE3D, Cuda, Base_CUDA, Lambda_CUDA, RAJA_CUDA)

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_CUDA
