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

#include <iostream>

namespace rajaperf {
namespace apps {

void FORCE3DPA::runOpenMPVariant(VariantID vid)
{
#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();

  FORCE3DPA_DATA_SETUP;

  switch (vid) {

  case Base_OpenMP: {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_1");
      #pragma omp parallel for
      for (Index_type e = 0; e < NE; ++e) {

        FORCE3DPA_0_CPU

        CPU_FOREACH(q, x, fpa::Q1D) {
          CPU_FOREACH(l, y, fpa::Q1D) {
            FORCE3DPA_1
          }
        }
        CPU_FOREACH(lx, x, fpa::L1D) {
          CPU_FOREACH(ly, y, fpa::L1D) {
            CPU_FOREACH(lz, z, fpa::L1D) {
              FORCE3DPA_2
            }
          }
        }
        CPU_FOREACH(lz, z, fpa::L1D) {
          CPU_FOREACH(ly, y, fpa::L1D) {
            CPU_FOREACH(qx, x, fpa::Q1D) {
              FORCE3DPA_3
            }
          }
        }
        CPU_FOREACH(lz, z, fpa::L1D) {
          CPU_FOREACH(qy, y, fpa::Q1D) {
            CPU_FOREACH(qx, x, fpa::Q1D) {
              FORCE3DPA_4
            }
          }
        }
        CPU_FOREACH(qz, z, fpa::Q1D) {
          CPU_FOREACH(qy, y, fpa::Q1D) {
            CPU_FOREACH(qx, x, fpa::Q1D) {
              FORCE3DPA_5
            }
          }
        }
        for (Index_type c = 0; c < 3; ++c) {
          CPU_FOREACH(qz, z, fpa::Q1D) {
            CPU_FOREACH(qy, y, fpa::Q1D) {
              CPU_FOREACH(qx, x, fpa::Q1D) {
                FORCE3DPA_6
              }
            }
          }
          CPU_FOREACH(qz, z, fpa::Q1D) {
            CPU_FOREACH(qy, y, fpa::Q1D) {
              CPU_FOREACH(hx, x, fpa::D1D) {
                FORCE3DPA_7
              }
            }
          }
          CPU_FOREACH(qz, z, fpa::Q1D) {
            CPU_FOREACH(hy, y, fpa::D1D) {
              CPU_FOREACH(hx, x, fpa::D1D) {
                FORCE3DPA_8
              }
            }
          }
          CPU_FOREACH(hz, z, fpa::D1D) {
            CPU_FOREACH(hy, y, fpa::D1D) {
              CPU_FOREACH(hx, x, fpa::D1D) {
                FORCE3DPA_9
              }
            }
          }
        }
        FORCE3DPA_EPS2
        for (Index_type c = 0; c < 3; ++c) {
          CPU_FOREACH(hz, z, fpa::D1D) {
            CPU_FOREACH(hy, y, fpa::D1D) {
              CPU_FOREACH(hx, x, fpa::D1D) {
                FORCE3DPA_10
              }
            }
          }
        }

      } // element loop
      RP_CALI_SUBKERNEL_END("FORCE3DPA_1");

    }
    stopTimer();

    break;
  }

  case RAJA_OpenMP: {

    auto res{getHostResource()};

    using launch_policy = RAJA::LaunchPolicy<RAJA::omp_launch_t>;
    using outer_x = RAJA::LoopPolicy<RAJA::omp_for_exec>;
    using inner_x = RAJA::LoopPolicy<RAJA::seq_exec>;
    using inner_y = RAJA::LoopPolicy<RAJA::seq_exec>;
    using inner_z = RAJA::LoopPolicy<RAJA::seq_exec>;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_1");
      //clang-format off
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(),
        [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {
          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {

              FORCE3DPA_0_CPU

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

            }  // lambda (e)
          );  // RAJA::loop<outer_x>
        }  // outer lambda (ctx)
      );  // RAJA::launch
      //clang-format on
      RP_CALI_SUBKERNEL_END("FORCE3DPA_1");

    }
    stopTimer();

    break;
  }

  default:
    getCout() << "\n FORCE3DPA : Unknown OpenMP variant id = " << vid << std::endl;
  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

void FORCE3DPA::defineOpenMPVariantTunings()
{
  for (VariantID vid : {Base_OpenMP, RAJA_OpenMP}) {
    addVariantTuning<&FORCE3DPA::runOpenMPVariant>(vid, "default");
  }
}

} // end namespace apps
} // end namespace rajaperf
