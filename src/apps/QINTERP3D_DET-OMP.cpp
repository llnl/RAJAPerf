//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "QINTERP3D_DET.hpp"

#include "RAJA/RAJA.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

void QINTERP3D_DET::runOpenMPVariant(VariantID vid)
{
#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();

  QINTERP3D_DET_DATA_SETUP;

  switch (vid) {

  case Base_OpenMP: {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QINTERP3D_DET_1");
      #pragma omp parallel for
      for (Index_type e = 0; e < NE; ++e) {

        QINTERP3D_DET_0_CPU

        CPU_FOREACH(dz, z, qidet::D1D) {
          CPU_FOREACH(dy, y, qidet::D1D) {
            CPU_FOREACH(dx, x, qidet::D1D) {
              QINTERP3D_DET_1
            }
          }
        }
        CPU_FOREACH(d, y, qidet::D1D) {
          CPU_FOREACH(q, x, qidet::Q1D) {
            QINTERP3D_DET_2
          }
        }
        CPU_FOREACH(dz, z, qidet::D1D) {
          CPU_FOREACH(dy, y, qidet::D1D) {
            CPU_FOREACH(qx, x, qidet::Q1D) {
              QINTERP3D_DET_3
            }
          }
        }
        CPU_FOREACH(dz, z, qidet::D1D) {
          CPU_FOREACH(qy, y, qidet::Q1D) {
            CPU_FOREACH(qx, x, qidet::Q1D) {
              QINTERP3D_DET_4
            }
          }
        }
        CPU_FOREACH(qz, z, qidet::Q1D) {
          CPU_FOREACH(qy, y, qidet::Q1D) {
            CPU_FOREACH(qx, x, qidet::Q1D) {
              QINTERP3D_DET_5
            }
          }
        }
        CPU_FOREACH(qz, z, qidet::Q1D) {
          CPU_FOREACH(qy, y, qidet::Q1D) {
            CPU_FOREACH(qx, x, qidet::Q1D) {
              QINTERP3D_DET_6
            }
          }
        }

      } // element loop
      RP_CALI_SUBKERNEL_END("QINTERP3D_DET_1");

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

      RP_CALI_SUBKERNEL_BEGIN("QINTERP3D_DET_1");
      //clang-format off
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(),
        [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {
          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {

              QINTERP3D_DET_0_CPU

              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qidet::D1D),
                [&](Index_type dz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qidet::D1D),
                    [&](Index_type dy) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qidet::D1D),
                        [&](Index_type dx) {
                          QINTERP3D_DET_1
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, 1),
                [&](Index_type) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qidet::D1D),
                    [&](Index_type d) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qidet::Q1D),
                        [&](Index_type q) {
                          QINTERP3D_DET_2
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qidet::D1D),
                [&](Index_type dz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qidet::D1D),
                    [&](Index_type dy) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qidet::Q1D),
                        [&](Index_type qx) {
                          QINTERP3D_DET_3
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qidet::D1D),
                [&](Index_type dz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qidet::Q1D),
                    [&](Index_type qy) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qidet::Q1D),
                        [&](Index_type qx) {
                          QINTERP3D_DET_4
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qidet::Q1D),
                [&](Index_type qz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qidet::Q1D),
                    [&](Index_type qy) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qidet::Q1D),
                        [&](Index_type qx) {
                          QINTERP3D_DET_5
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qidet::Q1D),
                [&](Index_type qz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qidet::Q1D),
                    [&](Index_type qy) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qidet::Q1D),
                        [&](Index_type qx) {
                          QINTERP3D_DET_6
                        });
                    });
                });

            }  // lambda (e)
          );  // RAJA::loop<outer_x>
        }  // outer lambda (ctx)
      );  // RAJA::launch
      //clang-format on
      RP_CALI_SUBKERNEL_END("QINTERP3D_DET_1");

    }
    stopTimer();

    break;
  }

  default:
    getCout() << "\n QINTERP3D_DET : Unknown OpenMP variant id = " << vid << std::endl;
  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

void QINTERP3D_DET::defineOpenMPVariantTunings()
{
  for (VariantID vid : {Base_OpenMP, RAJA_OpenMP}) {
    addVariantTuning<&QINTERP3D_DET::runOpenMPVariant>(vid, "default");
  }
}

} // end namespace apps
} // end namespace rajaperf
