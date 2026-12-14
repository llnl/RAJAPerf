//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "ENERGY_FUSED.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_CUDA)

#include "common/CudaDataUtils.hpp"

#include <iostream>

namespace rajaperf
{
namespace apps
{

template < size_t block_size >
__launch_bounds__(block_size)
__global__ void energy_fused(Real_ptr e_new, Real_ptr e_old, Real_ptr delvc,
                             Real_ptr p_new, Real_ptr p_old,
                             Real_ptr q_new, Real_ptr q_old,
                             Real_ptr work,
                             Real_ptr compHalfStep, Real_ptr pHalfStep,
                             Real_ptr bvc, Real_ptr pbvc,
                             Real_ptr ql_old, Real_ptr qq_old,
                             Real_ptr vnewc,
                             Real_type rho0, Real_type e_cut,
                             Real_type emin, Real_type q_cut,
                             Index_type iend)
{
   Index_type i = blockIdx.x * block_size + threadIdx.x;
   if (i < iend) {
     ENERGY_FUSED_BODY;
   }
}


template < size_t block_size >
void ENERGY_FUSED::runCudaVariantImpl(VariantID vid)
{
  setBlockSize(block_size);

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = getActualProblemSize();

  auto res{getCudaResource()};

  ENERGY_FUSED_DATA_SETUP;

  if ( vid == Base_CUDA ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      const size_t grid_size = RAJA_DIVIDE_CEILING_INT(iend, block_size);
      constexpr size_t shmem = 0;

      RP_CALI_SUBKERNEL_BEGIN("ENERGY_FUSED_1");
      RPlaunchCudaKernel( (energy_fused<block_size>),
                         grid_size, block_size,
                         shmem, res.get_stream(),
                         e_new, e_old, delvc,
                         p_new, p_old,
                         q_new, q_old,
                         work,
                         compHalfStep, pHalfStep,
                         bvc, pbvc,
                         ql_old, qq_old,
                         vnewc,
                         rho0, e_cut,
                         emin, q_cut,
                         iend );
      RP_CALI_SUBKERNEL_END("ENERGY_FUSED_1");

    }
    stopTimer();

  } else if ( vid == RAJA_CUDA ) {

    const bool async = true;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("ENERGY_FUSED_1");
      RAJA::forall< RAJA::cuda_exec<block_size, async> >( res,
        RAJA::RangeSegment(ibegin, iend), [=] __device__ (Index_type i) {
        ENERGY_FUSED_BODY;
      });
      RP_CALI_SUBKERNEL_END("ENERGY_FUSED_1");

    }
    stopTimer();

  } else {
     getCout() << "\n  ENERGY_FUSED : Unknown Cuda variant id = " << vid << std::endl;
  }
}

RAJAPERF_GPU_BLOCK_SIZE_TUNING_DEFINE_BOILERPLATE(ENERGY_FUSED, Cuda, Base_CUDA, RAJA_CUDA)

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_CUDA
