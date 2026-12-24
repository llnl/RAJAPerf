//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "MASS3DEA_SUMFACT.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_CUDA)

#include "common/CudaDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

// One thread block per element; the threads of the block share each stage's flat index range
template < size_t block_size >
  __launch_bounds__(block_size)
__global__ void Mass3DEASumFact(const Real_ptr B, const Real_ptr D, Real_ptr M)
{
  const Index_type e = blockIdx.x;

  MASS3DEA_SUMFACT_0

  for (Index_type t = threadIdx.x; t < mea_sf::NBB; t += block_size) { MASS3DEA_SUMFACT_IDX_1 MASS3DEA_SUMFACT_1 }
  for (Index_type t = threadIdx.x; t < mea_sf::NDQ; t += block_size) { MASS3DEA_SUMFACT_2 }
  __syncthreads();
  for (Index_type t = threadIdx.x; t < mea_sf::NT1; t += block_size) { MASS3DEA_SUMFACT_IDX_3 MASS3DEA_SUMFACT_3 }
  __syncthreads();
  for (Index_type t = threadIdx.x; t < mea_sf::NT2; t += block_size) { MASS3DEA_SUMFACT_IDX_4 MASS3DEA_SUMFACT_4 }
  __syncthreads();
  for (Index_type t = threadIdx.x; t < mea_sf::NM; t += block_size) { MASS3DEA_SUMFACT_IDX_5 MASS3DEA_SUMFACT_5 }
}

template < size_t block_size >
void MASS3DEA_SUMFACT::runCudaVariantImpl(VariantID vid)
{
  const Index_type run_reps = getRunReps();

  auto res{getCudaResource()};

  MASS3DEA_SUMFACT_DATA_SETUP;

  switch (vid) {

  case Base_CUDA: {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("MASS3DEA_SUMFACT_1");

      constexpr size_t shmem = 0;
      RPlaunchCudaKernel( (Mass3DEASumFact<block_size>),
                          NE, block_size,
                          shmem, res.get_stream(),
                          B, D, M );

      RP_CALI_SUBKERNEL_END("MASS3DEA_SUMFACT_1");

    }
    stopTimer();

    break;
  }

  case RAJA_CUDA: {

    constexpr bool async = true;

    using launch_policy = RAJA::LaunchPolicy<RAJA::cuda_launch_t<async, block_size>>;

    using outer_x = RAJA::LoopPolicy<RAJA::cuda_block_x_direct>;

    using inner_x = RAJA::LoopPolicy<RAJA::cuda_thread_size_x_loop<block_size>>;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("MASS3DEA_SUMFACT_1");

      //clang-format off
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(RAJA::Teams(NE),
                           RAJA::Threads(block_size)),
        [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {

          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {

              MASS3DEA_SUMFACT_0

              RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::NBB),
                [&](Index_type t) { MASS3DEA_SUMFACT_IDX_1 MASS3DEA_SUMFACT_1 });
              RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::NDQ),
                [&](Index_type t) { MASS3DEA_SUMFACT_2 });

              ctx.teamSync();

              RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::NT1),
                [&](Index_type t) { MASS3DEA_SUMFACT_IDX_3 MASS3DEA_SUMFACT_3 });

              ctx.teamSync();

              RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::NT2),
                [&](Index_type t) { MASS3DEA_SUMFACT_IDX_4 MASS3DEA_SUMFACT_4 });

              ctx.teamSync();

              RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::NM),
                [&](Index_type t) { MASS3DEA_SUMFACT_IDX_5 MASS3DEA_SUMFACT_5 });

            } // lambda (e)
          );  // RAJA::loop<outer_x>

        }  // outer lambda (ctx)
      );  // RAJA::launch
      //clang-format on

      RP_CALI_SUBKERNEL_END("MASS3DEA_SUMFACT_1");

    }  // loop over kernel reps
    stopTimer();

    break;
  }

  default: {

    getCout() << "\n MASS3DEA_SUMFACT : Unknown Cuda variant id = " << vid << std::endl;
    break;
  }
  }
}

RAJAPERF_GPU_BLOCK_SIZE_TUNING_DEFINE_BOILERPLATE(MASS3DEA_SUMFACT, Cuda, Base_CUDA, RAJA_CUDA)

} // end namespace apps
} // end namespace rajaperf

#endif // RAJA_ENABLE_CUDA
