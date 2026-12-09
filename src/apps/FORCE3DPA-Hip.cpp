//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "FORCE3DPA.hpp"
#if defined(RAJA_ENABLE_HIP)
#include "common/HipDataUtils.hpp"
#include <iostream>
namespace rajaperf {
namespace apps {
struct ForceHIPContext {
  Index_type tx, ty, tz, stride;
  __device__ void sync() const { __syncthreads(); }
};
struct ForceRAJAContext {
  Index_type tx, ty, tz, stride;
  RAJA::LaunchContext ctx;
  RAJA_HOST_DEVICE void sync() { ctx.teamSync(); }
};
template <bool transpose>
__launch_bounds__(fpa::Q1D *fpa::Q1D *fpa::Q1D) __global__
    void Force3DPA(Index_type NE, Real_ptr BL, Real_ptr BH, Real_ptr GH,
                   Real_ptr S, Real_ptr X, Real_ptr Y) {
  const Index_type e = blockIdx.x;
  ForceHIPContext ctx{Index_type(threadIdx.x), Index_type(threadIdx.y),
                      Index_type(threadIdx.z), fpa::Q1D};
  if constexpr (transpose) {
    __shared__ fpa::TransposeScratch scratch;
    fpa::applyTranspose(ctx, scratch, e, NE, BL, BH, GH, S, X, Y);
  } else {
    __shared__ fpa::ForwardScratch scratch;
    fpa::applyForward(ctx, scratch, e, NE, BL, BH, GH, S, X, Y);
  }
}
void FORCE3DPA::runHipVariant(VariantID vid) {
  constexpr Index_type Q = fpa::Q1D;
  constexpr size_t block_size = Q * Q * Q;
  setBlockSize(block_size);
  const Index_type NE = m_NE, run_reps = getRunReps();
  const Real_ptr BL = m_BL, BH = m_BH, GH = m_GH, S = m_S, X = m_X, Y = m_Y;
  auto res = getHipResource();
  if (vid == Base_HIP) {
    startTimer();
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {
      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_1");
      if (m_transpose) {
        RPlaunchHipKernel((Force3DPA<true>), NE, dim3(Q, Q, Q), 0,
                          res.get_stream(), NE, BL, BH, GH, S, X, Y);
      } else {
        RPlaunchHipKernel((Force3DPA<false>), NE, dim3(Q, Q, Q), 0,
                          res.get_stream(), NE, BL, BH, GH, S, X, Y);
      }
      RP_CALI_SUBKERNEL_END("FORCE3DPA_1");
    }
    stopTimer();
  } else if (vid == RAJA_HIP) {
    using launch = RAJA::LaunchPolicy<RAJA::hip_launch_t<true, block_size>>;
    using outer = RAJA::LoopPolicy<RAJA::hip_block_x_direct>;
    using inner_x = RAJA::LoopPolicy<RAJA::hip_thread_size_x_direct<Q>>;
    using inner_y = RAJA::LoopPolicy<RAJA::hip_thread_size_y_direct<Q>>;
    using inner_z = RAJA::LoopPolicy<RAJA::hip_thread_size_z_direct<Q>>;
    const bool transpose = m_transpose;
    startTimer();
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {
      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_1");
      RAJA::launch<launch>(
          res, RAJA::LaunchParams(RAJA::Teams(NE), RAJA::Threads(Q, Q, Q)),
          [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {
            RAJA::loop<outer>(ctx, RAJA::range(NE), [&](Index_type e) {
              union Scratch {
                fpa::ForwardScratch forward;
                fpa::TransposeScratch transpose;
              };
              __shared__ Scratch scratch;
              RAJA::loop<inner_z>(ctx, RAJA::range(Q), [&](Index_type tz) {
                RAJA::loop<inner_y>(ctx, RAJA::range(Q), [&](Index_type ty) {
                  RAJA::loop<inner_x>(ctx, RAJA::range(Q), [&](Index_type tx) {
                    ForceRAJAContext thread{tx, ty, tz, Q, ctx};
                    if (transpose) {
                      fpa::applyTranspose(thread, scratch.transpose, e, NE, BL,
                                          BH, GH, S, X, Y);
                    } else {
                      fpa::applyForward(thread, scratch.forward, e, NE, BL, BH,
                                        GH, S, X, Y);
                    }
                  });
                });
              });
            });
          });
      RP_CALI_SUBKERNEL_END("FORCE3DPA_1");
    }
    stopTimer();
  } else {
    getCout() << "Unknown FORCE3DPA HIP variant: " << vid << std::endl;
  }
}
RAJAPERF_DEFAULT_TUNING_DEFINE_BOILERPLATE(FORCE3DPA, Hip, Base_HIP, RAJA_HIP)
} // namespace apps
} // namespace rajaperf
#endif
