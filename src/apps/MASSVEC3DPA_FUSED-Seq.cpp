//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

// Uncomment to add compiler directives for loop unrolling
// #define USE_RAJAPERF_UNROLL

#include "MASSVEC3DPA_FUSED.hpp"

#include "RAJA/RAJA.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

void MASSVEC3DPA_FUSED::runSeqVariant(VariantID vid)
{

  const Index_type run_reps = getRunReps();

  MASSVEC3DPA_FUSED_DATA_SETUP;

  switch (vid) {

  case Base_Seq: {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("MASSVEC3DPA_FUSED_1");
      for (Index_type e = 0; e < NE; ++e) {

        MASSVEC3DPA_FUSED_0_CPU;

        SHARED_LOOP_2D(q, d, mvpaf::Q1D, mvpaf::D1D) {
          MASSVEC3DPA_FUSED_1;
        }

          SHARED_LOOP_3D(dx, dy, dz, mvpaf::D1D, mvpaf::D1D, mvpaf::D1D) {

            MASSVEC3DPA_FUSED_2;
          }

          SHARED_LOOP_3D(qx, dy, dz, mvpaf::Q1D, mvpaf::D1D, mvpaf::D1D) {

            MASSVEC3DPA_FUSED_3;
          }

          SHARED_LOOP_3D(qx, qy, dz, mvpaf::Q1D, mvpaf::Q1D, mvpaf::D1D) {
            MASSVEC3DPA_FUSED_4;
          }

          SHARED_LOOP_3D(qx, qy, qz, mvpaf::Q1D, mvpaf::Q1D, mvpaf::Q1D) {
            MASSVEC3DPA_FUSED_5;
          }

          SHARED_LOOP_3D(dx, qy, qz, mvpaf::D1D, mvpaf::Q1D, mvpaf::Q1D) {
            MASSVEC3DPA_FUSED_6;
          }

          SHARED_LOOP_3D(dx, dy, qz, mvpaf::D1D, mvpaf::D1D, mvpaf::Q1D) {
            MASSVEC3DPA_FUSED_7;
          }

          SHARED_LOOP_3D(dx, dy, dz, mvpaf::D1D, mvpaf::D1D, mvpaf::D1D) {
            MASSVEC3DPA_FUSED_8;
          }


      } // element loop
      RP_CALI_SUBKERNEL_END("MASSVEC3DPA_FUSED_1");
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

      RP_CALI_SUBKERNEL_BEGIN("MASSVEC3DPA_FUSED_1");
      //clang-format off
      RAJA::launch<launch_policy>(res, RAJA::LaunchParams(),

          [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {

          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {

            MASSVEC3DPA_FUSED_0_CPU;

            //3 loops to remain consistent with the GPU versions
            //Masking out of the z-dimension thread is done with GPU versions
            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, 1),
              [&](Index_type) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
                  [&](Index_type d) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mvpaf::Q1D),
                      [&](Index_type q) {
                        MASSVEC3DPA_FUSED_1;
                      } // lambda (q)
                    ); // RAJA::loop<inner_x>
                  } // lambda (d)
                ); // RAJA::loop<inner_y>
              } // lambda ()
            ); // RAJA::loop<inner_z>


            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
              [&](Index_type dz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
                  [&](Index_type dy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
                      [&](Index_type dx) {
                        MASSVEC3DPA_FUSED_2;
                      } // lambda (dx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (dy)
                ); // RAJA::loop<inner_y>
              } // lambda (dz)
            ); // RAJA::loop<inner_z>

            ctx.teamSync();

            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
              [&](Index_type dz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
                  [&](Index_type dy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mvpaf::Q1D),
                      [&](Index_type qx) {
                        MASSVEC3DPA_FUSED_3;
                      } // lambda (qx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (dy)
                ); // RAJA::loop<inner_y>
              } // lambda (dz)
            ); // RAJA::loop<inner_z>

            ctx.teamSync();

            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
              [&](Index_type dz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mvpaf::Q1D),
                  [&](Index_type qy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mvpaf::Q1D),
                      [&](Index_type qx) {
                        MASSVEC3DPA_FUSED_4;
                      } // lambda (qx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (qy)
                ); // RAJA::loop<inner_y>
              } // lambda (dz)
            ); // RAJA::loop<inner_z>

            ctx.teamSync();

            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mvpaf::Q1D),
              [&](Index_type qz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mvpaf::Q1D),
                  [&](Index_type qy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mvpaf::Q1D),
                      [&](Index_type qx) {
                        MASSVEC3DPA_FUSED_5;
                      } // lambda (qx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (qy)
                ); // RAJA::loop<inner_y>
              } // lambda (qz)
            ); // RAJA::loop<inner_z>

            ctx.teamSync();

            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mvpaf::Q1D),
              [&](Index_type qz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mvpaf::Q1D),
                  [&](Index_type qy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
                      [&](Index_type dx) {
                        MASSVEC3DPA_FUSED_6;
                      } // lambda (dx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (qy)
                ); // RAJA::loop<inner_y>
              } // lambda (qz)
            ); // RAJA::loop<inner_z>

            ctx.teamSync();

            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mvpaf::Q1D),
              [&](Index_type qz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
                  [&](Index_type dy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
                      [&](Index_type dx) {
                        MASSVEC3DPA_FUSED_7;
                      } // lambda (dx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (dy)
                ); // RAJA::loop<inner_y>
              } // lambda (qz)
            ); // RAJA::loop<inner_z>

            ctx.teamSync();

            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
              [&](Index_type dz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
                  [&](Index_type dy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mvpaf::D1D),
                      [&](Index_type dx) {
                      MASSVEC3DPA_FUSED_8;
                      } // lambda (dx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (dy)
                ); // RAJA::loop<inner_y>
              } // lambda (dz)
            ); // RAJA::loop<inner_z>

            ctx.teamSync();

          }  // lambda (e)
         );  // RAJA::loop<outer_x>

        } // outer lambda (ctx)
      ); // RAJA::launch
      //clang-format on
      RP_CALI_SUBKERNEL_END("MASSVEC3DPA_FUSED_1");

    } // loop over kernel reps
    stopTimer();

    return;
  }
#endif // RUN_RAJA_SEQ

  default:
    getCout() << "\n MASSVEC3DPA_FUSED : Unknown Seq variant id = " << vid
              << std::endl;
  }
}

RAJAPERF_DEFAULT_TUNING_DEFINE_BOILERPLATE(MASSVEC3DPA_FUSED, Seq, Base_Seq, RAJA_Seq)

} // end namespace apps
} // end namespace rajaperf
