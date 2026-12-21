//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "QUPDATE3D.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_TARGET_OPENMP)

#include "common/OpenMPTargetDataUtils.hpp"

#include <iostream>
#include <limits>

namespace rajaperf {
namespace apps {

//
// Define threads per team for target execution
//
const size_t threads_per_team = 256;

void QUPDATE3D::runOpenMPTargetVariant(VariantID vid)
{
  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = getActualProblemSize();

  QUPDATE3D_DATA_SETUP;

  if ( vid == Base_OpenMPTarget ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
      #pragma omp target is_device_ptr(gamma, weights, J, rho0DetJ0w, energy, \
                                       grad_v, J0inv, dt, stress) device( did )
      #pragma omp teams distribute parallel for thread_limit(threads_per_team) schedule(static, 1)
      for (Index_type i = ibegin; i < iend; ++i) {
        QUPDATE3D_BODY;
      }
      RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
      Real_type min_dt = std::numeric_limits<Real_type>::infinity();
      #pragma omp target is_device_ptr(dt) device( did ) map(tofrom:min_dt)
      #pragma omp teams distribute parallel for reduction(min:min_dt) \
              thread_limit(threads_per_team) schedule(static, 1)
      for (Index_type i = ibegin; i < iend; ++i) {
        QUPDATE3D_MINDT_BODY_BASE;
      }
      m_min_dt = min_dt;
      RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");

    }
    stopTimer();

  } else if ( vid == RAJA_OpenMPTarget ) {

    auto res{getOmpTargetResource()};

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
      RAJA::forall<RAJA::omp_target_parallel_for_exec<threads_per_team>>( res,
        RAJA::RangeSegment(ibegin, iend), [=](Index_type i) {
        QUPDATE3D_BODY;
      });
      RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
      RAJA::ReduceMin<RAJA::omp_target_reduce, Real_type>
          min_dt(std::numeric_limits<Real_type>::infinity());
      RAJA::forall<RAJA::omp_target_parallel_for_exec<threads_per_team>>( res,
        RAJA::RangeSegment(ibegin, iend), [=](Index_type i) {
        QUPDATE3D_MINDT_BODY_RAJA;
      });
      m_min_dt = min_dt.get();
      RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");

    }
    stopTimer();

  } else {
     getCout() << "\n  QUPDATE3D : Unknown OMP Target variant id = " << vid << std::endl;
  }
}

RAJAPERF_DEFAULT_TUNING_DEFINE_BOILERPLATE(QUPDATE3D, OpenMPTarget, Base_OpenMPTarget, RAJA_OpenMPTarget)

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_TARGET_OPENMP
