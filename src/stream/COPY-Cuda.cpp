//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "COPY.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_CUDA)

#include "common/CudaDataUtils.hpp"

#include <iostream>

namespace rajaperf
{
namespace stream
{

template < size_t block_size >
__launch_bounds__(block_size)
__global__ void copy(Real_ptr c, Real_ptr a,
                     Index_type iend)
{
  Index_type i = blockIdx.x * block_size + threadIdx.x;
  if (i < iend) {
    COPY_BODY;
  }
}

template < size_t block_size >
__launch_bounds__(block_size)
__global__ void copy_grid_stride(Real_ptr c, Real_ptr a,
      Index_type iend)
{
   Index_type i = blockIdx.x * block_size + threadIdx.x;
   Index_type grid_stride = gridDim.x * block_size;
   for (; i < iend; i += grid_stride) {
     COPY_BODY;
   }
}


template < size_t block_size, typename MappingHelper >
void COPY::runCudaVariantImpl(VariantID vid)
{
  setBlockSize(block_size);

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = getActualProblemSize();

  auto res{getCudaResource()};

  COPY_DATA_SETUP;

  if ( vid == Base_CUDA ) {

    auto func = MappingHelper::direct
        ? &copy<block_size>
        : &copy_grid_stride<block_size>;

    constexpr size_t shmem = 0;
    const size_t max_grid_size = RAJAPERF_CUDA_GET_MAX_BLOCKS(
        MappingHelper, func, block_size, shmem);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("COPY_1");
      const size_t normal_grid_size = RAJA_DIVIDE_CEILING_INT(iend, block_size);
      const size_t grid_size = std::min(normal_grid_size, max_grid_size);

      RPlaunchCudaKernel( func,
                          grid_size, block_size,
                          shmem, res.get_stream(),
                          c, a, iend );
      RP_CALI_SUBKERNEL_END("COPY_1");

    }
    stopTimer();

  } else if ( vid == Lambda_CUDA ) {

    auto copy_lambda = [=] __device__ (Index_type i) {
      COPY_BODY;
    };

    auto func = MappingHelper::direct
        ? &lambda_cuda_forall<block_size, decltype(copy_lambda)>
        : &lambda_cuda_forall_grid_stride<block_size, decltype(copy_lambda)>;

    constexpr size_t shmem = 0;
    const size_t max_grid_size = RAJAPERF_CUDA_GET_MAX_BLOCKS(
        MappingHelper, func, block_size, shmem);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("COPY_1");
      const size_t normal_grid_size = RAJA_DIVIDE_CEILING_INT(iend, block_size);
      const size_t grid_size = std::min(normal_grid_size, max_grid_size);

      RPlaunchCudaKernel( func,
                          grid_size, block_size,
                          shmem, res.get_stream(),
                          ibegin, iend, copy_lambda );
      RP_CALI_SUBKERNEL_END("COPY_1");

    }
    stopTimer();

  } else if ( vid == RAJA_CUDA ) {

    using exec_policy = std::conditional_t<MappingHelper::direct,
        RAJA::cuda_exec<block_size, true /*async*/>,
        RAJA::cuda_exec_occ_calc<block_size, true /*async*/>>;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("COPY_1");
      RAJA::forall< exec_policy >( res,
        RAJA::RangeSegment(ibegin, iend), [=] __device__ (Index_type i) {
        COPY_BODY;
      });
      RP_CALI_SUBKERNEL_END("COPY_1");

    }
    stopTimer();

  } else {
      getCout() << "\n  COPY : Unknown Cuda variant id = " << vid << std::endl;
  }
}


void COPY::defineCudaVariantTunings()
{

  for (VariantID vid : {Base_CUDA, Lambda_CUDA, RAJA_CUDA}) {

    seq_for(gpu_block_sizes_type{}, [&](auto block_size) {

      if (run_params.numValidGPUBlockSize() == 0u ||
          run_params.validGPUBlockSize(block_size)) {

        seq_for(gpu_mapping::forall_helpers{}, [&](auto mapping_helper) {

          addVariantTuning<&COPY::runCudaVariantImpl<
                               decltype(block_size){},
                               decltype(mapping_helper)>>(
              vid, decltype(mapping_helper)::get_name()+"_"+
                     std::to_string(block_size));

        });

      }

    });

  }

}

} // end namespace stream
} // end namespace rajaperf

#endif  // RAJA_ENABLE_CUDA
