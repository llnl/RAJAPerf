//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "RESTRICTIONTRANSPOSE.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_TARGET_OPENMP)

#include "common/OpenMPTargetDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

//
// Define threads per team for target execution
//
const size_t threads_per_team = 256;

template <bool ADD, bool byvdim>
void RESTRICTIONTRANSPOSE::runOpenMPTargetVariant(VariantID vid)
{
  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = m_ndofs;

  RESTRICTIONTRANSPOSE_DATA_SETUP;

  if ( vid == Base_OpenMPTarget ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
      #pragma omp target is_device_ptr(offsets, indices, X, Y) device( did )
      #pragma omp teams distribute parallel for thread_limit(threads_per_team) schedule(static, 1)
      for (Index_type i = ibegin; i < iend; ++i) {
        RESTRICTIONTRANSPOSE_BODY;
      }
      RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

    }
    stopTimer();

  } else if ( vid == RAJA_OpenMPTarget ) {

    auto res{getOmpTargetResource()};

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
      RAJA::forall<RAJA::omp_target_parallel_for_exec<threads_per_team>>( res,
        RAJA::RangeSegment(ibegin, iend), [=](Index_type i) {
        RESTRICTIONTRANSPOSE_BODY;
      });
      RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

    }
    stopTimer();

  } else {
     getCout() << "\n  RESTRICTIONTRANSPOSE : Unknown OMP Target variant id = " << vid << std::endl;
  }
}

void RESTRICTIONTRANSPOSE::defineOpenMPTargetVariantTunings()
{
  for (VariantID vid : {Base_OpenMPTarget, RAJA_OpenMPTarget}) {
    addVariantTuning<&RESTRICTIONTRANSPOSE::runOpenMPTargetVariant<false, false>>(vid, "byNODES");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runOpenMPTargetVariant<false, true>>(vid, "byVDIM");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runOpenMPTargetVariant<true, false>>(vid, "add_byNODES");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runOpenMPTargetVariant<true, true>>(vid, "add_byVDIM");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_TARGET_OPENMP
