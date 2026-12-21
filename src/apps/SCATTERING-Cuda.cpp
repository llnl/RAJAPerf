//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "SCATTERING.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_CUDA)

#include "common/CudaDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

//
// One block per (moment, destination group); threads stride over zones and
// loop sequentially over source groups, so each output entry is owned by one
// thread and accumulated in source-group order.
//
template < size_t block_size >
__launch_bounds__(block_size)
__global__ void scattering(Int_ptr moment_legendre, Int_ptr mix_start,
                           Int_ptr mix_count, Int_ptr material,
                           Real_ptr sigs, Real_ptr fraction,
                           Real_ptr phi, Real_ptr phi_out,
                           Index_type num_z, Index_type num_m,
                           Index_type num_gs, Index_type num_gd,
                           Index_type num_groups, Index_type num_legendre)
{
  const Int_type lower_src = 0;
  const Int_type lower_dst = 0;
  const Index_type m = blockIdx.x;
  const Index_type g = blockIdx.y;
  for (Index_type z = threadIdx.x; z < num_z; z += blockDim.x) {
    for (Index_type gp = 0; gp < num_gs; ++gp) {
      SCATTERING_BODY;
    }
  }
}

template < size_t block_size, typename Lambda >
__launch_bounds__(block_size)
__global__ void scattering_lam(Index_type num_z, Index_type num_gs,
                               Lambda body)
{
  const Index_type m = blockIdx.x;
  const Index_type g = blockIdx.y;
  for (Index_type z = threadIdx.x; z < num_z; z += blockDim.x) {
    for (Index_type gp = 0; gp < num_gs; ++gp) {
      body(m, g, gp, z);
    }
  }
}

void SCATTERING::runCudaVariant(VariantID vid)
{
  constexpr size_t block_size = default_gpu_block_size;
  setBlockSize(block_size);

  const Index_type run_reps = getRunReps();

  auto res{getCudaResource()};

  SCATTERING_DATA_SETUP;

  const dim3 nblocks(num_m, num_gd);
  constexpr size_t shmem = 0;

  if ( vid == Base_CUDA ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
      RPlaunchCudaKernel( (scattering<block_size>),
                         nblocks, block_size,
                         shmem, res.get_stream(),
                         moment_legendre, mix_start, mix_count, material,
                         sigs, fraction, phi, phi_out,
                         num_z, num_m, num_gs, num_gd,
                         num_groups, num_legendre );
      RP_CALI_SUBKERNEL_END("SCATTERING_1");

    }
    stopTimer();

  } else if ( vid == Lambda_CUDA ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
      auto scattering_lambda = [=] __device__ (Index_type m, Index_type g,
                                               Index_type gp, Index_type z) {
        SCATTERING_BODY;
      };

      RPlaunchCudaKernel( (scattering_lam<block_size, decltype(scattering_lambda)>),
                         nblocks, block_size,
                         shmem, res.get_stream(),
                         num_z, num_gs, scattering_lambda );
      RP_CALI_SUBKERNEL_END("SCATTERING_1");

    }
    stopTimer();

  } else if ( vid == RAJA_CUDA ) {

    auto segs = RAJA::make_tuple(RAJA::RangeSegment(0, num_m),
                                 RAJA::RangeSegment(0, num_gd),
                                 RAJA::RangeSegment(0, num_gs),
                                 RAJA::RangeSegment(0, num_z));

    using EXEC_POL =
      RAJA::KernelPolicy<
        RAJA::statement::CudaKernel<
          RAJA::statement::For<0, RAJA::cuda_block_x_loop,          // m
            RAJA::statement::For<1, RAJA::cuda_block_y_loop,        // g
              RAJA::statement::For<3, RAJA::cuda_thread_x_loop,     // z
                RAJA::statement::For<2, RAJA::seq_exec,           // gp
                  RAJA::statement::Lambda<0>
                >
              >
            >
          >
        >
      >;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
      RAJA::kernel_resource<EXEC_POL>(segs, res,
        [=] __device__ (Index_type m, Index_type g, Index_type gp, Index_type z) {
        SCATTERING_BODY;
      });
      RP_CALI_SUBKERNEL_END("SCATTERING_1");

    }
    stopTimer();

  } else {
     getCout() << "\n  SCATTERING : Unknown Cuda variant id = " << vid << std::endl;
  }
}

void SCATTERING::defineCudaVariantTunings()
{
  for (VariantID vid : {Base_CUDA, Lambda_CUDA, RAJA_CUDA}) {
    addVariantTuning<&SCATTERING::runCudaVariant>(vid, "ZGD");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_CUDA
