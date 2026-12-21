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

#include <iostream>

namespace rajaperf {
namespace apps {

void FORCE3DPA_TRANSPOSE::runSeqVariant(VariantID vid)
{
  const Index_type run_reps = getRunReps();

  FORCE3DPA_TRANSPOSE_DATA_SETUP;

  switch (vid) {

  case Base_Seq: {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_TRANSPOSE_1");
      for (Index_type e = 0; e < NE; ++e) {

        FORCE3DPA_TRANSPOSE_0_CPU

        CPU_FOREACH(q, x, fpat::Q1D) {
          CPU_FOREACH(h, y, fpat::Q1D) {
            FORCE3DPA_TRANSPOSE_1
          }
        }
        CPU_FOREACH(qz, z, fpat::Q1D) {
          CPU_FOREACH(qy, y, fpat::Q1D) {
            CPU_FOREACH(qx, x, fpat::Q1D) {
              FORCE3DPA_TRANSPOSE_2
            }
          }
        }
        for (Index_type c = 0; c < 3; ++c) {
          CPU_FOREACH(dx, x, fpat::D1D) {
            CPU_FOREACH(dy, y, fpat::D1D) {
              CPU_FOREACH(dz, z, fpat::D1D) {
                FORCE3DPA_TRANSPOSE_3
              }
            }
          }
          CPU_FOREACH(dz, z, fpat::D1D) {
            CPU_FOREACH(dy, y, fpat::D1D) {
              CPU_FOREACH(qx, x, fpat::Q1D) {
                FORCE3DPA_TRANSPOSE_4
              }
            }
          }
          CPU_FOREACH(dz, z, fpat::D1D) {
            CPU_FOREACH(qy, y, fpat::Q1D) {
              CPU_FOREACH(qx, x, fpat::Q1D) {
                FORCE3DPA_TRANSPOSE_5
              }
            }
          }
          CPU_FOREACH(qz, z, fpat::Q1D) {
            CPU_FOREACH(qy, y, fpat::Q1D) {
              CPU_FOREACH(qx, x, fpat::Q1D) {
                FORCE3DPA_TRANSPOSE_6
              }
            }
          }
          CPU_FOREACH(qz, z, fpat::Q1D) {
            CPU_FOREACH(qy, y, fpat::Q1D) {
              CPU_FOREACH(qx, x, fpat::Q1D) {
                FORCE3DPA_TRANSPOSE_7
              }
            }
          }
        }
        CPU_FOREACH(qz, z, fpat::Q1D) {
          CPU_FOREACH(qy, y, fpat::Q1D) {
            CPU_FOREACH(lx, x, fpat::L1D) {
              FORCE3DPA_TRANSPOSE_8
            }
          }
        }
        CPU_FOREACH(qz, z, fpat::Q1D) {
          CPU_FOREACH(ly, y, fpat::L1D) {
            CPU_FOREACH(lx, x, fpat::L1D) {
              FORCE3DPA_TRANSPOSE_9
            }
          }
        }
        CPU_FOREACH(lz, z, fpat::L1D) {
          CPU_FOREACH(ly, y, fpat::L1D) {
            CPU_FOREACH(lx, x, fpat::L1D) {
              FORCE3DPA_TRANSPOSE_10
            }
          }
        }

      } // element loop
      RP_CALI_SUBKERNEL_END("FORCE3DPA_TRANSPOSE_1");

    }
    stopTimer();

    break;
  }

#if defined(RUN_RAJA_SEQ)
  case RAJA_Seq: {

    auto res{getHostResource()};

    using launch_policy = RAJA::LaunchPolicy<RAJA::seq_launch_t>;
    using outer_x = RAJA::LoopPolicy<RAJA::seq_exec>;
    using inner_x = RAJA::LoopPolicy<RAJA::seq_exec>;
    using inner_y = RAJA::LoopPolicy<RAJA::seq_exec>;
    using inner_z = RAJA::LoopPolicy<RAJA::seq_exec>;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_TRANSPOSE_1");
      //clang-format off
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(),
        [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {
          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {

              FORCE3DPA_TRANSPOSE_0_CPU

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

            }  // lambda (e)
          );  // RAJA::loop<outer_x>
        }  // outer lambda (ctx)
      );  // RAJA::launch
      //clang-format on
      RP_CALI_SUBKERNEL_END("FORCE3DPA_TRANSPOSE_1");

    }
    stopTimer();

    break;
  }
#endif // RUN_RAJA_SEQ

  default:
    getCout() << "\n FORCE3DPA_TRANSPOSE : Unknown Seq variant id = " << vid << std::endl;
  }
}

void FORCE3DPA_TRANSPOSE::defineSeqVariantTunings()
{
  for (VariantID vid : {Base_Seq, RAJA_Seq}) {
    addVariantTuning<&FORCE3DPA_TRANSPOSE::runSeqVariant>(vid, "default");
  }
}

} // end namespace apps
} // end namespace rajaperf
