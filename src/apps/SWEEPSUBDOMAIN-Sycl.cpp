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

#if defined(RAJA_ENABLE_SYCL)

#include "common/SyclDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

void SWEEPSUBDOMAIN::runSyclVariant(VariantID vid)
{
  const Index_type run_reps = getRunReps();

  auto res{getSyclResource()};
  auto qu = res.get_queue();

  SWEEPSUBDOMAIN_DATA_SETUP;

  const Index_type bx = std::min(ni, max_gpu_block_size);
  const Index_type by = std::min(nj, max_gpu_block_size / bx);
  setBlockSize(bx * by);

  if ( vid == Base_SYCL ) {

    // One work-group per (direction, group) sweep; work-items tile the i-j
    // plane and walk the hyperplanes in order with a barrier between them.
    const ::sycl::range<3> global_size(num_d, num_g * by, bx);
    const ::sycl::range<3> wg_size(1, by, bx);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SWEEPSUBDOMAIN_1");
      qu.submit([&] (::sycl::handler& h) {
        h.parallel_for(::sycl::nd_range<3>(global_size, wg_size),
                       [=] (::sycl::nd_item<3> item) {
          const Index_type d = item.get_group(0);
          const Index_type g = item.get_group(1);
          for (Index_type jt = 0; jt < nj; jt += by) {
            for (Index_type it = 0; it < ni; it += bx) {
              const Index_type j = jt + item.get_local_id(1);
              const Index_type i = it + item.get_local_id(2);
              for (Index_type hp = 0; hp < ni + nj + nk; ++hp) {
                const Index_type k = hp - i - j;
                if (i < ni && j < nj && k >= 0 && k < nk) {
                  SWEEPSUBDOMAIN_BODY;
                }
                item.barrier(::sycl::access::fence_space::global_and_local);
              }
            }
          }
        });
      });
      RP_CALI_SUBKERNEL_END("SWEEPSUBDOMAIN_1");

    }
    stopTimer();

  } else if ( vid == RAJA_SYCL ) {

    // RAJA::kernel has no SYCL Hyperplane statement; use RAJA::launch with
    // team barriers between hyperplanes, matching the Base_SYCL schedule.
    using launch_policy = RAJA::LaunchPolicy<RAJA::sycl_launch_t<true /*async*/>>;
    using outer_d = RAJA::LoopPolicy<RAJA::sycl_group_0_direct>;
    using outer_g = RAJA::LoopPolicy<RAJA::sycl_group_1_direct>;
    using inner_j = RAJA::LoopPolicy<RAJA::sycl_local_1_direct>;
    using inner_i = RAJA::LoopPolicy<RAJA::sycl_local_2_direct>;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SWEEPSUBDOMAIN_1");
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(RAJA::Teams(num_d, num_g, 1),
                           RAJA::Threads(1, by, bx)),
        [=] (RAJA::LaunchContext ctx) {
          RAJA::loop<outer_d>(ctx, RAJA::RangeSegment(0, num_d), [&](Index_type d) {
            RAJA::loop<outer_g>(ctx, RAJA::RangeSegment(0, num_g), [&](Index_type g) {
              for (Index_type jt = 0; jt < nj; jt += by) {
                for (Index_type it = 0; it < ni; it += bx) {
                  for (Index_type hp = 0; hp < ni + nj + nk; ++hp) {
                    RAJA::loop<inner_j>(ctx, RAJA::RangeSegment(0, by), [&](Index_type tj) {
                      RAJA::loop<inner_i>(ctx, RAJA::RangeSegment(0, bx), [&](Index_type ti) {
                        const Index_type j = jt + tj;
                        const Index_type i = it + ti;
                        const Index_type k = hp - i - j;
                        if (i < ni && j < nj && k >= 0 && k < nk) {
                          SWEEPSUBDOMAIN_BODY;
                        }
                      });
                    });
                    ctx.teamSync();
                  }
                }
              }
            });
          });
        });
      RP_CALI_SUBKERNEL_END("SWEEPSUBDOMAIN_1");

    }
    stopTimer();

  } else {
     getCout() << "\n  SWEEPSUBDOMAIN : Unknown Sycl variant id = " << vid << std::endl;
  }
}

void SWEEPSUBDOMAIN::defineSyclVariantTunings()
{
  for (VariantID vid : {Base_SYCL, RAJA_SYCL}) {
    addVariantTuning<&SWEEPSUBDOMAIN::runSyclVariant>(vid, "ZGD");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_SYCL
