//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

// Uncomment to add compiler directives loop unrolling
//#define USE_RAJAPERF_UNROLL

#include "MASS3DEA.hpp"

#include "RAJA/RAJA.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {


void MASS3DEA::runOpenMPVariant(VariantID vid) {

#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();
  MASS3DEA_DATA_SETUP;

  switch (vid) {

  case Base_OpenMP: {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

RP_CALI_SUBKERNEL_BEGIN("MASS3DEA_1");
#pragma omp parallel for
      for (Index_type e = 0; e < NE; ++e) {

        MASS3DEA_0_CPU

        CPU_FOREACH(d, x, mea::D1D) {
          CPU_FOREACH(q, y, mea::Q1D) {
            MASS3DEA_1
          }
        }

        MASS3DEA_2_CPU

        CPU_FOREACH(k1, x, mea::Q1D) {
          CPU_FOREACH(k2, y, mea::Q1D) {
            CPU_FOREACH(k3, z, mea::Q1D) {
              MASS3DEA_3
            }
          }
        }

        CPU_FOREACH(i1, x, mea::D1D) {
          CPU_FOREACH(i2, y, mea::D1D) {
            CPU_FOREACH(i3, z, mea::D1D) {
              MASS3DEA_4
            }
          }
        }

      } // element loop
RP_CALI_SUBKERNEL_END("MASS3DEA_1");
    }
    stopTimer();

    break;
  }

  case RAJA_OpenMP: {

    auto res{getHostResource()};

    //Currently Teams requires two policies if compiled with a device
    using launch_policy = RAJA::LaunchPolicy<RAJA::omp_launch_t>;

    using outer_x = RAJA::LoopPolicy<RAJA::omp_for_exec>;

    using inner_x = RAJA::LoopPolicy<RAJA::seq_exec>;

    using inner_y = RAJA::LoopPolicy<RAJA::seq_exec>;

    using inner_z = RAJA::LoopPolicy<RAJA::seq_exec>;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("MASS3DEA_1");
      //Grid is empty as the host does not need a compute grid to be specified
      //clang-format off
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(),
        [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {

          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {

              MASS3DEA_0

              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, 1),
                [&](Index_type ) {
                  RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea::D1D),
                    [&](Index_type d) {
                      RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mea::Q1D),
                        [&](Index_type q) {
                          MASS3DEA_1
                        }
                      ); // RAJA::loop<inner_y>
                    }
                  ); // RAJA::loop<inner_x>
                }
              ); // RAJA::loop<inner_z>

              MASS3DEA_2

              RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea::Q1D),
                [&](Index_type k1) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mea::Q1D),
                    [&](Index_type k2) {
                      RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mea::Q1D),
                        [&](Index_type k3) {
                          MASS3DEA_3
                        }
                      ); // RAJA::loop<inner_x>
                    }
                  ); // RAJA::loop<inner_y>
                }
              ); // RAJA::loop<inner_z>

              ctx.teamSync();

              RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea::D1D),
                [&](Index_type i1) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mea::D1D),
                    [&](Index_type i2) {
                      RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mea::D1D),
                        [&](Index_type i3) {
                          MASS3DEA_4
                        }
                      ); // RAJA::loop<inner_x>
                    }
                  ); // RAJA::loop<inner_y>
                }
              ); // RAJA::loop<inner_z>

            } // lambda (e)
          );    // RAJA::loop<outer_x>

        }  // outer lambda (ctx)
      );  // // RAJA::launch
      //clang-format on
      RP_CALI_SUBKERNEL_END("MASS3DEA_1");

    }  // loop over kernel reps
    stopTimer();

    return;
  }

  default:
    getCout() << "\n MASS3DEA : Unknown OpenMP variant id = " << vid
              << std::endl;
  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

