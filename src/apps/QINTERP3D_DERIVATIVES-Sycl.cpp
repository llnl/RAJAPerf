//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "QINTERP3D_DERIVATIVES.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_SYCL)

#include "common/SyclDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

template < size_t work_group_size, bool byvdim >
void QINTERP3D_DERIVATIVES::runSyclVariantImpl(VariantID vid)
{
  setBlockSize(work_group_size);

  const Index_type run_reps = getRunReps();

  auto res{getSyclResource()};
  auto qu = res.get_queue();

  QINTERP3D_DERIVATIVES_DATA_SETUP;

  switch (vid) {

  case Base_SYCL: {

    const ::sycl::range<3> workGroupSize(qid::Q1D, qid::Q1D, qid::Q1D);
    const ::sycl::range<3> gridSize(qid::Q1D * NE, qid::Q1D, qid::Q1D);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QINTERP3D_DERIVATIVES_1");
      qu.submit([&](::sycl::handler &h) {

        auto smem_vec = ::sycl::local_accessor<QINTERP3D_DERIVATIVES_SharedMem, 1>(::sycl::range<1>(1), h);

        h.parallel_for(::sycl::nd_range<3>(gridSize, workGroupSize),
                       [=](::sycl::nd_item<3> itm) {

          const Index_type e = itm.get_group(0);

          QINTERP3D_DERIVATIVES_SharedMem &smem = smem_vec[0];
          QINTERP3D_DERIVATIVES_0_SYCL(smem)

          if (itm.get_local_id(0) == 0) {
            for (Index_type d = itm.get_local_id(1); d < qid::D1D; d += qid::Q1D) {
              for (Index_type q = itm.get_local_id(2); q < qid::Q1D; q += qid::Q1D) {
                QINTERP3D_DERIVATIVES_1
              }
            }
          }
          itm.barrier(::sycl::access::fence_space::local_space);
          for (Index_type c = 0; c < qid::VDIM; ++c) {
            for (Index_type dz = itm.get_local_id(0); dz < qid::D1D; dz += qid::Q1D) {
              for (Index_type dy = itm.get_local_id(1); dy < qid::D1D; dy += qid::Q1D) {
                for (Index_type dx = itm.get_local_id(2); dx < qid::D1D; dx += qid::Q1D) {
                  QINTERP3D_DERIVATIVES_2
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
            for (Index_type dz = itm.get_local_id(0); dz < qid::D1D; dz += qid::Q1D) {
              for (Index_type dy = itm.get_local_id(1); dy < qid::D1D; dy += qid::Q1D) {
                for (Index_type qx = itm.get_local_id(2); qx < qid::Q1D; qx += qid::Q1D) {
                  QINTERP3D_DERIVATIVES_3
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
            for (Index_type dz = itm.get_local_id(0); dz < qid::D1D; dz += qid::Q1D) {
              for (Index_type qy = itm.get_local_id(1); qy < qid::Q1D; qy += qid::Q1D) {
                for (Index_type qx = itm.get_local_id(2); qx < qid::Q1D; qx += qid::Q1D) {
                  QINTERP3D_DERIVATIVES_4
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
            for (Index_type qz = itm.get_local_id(0); qz < qid::Q1D; qz += qid::Q1D) {
              for (Index_type qy = itm.get_local_id(1); qy < qid::Q1D; qy += qid::Q1D) {
                for (Index_type qx = itm.get_local_id(2); qx < qid::Q1D; qx += qid::Q1D) {
                  QINTERP3D_DERIVATIVES_5
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
          }
        });
      });
      RP_CALI_SUBKERNEL_END("QINTERP3D_DERIVATIVES_1");

    }
    stopTimer();

    break;
  }

  case RAJA_SYCL: {

    constexpr bool async = true;

    using launch_policy = RAJA::LaunchPolicy<RAJA::sycl_launch_t<async>>;
    using outer_x = RAJA::LoopPolicy<RAJA::sycl_group_0_direct>;
    using inner_x = RAJA::LoopPolicy<RAJA::sycl_local_2_loop>;
    using inner_y = RAJA::LoopPolicy<RAJA::sycl_local_1_loop>;
    using inner_z = RAJA::LoopPolicy<RAJA::sycl_local_0_loop>;

    const size_t shmem = sizeof(QINTERP3D_DERIVATIVES_SharedMem);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QINTERP3D_DERIVATIVES_1");
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(RAJA::Teams(NE),
                           RAJA::Threads(qid::Q1D, qid::Q1D, qid::Q1D), shmem),
        [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {
          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {

              QINTERP3D_DERIVATIVES_SharedMem &smem = *ctx.getSharedMemory<QINTERP3D_DERIVATIVES_SharedMem>(1);
              QINTERP3D_DERIVATIVES_0_SYCL(smem)

              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, 1),
                [&](Index_type) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qid::D1D),
                    [&](Index_type d) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qid::Q1D),
                        [&](Index_type q) {
                          QINTERP3D_DERIVATIVES_1
                        });
                    });
                });
              ctx.teamSync();
              for (Index_type c = 0; c < qid::VDIM; ++c) {
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qid::D1D),
                  [&](Index_type dz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qid::D1D),
                      [&](Index_type dy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qid::D1D),
                          [&](Index_type dx) {
                            QINTERP3D_DERIVATIVES_2
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qid::D1D),
                  [&](Index_type dz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qid::D1D),
                      [&](Index_type dy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qid::Q1D),
                          [&](Index_type qx) {
                            QINTERP3D_DERIVATIVES_3
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qid::D1D),
                  [&](Index_type dz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qid::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qid::Q1D),
                          [&](Index_type qx) {
                            QINTERP3D_DERIVATIVES_4
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qid::Q1D),
                  [&](Index_type qz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qid::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qid::Q1D),
                          [&](Index_type qx) {
                            QINTERP3D_DERIVATIVES_5
                          });
                      });
                  });
                ctx.teamSync();
              }

              ctx.releaseSharedMemory();
            }  // lambda (e)
          );  // RAJA::loop<outer_x>
        }  // outer lambda (ctx)
      );  // RAJA::launch
      RP_CALI_SUBKERNEL_END("QINTERP3D_DERIVATIVES_1");

    }
    stopTimer();

    break;
  }

  default: {
    getCout() << "\n QINTERP3D_DERIVATIVES : Unknown Sycl variant id = " << vid << std::endl;
    break;
  }
  }
}

void QINTERP3D_DERIVATIVES::defineSyclVariantTunings()
{
  for (VariantID vid : {Base_SYCL, RAJA_SYCL}) {
    addVariantTuning<&QINTERP3D_DERIVATIVES::runSyclVariantImpl<default_gpu_block_size, false>>(vid, "byNODES");
    addVariantTuning<&QINTERP3D_DERIVATIVES::runSyclVariantImpl<default_gpu_block_size, true>>(vid, "byVDIM");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif // RAJA_ENABLE_SYCL
