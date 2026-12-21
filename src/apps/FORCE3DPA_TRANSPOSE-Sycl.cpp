//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "FORCE3DPA_TRANSPOSE.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_SYCL)

#include "common/SyclDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

template < size_t work_group_size >
void FORCE3DPA_TRANSPOSE::runSyclVariantImpl(VariantID vid)
{
  setBlockSize(work_group_size);

  const Index_type run_reps = getRunReps();

  auto res{getSyclResource()};
  auto qu = res.get_queue();

  FORCE3DPA_TRANSPOSE_DATA_SETUP;

  switch (vid) {

  case Base_SYCL: {

    const ::sycl::range<3> workGroupSize(fpat::Q1D, fpat::Q1D, fpat::Q1D);
    const ::sycl::range<3> gridSize(fpat::Q1D * NE, fpat::Q1D, fpat::Q1D);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_TRANSPOSE_1");
      qu.submit([&](::sycl::handler &h) {

        auto smem_vec = ::sycl::local_accessor<FORCE3DPA_TRANSPOSE_SharedMem, 1>(::sycl::range<1>(1), h);

        h.parallel_for(::sycl::nd_range<3>(gridSize, workGroupSize),
                       [=](::sycl::nd_item<3> itm) {

          const Index_type e = itm.get_group(0);

          FORCE3DPA_TRANSPOSE_SharedMem &smem = smem_vec[0];
          FORCE3DPA_TRANSPOSE_0_SYCL(smem)

          if (itm.get_local_id(0) == 0) {
            for (Index_type q = itm.get_local_id(2); q < fpat::Q1D; q += fpat::Q1D) {
              for (Index_type h = itm.get_local_id(1); h < fpat::Q1D; h += fpat::Q1D) {
                FORCE3DPA_TRANSPOSE_1
              }
            }
          }
          itm.barrier(::sycl::access::fence_space::local_space);
          for (Index_type qz = itm.get_local_id(0); qz < fpat::Q1D; qz += fpat::Q1D) {
            for (Index_type qy = itm.get_local_id(1); qy < fpat::Q1D; qy += fpat::Q1D) {
              for (Index_type qx = itm.get_local_id(2); qx < fpat::Q1D; qx += fpat::Q1D) {
                FORCE3DPA_TRANSPOSE_2
              }
            }
          }
          itm.barrier(::sycl::access::fence_space::local_space);
          for (Index_type c = 0; c < 3; ++c) {
            for (Index_type dx = itm.get_local_id(2); dx < fpat::D1D; dx += fpat::Q1D) {
              for (Index_type dy = itm.get_local_id(1); dy < fpat::D1D; dy += fpat::Q1D) {
                for (Index_type dz = itm.get_local_id(0); dz < fpat::D1D; dz += fpat::Q1D) {
                  FORCE3DPA_TRANSPOSE_3
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
            for (Index_type dz = itm.get_local_id(0); dz < fpat::D1D; dz += fpat::Q1D) {
              for (Index_type dy = itm.get_local_id(1); dy < fpat::D1D; dy += fpat::Q1D) {
                for (Index_type qx = itm.get_local_id(2); qx < fpat::Q1D; qx += fpat::Q1D) {
                  FORCE3DPA_TRANSPOSE_4
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
            for (Index_type dz = itm.get_local_id(0); dz < fpat::D1D; dz += fpat::Q1D) {
              for (Index_type qy = itm.get_local_id(1); qy < fpat::Q1D; qy += fpat::Q1D) {
                for (Index_type qx = itm.get_local_id(2); qx < fpat::Q1D; qx += fpat::Q1D) {
                  FORCE3DPA_TRANSPOSE_5
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
            for (Index_type qz = itm.get_local_id(0); qz < fpat::Q1D; qz += fpat::Q1D) {
              for (Index_type qy = itm.get_local_id(1); qy < fpat::Q1D; qy += fpat::Q1D) {
                for (Index_type qx = itm.get_local_id(2); qx < fpat::Q1D; qx += fpat::Q1D) {
                  FORCE3DPA_TRANSPOSE_6
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
            for (Index_type qz = itm.get_local_id(0); qz < fpat::Q1D; qz += fpat::Q1D) {
              for (Index_type qy = itm.get_local_id(1); qy < fpat::Q1D; qy += fpat::Q1D) {
                for (Index_type qx = itm.get_local_id(2); qx < fpat::Q1D; qx += fpat::Q1D) {
                  FORCE3DPA_TRANSPOSE_7
                }
              }
            }
            itm.barrier(::sycl::access::fence_space::local_space);
          }
          itm.barrier(::sycl::access::fence_space::local_space);
          for (Index_type qz = itm.get_local_id(0); qz < fpat::Q1D; qz += fpat::Q1D) {
            for (Index_type qy = itm.get_local_id(1); qy < fpat::Q1D; qy += fpat::Q1D) {
              for (Index_type lx = itm.get_local_id(2); lx < fpat::L1D; lx += fpat::Q1D) {
                FORCE3DPA_TRANSPOSE_8
              }
            }
          }
          itm.barrier(::sycl::access::fence_space::local_space);
          for (Index_type qz = itm.get_local_id(0); qz < fpat::Q1D; qz += fpat::Q1D) {
            for (Index_type ly = itm.get_local_id(1); ly < fpat::L1D; ly += fpat::Q1D) {
              for (Index_type lx = itm.get_local_id(2); lx < fpat::L1D; lx += fpat::Q1D) {
                FORCE3DPA_TRANSPOSE_9
              }
            }
          }
          itm.barrier(::sycl::access::fence_space::local_space);
          for (Index_type lz = itm.get_local_id(0); lz < fpat::L1D; lz += fpat::Q1D) {
            for (Index_type ly = itm.get_local_id(1); ly < fpat::L1D; ly += fpat::Q1D) {
              for (Index_type lx = itm.get_local_id(2); lx < fpat::L1D; lx += fpat::Q1D) {
                FORCE3DPA_TRANSPOSE_10
              }
            }
          }
          itm.barrier(::sycl::access::fence_space::local_space);
        });
      });
      RP_CALI_SUBKERNEL_END("FORCE3DPA_TRANSPOSE_1");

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

    const size_t shmem = sizeof(FORCE3DPA_TRANSPOSE_SharedMem);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_TRANSPOSE_1");
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(RAJA::Teams(NE),
                           RAJA::Threads(fpat::Q1D, fpat::Q1D, fpat::Q1D), shmem),
        [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {
          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {

              FORCE3DPA_TRANSPOSE_SharedMem &smem = *ctx.getSharedMemory<FORCE3DPA_TRANSPOSE_SharedMem>(1);
              FORCE3DPA_TRANSPOSE_0_SYCL(smem)

              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, 1),
                [&](Index_type) {
                  RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                    [&](Index_type q) {
                      RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                        [&](Index_type h) {
                          FORCE3DPA_TRANSPOSE_1
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                [&](Index_type qz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                    [&](Index_type qy) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                        [&](Index_type qx) {
                          FORCE3DPA_TRANSPOSE_2
                        });
                    });
                });
              ctx.teamSync();
              for (Index_type c = 0; c < 3; ++c) {
                RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpat::D1D),
                  [&](Index_type dx) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpat::D1D),
                      [&](Index_type dy) {
                        RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpat::D1D),
                          [&](Index_type dz) {
                            FORCE3DPA_TRANSPOSE_3
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpat::D1D),
                  [&](Index_type dz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpat::D1D),
                      [&](Index_type dy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                          [&](Index_type qx) {
                            FORCE3DPA_TRANSPOSE_4
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpat::D1D),
                  [&](Index_type dz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                          [&](Index_type qx) {
                            FORCE3DPA_TRANSPOSE_5
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                  [&](Index_type qz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                          [&](Index_type qx) {
                            FORCE3DPA_TRANSPOSE_6
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                  [&](Index_type qz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                          [&](Index_type qx) {
                            FORCE3DPA_TRANSPOSE_7
                          });
                      });
                  });
                ctx.teamSync();
              }
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                [&](Index_type qz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                    [&](Index_type qy) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpat::L1D),
                        [&](Index_type lx) {
                          FORCE3DPA_TRANSPOSE_8
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpat::Q1D),
                [&](Index_type qz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpat::L1D),
                    [&](Index_type ly) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpat::L1D),
                        [&](Index_type lx) {
                          FORCE3DPA_TRANSPOSE_9
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpat::L1D),
                [&](Index_type lz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpat::L1D),
                    [&](Index_type ly) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpat::L1D),
                        [&](Index_type lx) {
                          FORCE3DPA_TRANSPOSE_10
                        });
                    });
                });
              ctx.teamSync();

              ctx.releaseSharedMemory();
            }  // lambda (e)
          );  // RAJA::loop<outer_x>
        }  // outer lambda (ctx)
      );  // RAJA::launch
      RP_CALI_SUBKERNEL_END("FORCE3DPA_TRANSPOSE_1");

    }
    stopTimer();

    break;
  }

  default: {
    getCout() << "\n FORCE3DPA_TRANSPOSE : Unknown Sycl variant id = " << vid << std::endl;
    break;
  }
  }
}

void FORCE3DPA_TRANSPOSE::defineSyclVariantTunings()
{
  for (VariantID vid : {Base_SYCL, RAJA_SYCL}) {
    addVariantTuning<&FORCE3DPA_TRANSPOSE::runSyclVariantImpl<default_gpu_block_size>>(vid, "default");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif // RAJA_ENABLE_SYCL
