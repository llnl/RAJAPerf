//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "SWEEPSUBDOMAIN.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_CUDA)

#include "common/CudaDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

//
// One block per (direction, group) sweep. Threads tile the i-j plane; for
// each tile the block walks the hyperplanes h = i + j + k in order, with a
// barrier between hyperplanes. All threads execute every barrier.
//
__global__ void sweepsubdomain(Real_ptr xcos, Real_ptr ycos, Real_ptr zcos,
                               Real_ptr dx, Real_ptr dy, Real_ptr dz,
                               Real_ptr sigt, Real_ptr rhs,
                               Real_ptr psi, Real_ptr psi_lf,
                               Real_ptr psi_fr, Real_ptr psi_bo,
                               Index_type ni, Index_type nj, Index_type nk,
                               Index_type num_d, Index_type num_g)
{
  const Index_type d = blockIdx.x;
  const Index_type g = blockIdx.y;
  for (Index_type jt = 0; jt < nj; jt += blockDim.y) {
    for (Index_type it = 0; it < ni; it += blockDim.x) {
      const Index_type j = jt + threadIdx.y;
      const Index_type i = it + threadIdx.x;
      for (Index_type h = 0; h < ni + nj + nk; ++h) {
        const Index_type k = h - i - j;
        if (i < ni && j < nj && k >= 0 && k < nk) {
          SWEEPSUBDOMAIN_BODY;
        }
        __syncthreads();
      }
    }
  }
}

template < typename Lambda >
__global__ void sweepsubdomain_lam(Index_type ni, Index_type nj, Index_type nk,
                                   Lambda body)
{
  const Index_type d = blockIdx.x;
  const Index_type g = blockIdx.y;
  for (Index_type jt = 0; jt < nj; jt += blockDim.y) {
    for (Index_type it = 0; it < ni; it += blockDim.x) {
      const Index_type j = jt + threadIdx.y;
      const Index_type i = it + threadIdx.x;
      for (Index_type h = 0; h < ni + nj + nk; ++h) {
        const Index_type k = h - i - j;
        if (i < ni && j < nj && k >= 0 && k < nk) {
          body(d, g, k, j, i);
        }
        __syncthreads();
      }
    }
  }
}

void SWEEPSUBDOMAIN::runCudaVariant(VariantID vid)
{
  const Index_type run_reps = getRunReps();

  auto res{getCudaResource()};

  SWEEPSUBDOMAIN_DATA_SETUP;

  const Index_type bx = std::min(ni, max_gpu_block_size);
  const Index_type by = std::min(nj, max_gpu_block_size / bx);
  setBlockSize(bx * by);

  const dim3 nblocks(num_d, num_g);
  const dim3 nthreads(bx, by);
  constexpr size_t shmem = 0;

  if ( vid == Base_CUDA ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SWEEPSUBDOMAIN_1");
      RPlaunchCudaKernel( sweepsubdomain,
                         nblocks, nthreads,
                         shmem, res.get_stream(),
                         xcos, ycos, zcos, dx, dy, dz, sigt, rhs,
                         psi, psi_lf, psi_fr, psi_bo,
                         ni, nj, nk, num_d, num_g );
      RP_CALI_SUBKERNEL_END("SWEEPSUBDOMAIN_1");

    }
    stopTimer();

  } else if ( vid == Lambda_CUDA ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SWEEPSUBDOMAIN_1");
      auto sweep_lambda = [=] __device__ (Index_type d, Index_type g,
                                          Index_type k, Index_type j,
                                          Index_type i) {
        SWEEPSUBDOMAIN_BODY;
      };

      RPlaunchCudaKernel( (sweepsubdomain_lam<decltype(sweep_lambda)>),
                         nblocks, nthreads,
                         shmem, res.get_stream(),
                         ni, nj, nk, sweep_lambda );
      RP_CALI_SUBKERNEL_END("SWEEPSUBDOMAIN_1");

    }
    stopTimer();

  } else if ( vid == RAJA_CUDA ) {

    auto segs = RAJA::make_tuple(RAJA::RangeSegment(0, num_d),
                                 RAJA::RangeSegment(0, num_g),
                                 RAJA::RangeSegment(0, nk),
                                 RAJA::RangeSegment(0, nj),
                                 RAJA::RangeSegment(0, ni));

    using EXEC_POL =
      RAJA::KernelPolicy<
        RAJA::statement::CudaKernelAsync<
          RAJA::statement::For<0, RAJA::cuda_block_x_loop,                  // d
            RAJA::statement::For<1, RAJA::cuda_block_y_loop,                // g
              RAJA::statement::For<3, RAJA::cuda_thread_y_syncable_loop,    // j
                RAJA::statement::For<4, RAJA::cuda_thread_x_syncable_loop,  // i
                  RAJA::statement::Hyperplane<2, RAJA::seq_exec,          // k
                                              RAJA::ArgList<3, 4>,
                    RAJA::statement::Lambda<0>,
                    RAJA::statement::CudaSyncThreads
                  >
                >
              >
            >
          >
        >
      >;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SWEEPSUBDOMAIN_1");
      RAJA::kernel_resource<EXEC_POL>(segs, res,
        [=] __device__ (Index_type d, Index_type g, Index_type k,
                        Index_type j, Index_type i) {
        SWEEPSUBDOMAIN_BODY;
      });
      RP_CALI_SUBKERNEL_END("SWEEPSUBDOMAIN_1");

    }
    stopTimer();

  } else {
     getCout() << "\n  SWEEPSUBDOMAIN : Unknown Cuda variant id = " << vid << std::endl;
  }
}

void SWEEPSUBDOMAIN::defineCudaVariantTunings()
{
  for (VariantID vid : {Base_CUDA, Lambda_CUDA, RAJA_CUDA}) {
    addVariantTuning<&SWEEPSUBDOMAIN::runCudaVariant>(vid, "ZGD");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_CUDA
