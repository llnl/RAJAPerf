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

void SCATTERING::runOpenMPVariant(VariantID vid)
{
#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();

  SCATTERING_DATA_SETUP;

  auto scattering_lam = [=](Index_type m, Index_type g, Index_type gp,
                            Index_type z) {
                            SCATTERING_BODY;
                          };

  switch (vid) {

    case Base_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
        #pragma omp parallel for collapse(2)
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

    case Lambda_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
        #pragma omp parallel for collapse(2)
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

    case RAJA_OpenMP : {

      auto res{getHostResource()};

  auto segs = RAJA::make_tuple(RAJA::RangeSegment(0, num_m),
                               RAJA::RangeSegment(0, num_gd),
                               RAJA::RangeSegment(0, num_gs),
                               RAJA::RangeSegment(0, num_z));

      using EXEC_POL =
        RAJA::KernelPolicy<
          RAJA::statement::Collapse<RAJA::omp_parallel_collapse_exec,
                                    RAJA::ArgList<3, 1>,  // z, g
            RAJA::statement::For<2, RAJA::seq_exec,       // gp
              RAJA::statement::For<0, RAJA::seq_exec,     // m
                RAJA::statement::Lambda<0>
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

    default : {
      getCout() << "\n  SCATTERING : Unknown variant id = " << vid << std::endl;
    }

  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

void SCATTERING::defineOpenMPVariantTunings()
{
  for (VariantID vid : {Base_OpenMP, Lambda_OpenMP, RAJA_OpenMP}) {
    addVariantTuning<&SCATTERING::runOpenMPVariant>(vid, "ZGD");
  }
}

} // end namespace apps
} // end namespace rajaperf
