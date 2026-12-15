//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "SCATTERING.hpp"

#include "RAJA/RAJA.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

void SCATTERING::runSeqVariant(VariantID vid)
{
  const Index_type run_reps = getRunReps();

  SCATTERING_DATA_SETUP;

#if defined(RUN_RAJA_SEQ)
  auto scattering_lam = [=](Index_type m, Index_type g, Index_type gp,
                            Index_type z) {
                            SCATTERING_BODY;
                          };
#endif

  switch (vid) {

    case Base_Seq : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
        for (Index_type z = 0; z < num_z; ++z) {
          for (Index_type g = 0; g < num_gd; ++g) {
            for (Index_type gp = 0; gp < num_gs; ++gp) {
              for (Index_type m = 0; m < num_m; ++m) {
                SCATTERING_BODY;
              }
            }
          }
        }
        RP_CALI_SUBKERNEL_END("SCATTERING_1");

      }
      stopTimer();

      break;
    }

#if defined(RUN_RAJA_SEQ)
    case Lambda_Seq : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
        for (Index_type z = 0; z < num_z; ++z) {
          for (Index_type g = 0; g < num_gd; ++g) {
            for (Index_type gp = 0; gp < num_gs; ++gp) {
              for (Index_type m = 0; m < num_m; ++m) {
                scattering_lam(m, g, gp, z);
              }
            }
          }
        }
        RP_CALI_SUBKERNEL_END("SCATTERING_1");

      }
      stopTimer();

      break;
    }

    case RAJA_Seq : {

      auto res{getHostResource()};

  auto segs = RAJA::make_tuple(RAJA::RangeSegment(0, num_m),
                               RAJA::RangeSegment(0, num_gd),
                               RAJA::RangeSegment(0, num_gs),
                               RAJA::RangeSegment(0, num_z));

      using EXEC_POL =
        RAJA::KernelPolicy<
          RAJA::statement::For<3, RAJA::seq_exec,         // z
            RAJA::statement::For<1, RAJA::seq_exec,       // g
              RAJA::statement::For<2, RAJA::seq_exec,     // gp
                RAJA::statement::For<0, RAJA::seq_exec,   // m
                  RAJA::statement::Lambda<0>
                >
              >
            >
          >
        >;

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
        RAJA::kernel_resource<EXEC_POL>(segs, res, scattering_lam);
        RP_CALI_SUBKERNEL_END("SCATTERING_1");

      }
      stopTimer();

      break;
    }
#endif // RUN_RAJA_SEQ

    default : {
      getCout() << "\n  SCATTERING : Unknown variant id = " << vid << std::endl;
    }

  }
}

void SCATTERING::defineSeqVariantTunings()
{
  for (VariantID vid : {Base_Seq, Lambda_Seq, RAJA_Seq}) {
    addVariantTuning<&SCATTERING::runSeqVariant>(vid, "ZGD");
  }
}

} // end namespace apps
} // end namespace rajaperf
