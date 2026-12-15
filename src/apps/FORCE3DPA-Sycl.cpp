//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "FORCE3DPA.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_SYCL)

#include "common/SyclDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

template < size_t work_group_size >
void FORCE3DPA::runSyclVariantImpl(VariantID vid)
{
  setBlockSize(work_group_size);

  const Index_type run_reps = getRunReps();

  auto res{getSyclResource()};
  auto qu = res.get_queue();

  FORCE3DPA_DATA_SETUP;

  switch (vid) {

  case Base_SYCL: {

    const ::sycl::range<3> workGroupSize(fpa::Q1D, fpa::Q1D, fpa::Q1D);
    const ::sycl::range<3> gridSize(fpa::Q1D * NE, fpa::Q1D, fpa::Q1D);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_1");
      qu.submit([&](::sycl::handler &h) {

        auto smem_vec = ::sycl::local_accessor<FORCE3DPA_SharedMem, 1>(::sycl::range<1>(1), h);

        h.parallel_for(::sycl::nd_range<3>(gridSize, workGroupSize),
                       [=](::sycl::nd_item<3> itm) {

          const Index_type e = itm.get_group(0);

          FORCE3DPA_SharedMem &smem = smem_vec[0];
          FORCE3DPA_0_SYCL(smem)

          if (itm.get_local_id(0) == 0) {
            for (Index_type q = itm.get_local_id(2); q < fpa::Q1D; q += fpa::Q1D) {
              for (Index_type l = itm.get_local_id(1); l < fpa::Q1D; l += fpa::Q1D) {
                FORCE3DPA_1
              }
            }
          }
          itm.barrier(::sycl::access::fence_space::local_space);
          for (Index_type lx = itm.get_local_id(2); lx < fpa::L1D; lx += fpa::Q1D) {
            for (Index_type ly = itm.get_local_id(1); ly < fpa::L1D; ly += fpa::Q1D) {
              for (Index_type lz = itm.get_local_id(0); lz < fpa::L1D; lz += fpa::Q1D) {
                FORCE3DPA_2
              }
            }
          }
          itm.barrier(::sycl::access::fence_space::local_space);
          for (Index_type lz = itm.get_local_id(0); lz < fpa::L1D; lz += fpa::Q1D) {
            for (Index_type ly = itm.get_local_id(1); ly < fpa::L1D; ly += fpa::Q1D) {
              for (Index_type qx = itm.get_local_id(2); qx < fpa::Q1D; qx += fpa::Q1D) {
                FORCE3DPA_3
              }
            }
          }
          itm.barrier(::sycl::access::fence_space::local_space);
          for (Index_type lz = itm.get_local_id(0); lz < fpa::L1D; lz += fpa::Q1D) {
            for (Index_type qy = itm.get_local_id(1); qy < fpa::Q1D; qy += fpa::Q1D) {
              for (Index_type qx = itm.get_local_id(2); qx < fpa::Q1D; qx += fpa::Q1D) {
                FORCE3DPA_4
              }
            }
          }
          itm.barrier(::sycl::access::fence_space::local_space);
          for (Index_type qz = itm.get_local_id(0); qz < fpa::Q1D; qz += fpa::Q1D) {
            for (Index_type qy = itm.get_local_id(1); qy < fpa::Q1D; qy += fpa::Q1D) {
              for (Index_type qx = itm.get_local_id(2); qx < fpa::Q1D; qx += fpa::Q1D) {
                FORCE3DPA_5
              }
            }
          }
          itm.barrier(::sycl::access::fence_space::local_space);
          for (Index_type c = 0; c < 3; ++c) {
            for (Index_type qz = itm.get_local_id(0); qz < fpa::Q1D; qz += fpa::Q1D) {
              for (Index_type qy = itm.get_local_id(1); qy < fpa::Q1D; qy += fpa::Q1D) {
                for (Index_type qx = itm.get_local_id(2); qx < fpa::Q1D; qx += fpa::Q1D) {
                  FORCE3DPA_6
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
            for (Index_type qz = itm.get_local_id(0); qz < fpa::Q1D; qz += fpa::Q1D) {
              for (Index_type qy = itm.get_local_id(1); qy < fpa::Q1D; qy += fpa::Q1D) {
                for (Index_type hx = itm.get_local_id(2); hx < fpa::D1D; hx += fpa::Q1D) {
                  FORCE3DPA_7
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
            for (Index_type qz = itm.get_local_id(0); qz < fpa::Q1D; qz += fpa::Q1D) {
              for (Index_type hy = itm.get_local_id(1); hy < fpa::D1D; hy += fpa::Q1D) {
                for (Index_type hx = itm.get_local_id(2); hx < fpa::D1D; hx += fpa::Q1D) {
                  FORCE3DPA_8
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
            for (Index_type hz = itm.get_local_id(0); hz < fpa::D1D; hz += fpa::Q1D) {
              for (Index_type hy = itm.get_local_id(1); hy < fpa::D1D; hy += fpa::Q1D) {
                for (Index_type hx = itm.get_local_id(2); hx < fpa::D1D; hx += fpa::Q1D) {
                  FORCE3DPA_9
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
          }
          FORCE3DPA_EPS2
          for (Index_type c = 0; c < 3; ++c) {
            for (Index_type hz = itm.get_local_id(0); hz < fpa::D1D; hz += fpa::Q1D) {
              for (Index_type hy = itm.get_local_id(1); hy < fpa::D1D; hy += fpa::Q1D) {
                for (Index_type hx = itm.get_local_id(2); hx < fpa::D1D; hx += fpa::Q1D) {
                  FORCE3DPA_10
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
          }
        });
      });
      RP_CALI_SUBKERNEL_END("FORCE3DPA_1");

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

    const size_t shmem = sizeof(FORCE3DPA_SharedMem);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_1");
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(RAJA::Teams(NE),
                           RAJA::Threads(fpa::Q1D, fpa::Q1D, fpa::Q1D), shmem),
        [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {
          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {

              FORCE3DPA_SharedMem &smem = *ctx.getSharedMemory<FORCE3DPA_SharedMem>(1);
              FORCE3DPA_0_SYCL(smem)

              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, 1),
                [&](Index_type) {
                  RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                    [&](Index_type q) {
                      RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                        [&](Index_type l) {
                          FORCE3DPA_1
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                [&](Index_type lx) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                    [&](Index_type ly) {
                      RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                        [&](Index_type lz) {
                          FORCE3DPA_2
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                [&](Index_type lz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                    [&](Index_type ly) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                        [&](Index_type qx) {
                          FORCE3DPA_3
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                [&](Index_type lz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                    [&](Index_type qy) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                        [&](Index_type qx) {
                          FORCE3DPA_4
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                [&](Index_type qz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                    [&](Index_type qy) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                        [&](Index_type qx) {
                          FORCE3DPA_5
                        });
                    });
                });
              ctx.teamSync();
              for (Index_type c = 0; c < 3; ++c) {
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                  [&](Index_type qz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                          [&](Index_type qx) {
                            FORCE3DPA_6
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                  [&](Index_type qz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                          [&](Index_type hx) {
                            FORCE3DPA_7
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                  [&](Index_type qz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                      [&](Index_type hy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                          [&](Index_type hx) {
                            FORCE3DPA_8
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                  [&](Index_type hz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                      [&](Index_type hy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                          [&](Index_type hx) {
                            FORCE3DPA_9
                          });
                      });
                  });
                ctx.teamSync();
              }
              FORCE3DPA_EPS2
              for (Index_type c = 0; c < 3; ++c) {
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                  [&](Index_type hz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                      [&](Index_type hy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                          [&](Index_type hx) {
                            FORCE3DPA_10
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
      RP_CALI_SUBKERNEL_END("FORCE3DPA_1");

    }
    stopTimer();

    break;
  }

  default: {
    getCout() << "\n FORCE3DPA : Unknown Sycl variant id = " << vid << std::endl;
    break;
  }
  }
}

void FORCE3DPA::defineSyclVariantTunings()
{
  for (VariantID vid : {Base_SYCL, RAJA_SYCL}) {
    addVariantTuning<&FORCE3DPA::runSyclVariantImpl<default_gpu_block_size>>(vid, "default");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif // RAJA_ENABLE_SYCL
