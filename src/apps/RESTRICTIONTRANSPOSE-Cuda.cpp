//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "RESTRICTIONTRANSPOSE.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_CUDA)

#include "common/CudaDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

template <size_t block_size, bool ADD, bool byvdim>
__launch_bounds__(block_size)
__global__ void RestrictionTranspose(Int_ptr offsets, Int_ptr indices,
                                     Real_ptr X, Real_ptr Y,
                                     Index_type ndofs, Index_type iend)
{
  Index_type i = blockIdx.x * block_size + threadIdx.x;
  if (i < iend) {
    RESTRICTIONTRANSPOSE_BODY;
  }
}

template <bool ADD, bool byvdim>
void RESTRICTIONTRANSPOSE::runCudaVariantImpl(VariantID vid)
{
  constexpr size_t block_size = default_gpu_block_size;
  setBlockSize(block_size);

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = m_ndofs;

  auto res{getCudaResource()};

  RESTRICTIONTRANSPOSE_DATA_SETUP;

  if ( vid == Base_CUDA ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
      const size_t grid_size = RAJA_DIVIDE_CEILING_INT(iend, block_size);
      constexpr size_t shmem = 0;

      RPlaunchCudaKernel( (RestrictionTranspose<block_size, ADD, byvdim>),
                         grid_size, block_size,
                         shmem, res.get_stream(),
                         offsets, indices, X, Y, ndofs, iend );
      RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

    }
    stopTimer();

  } else if ( vid == Lambda_CUDA ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
      auto restrictiontranspose_lambda = [=] __device__ (Index_type i) {
        RESTRICTIONTRANSPOSE_BODY;
      };

      const size_t grid_size = RAJA_DIVIDE_CEILING_INT(iend, block_size);
      constexpr size_t shmem = 0;

      RPlaunchCudaKernel( (lambda_cuda_forall<block_size,
                                            decltype(restrictiontranspose_lambda)>),
                         grid_size, block_size,
                         shmem, res.get_stream(),
                         ibegin, iend, restrictiontranspose_lambda );
      RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

    }
    stopTimer();

  } else if ( vid == RAJA_CUDA ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
      RAJA::forall< RAJA::cuda_exec<block_size, true /*async*/> >( res,
        RAJA::RangeSegment(ibegin, iend), [=] __device__ (Index_type i) {
        RESTRICTIONTRANSPOSE_BODY;
      });
      RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

    }
    stopTimer();

  } else {
     getCout() << "\n  RESTRICTIONTRANSPOSE : Unknown Cuda variant id = " << vid << std::endl;
  }
}

void RESTRICTIONTRANSPOSE::defineCudaVariantTunings()
{
  for (VariantID vid : {Base_CUDA, Lambda_CUDA, RAJA_CUDA}) {
    addVariantTuning<&RESTRICTIONTRANSPOSE::runCudaVariantImpl<false, false>>(vid, "byNODES");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runCudaVariantImpl<false, true>>(vid, "byVDIM");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runCudaVariantImpl<true, false>>(vid, "add_byNODES");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runCudaVariantImpl<true, true>>(vid, "add_byVDIM");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_CUDA
