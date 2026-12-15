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

#if defined(RAJA_ENABLE_TARGET_OPENMP)

#include "common/OpenMPTargetDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

void SCATTERING::runOpenMPTargetVariant(VariantID vid)
{
  const Index_type run_reps = getRunReps();

  SCATTERING_DATA_SETUP;

  if ( vid == Base_OpenMPTarget ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
      #pragma omp target is_device_ptr(moment_legendre, mix_start, mix_count, \
                                       material, sigs, fraction, phi, phi_out) device( did )
      #pragma omp teams distribute parallel for schedule(static, 1) collapse(3)
      for (Index_type z = 0; z < num_z; ++z) {
        for (Index_type g = 0; g < num_gd; ++g) {
          for (Index_type m = 0; m < num_m; ++m) {
            for (Index_type gp = 0; gp < num_gs; ++gp) {
              SCATTERING_BODY;
            }
          }
        }
      }
      RP_CALI_SUBKERNEL_END("SCATTERING_1");

    }
    stopTimer();

  } else if ( vid == RAJA_OpenMPTarget ) {

    auto res{getOmpTargetResource()};

    auto segs = RAJA::make_tuple(RAJA::RangeSegment(0, num_m),
                                 RAJA::RangeSegment(0, num_gd),
                                 RAJA::RangeSegment(0, num_gs),
                                 RAJA::RangeSegment(0, num_z));

    using EXEC_POL =
      RAJA::KernelPolicy<
        RAJA::statement::Collapse<RAJA::omp_target_parallel_collapse_exec,
                                  RAJA::ArgList<3, 1, 0>,  // z, g, m
          RAJA::statement::For<2, RAJA::seq_exec,          // gp
            RAJA::statement::Lambda<0>
          >
        >
      >;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
      RAJA::kernel_resource<EXEC_POL>(segs, res,
        [=] (Index_type m, Index_type g, Index_type gp, Index_type z) {
        SCATTERING_BODY;
      });
      RP_CALI_SUBKERNEL_END("SCATTERING_1");

    }
    stopTimer();

  } else {
     getCout() << "\n  SCATTERING : Unknown OMP Target variant id = " << vid << std::endl;
  }
}

void SCATTERING::defineOpenMPTargetVariantTunings()
{
  for (VariantID vid : {Base_OpenMPTarget, RAJA_OpenMPTarget}) {
    addVariantTuning<&SCATTERING::runOpenMPTargetVariant>(vid, "ZGD");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_TARGET_OPENMP
