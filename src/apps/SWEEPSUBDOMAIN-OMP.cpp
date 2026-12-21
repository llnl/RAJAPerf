//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "SWEEPSUBDOMAIN.hpp"

#include "RAJA/RAJA.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

void SWEEPSUBDOMAIN::runOpenMPVariant(VariantID vid)
{
#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();

  SWEEPSUBDOMAIN_DATA_SETUP;

  auto sweep_lam = [=](Index_type d, Index_type g, Index_type k,
                       Index_type j, Index_type i) {
                       SWEEPSUBDOMAIN_BODY;
                     };

  //
  // Sweeps for different (direction, group) pairs are independent; within a
  // sweep the zone loops carry the upwind dependence and stay sequential.
  //
  switch (vid) {

    case Base_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("SWEEPSUBDOMAIN_1");
        #pragma omp parallel for collapse(2)
        for (Index_type g = 0; g < num_g; ++g) {
          for (Index_type d = 0; d < num_d; ++d) {
            for (Index_type k = 0; k < nk; ++k) {
              for (Index_type j = 0; j < nj; ++j) {
                for (Index_type i = 0; i < ni; ++i) {
                  SWEEPSUBDOMAIN_BODY;
                }
              }
            }
          }
        }
        RP_CALI_SUBKERNEL_END("SWEEPSUBDOMAIN_1");

      }
      stopTimer();

      break;
    }

    case Lambda_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("SWEEPSUBDOMAIN_1");
        #pragma omp parallel for collapse(2)
        for (Index_type g = 0; g < num_g; ++g) {
          for (Index_type d = 0; d < num_d; ++d) {
            for (Index_type k = 0; k < nk; ++k) {
              for (Index_type j = 0; j < nj; ++j) {
                for (Index_type i = 0; i < ni; ++i) {
                  sweep_lam(d, g, k, j, i);
                }
              }
            }
          }
        }
        RP_CALI_SUBKERNEL_END("SWEEPSUBDOMAIN_1");

      }
      stopTimer();

      break;
    }

    case RAJA_OpenMP : {

      auto res{getHostResource()};

      auto segs = RAJA::make_tuple(RAJA::RangeSegment(0, num_d),
                                   RAJA::RangeSegment(0, num_g),
                                   RAJA::RangeSegment(0, nk),
                                   RAJA::RangeSegment(0, nj),
                                   RAJA::RangeSegment(0, ni));

      using EXEC_POL =
        RAJA::KernelPolicy<
          RAJA::statement::Collapse<RAJA::omp_parallel_collapse_exec,
                                    RAJA::ArgList<1, 0>,      // g, d
            RAJA::statement::For<2, RAJA::seq_exec,           // k
              RAJA::statement::For<3, RAJA::seq_exec,         // j
                RAJA::statement::For<4, RAJA::seq_exec,       // i
                  RAJA::statement::Lambda<0>
                >
              >
            >
          >
        >;

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("SWEEPSUBDOMAIN_1");
        RAJA::kernel_resource<EXEC_POL>(segs, res, sweep_lam);
        RP_CALI_SUBKERNEL_END("SWEEPSUBDOMAIN_1");

      }
      stopTimer();

      break;
    }

    default : {
      getCout() << "\n  SWEEPSUBDOMAIN : Unknown variant id = " << vid << std::endl;
    }

  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

void SWEEPSUBDOMAIN::defineOpenMPVariantTunings()
{
  for (VariantID vid : {Base_OpenMP, Lambda_OpenMP, RAJA_OpenMP}) {
    addVariantTuning<&SWEEPSUBDOMAIN::runOpenMPVariant>(vid, "ZGD");
  }
}

} // end namespace apps
} // end namespace rajaperf