//
// "sumfact" tuning: computes the same element matrices by sum factorization.
// Each entry is a sum over the Q1D^3 quadrature points of
//   B(k1,i1) B(k1,j1) * B(k2,i2) B(k2,j2) * B(k3,i3) B(k3,j3) * D(k1,k2,k3,e),
// so the three quadrature directions can be contracted one at a time. This
// reduces the work per element from O(D1D^6 Q1D^3) to O(D1D^6 Q1D). The
// matrices are the same in exact arithmetic. Results differ only by rounding,
// since the additions happen in a different order.
//
void MASS3DEA::runOpenMPVariantSumFact(VariantID vid) {

#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();
  MASS3DEA_DATA_SETUP;

  using mea::D1D;
  using mea::Q1D;

  switch (vid) {

  case Base_OpenMP: {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

#pragma omp parallel for
      for (Index_type e = 0; e < NE; ++e) {

        // BB[k][i][j] = B(k,i) * B(k,j)
        Real_type BB[Q1D][D1D][D1D];
        for (Index_type k = 0; k < Q1D; ++k) {
          for (Index_type i = 0; i < D1D; ++i) {
            for (Index_type j = 0; j < D1D; ++j) {
              BB[k][i][j] = MEA_B(k, i) * MEA_B(k, j);
            }
          }
        }

        // Contract k1: T1[i1][j1][k2][k3]
        Real_type T1[D1D][D1D][Q1D][Q1D];
        for (Index_type i1 = 0; i1 < D1D; ++i1) {
          for (Index_type j1 = 0; j1 < D1D; ++j1) {
            for (Index_type k3 = 0; k3 < Q1D; ++k3) {
              for (Index_type k2 = 0; k2 < Q1D; ++k2) {
                Real_type s = 0.0;
                for (Index_type k1 = 0; k1 < Q1D; ++k1) {
                  s += BB[k1][i1][j1] * MEA_D(k1, k2, k3, e);
                }
                T1[i1][j1][k2][k3] = s;
              }
            }
          }
        }

        // Contract k2: T2[i1][j1][i2][j2][k3]
        Real_type T2[D1D][D1D][D1D][D1D][Q1D];
        for (Index_type i1 = 0; i1 < D1D; ++i1) {
          for (Index_type j1 = 0; j1 < D1D; ++j1) {
            for (Index_type i2 = 0; i2 < D1D; ++i2) {
              for (Index_type j2 = 0; j2 < D1D; ++j2) {
                for (Index_type k3 = 0; k3 < Q1D; ++k3) {
                  Real_type s = 0.0;
                  for (Index_type k2 = 0; k2 < Q1D; ++k2) {
                    s += BB[k2][i2][j2] * T1[i1][j1][k2][k3];
                  }
                  T2[i1][j1][i2][j2][k3] = s;
                }
              }
            }
          }
        }

        // Contract k3 and write M in memory order
        for (Index_type j3 = 0; j3 < D1D; ++j3) {
          for (Index_type j2 = 0; j2 < D1D; ++j2) {
            for (Index_type j1 = 0; j1 < D1D; ++j1) {
              for (Index_type i3 = 0; i3 < D1D; ++i3) {
                for (Index_type i2 = 0; i2 < D1D; ++i2) {
                  for (Index_type i1 = 0; i1 < D1D; ++i1) {
                    Real_type s = 0.0;
                    for (Index_type k3 = 0; k3 < Q1D; ++k3) {
                      s += BB[k3][i3][j3] * T2[i1][j1][i2][j2][k3];
                    }
                    MEA_M(i1, i2, i3, j1, j2, j3, e) = s;
                  }
                }
              }
            }
          }
        }

      } // element loop

    }  // loop over kernel reps
    stopTimer();

    return;
  }

  default:
    getCout() << "\n MASS3DEA : Unknown OpenMP variant id = " << vid
              << std::endl;
  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

void MASS3DEA::defineOpenMPVariantTunings()
{
  for (VariantID vid : {Base_OpenMP, RAJA_OpenMP}) {

    addVariantTuning<&MASS3DEA::runOpenMPVariant>(
        vid, getDefaultTuningName());

    if (vid == Base_OpenMP) {

      addVariantTuning<&MASS3DEA::runOpenMPVariantSumFact>(
          vid, "sumfact");

    }

  }
}

} // end namespace apps
} // end namespace rajaperf
