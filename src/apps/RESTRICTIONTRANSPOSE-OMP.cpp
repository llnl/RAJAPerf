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

#include <iostream>

namespace rajaperf {
namespace apps {

template <bool ADD, bool byvdim>
void RESTRICTIONTRANSPOSE::runOpenMPVariant(VariantID vid)
{
#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = m_ndofs;

  RESTRICTIONTRANSPOSE_DATA_SETUP;

  auto restrictiontranspose_lam = [=](Index_type i) {
                                    RESTRICTIONTRANSPOSE_BODY;
                                  };

  switch (vid) {

    case Base_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
        #pragma omp parallel for
        for (Index_type i = ibegin; i < iend; ++i) {
          RESTRICTIONTRANSPOSE_BODY;
        }
        RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

      }
      stopTimer();

      break;
    }

    case Lambda_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
        #pragma omp parallel for
        for (Index_type i = ibegin; i < iend; ++i) {
          restrictiontranspose_lam(i);
        }
        RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

      }
      stopTimer();

      break;
    }

    case RAJA_OpenMP : {

      auto res{getHostResource()};

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
        RAJA::forall<RAJA::omp_parallel_for_exec>( res,
          RAJA::RangeSegment(ibegin, iend), restrictiontranspose_lam);
        RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

      }
      stopTimer();

      break;
    }

    default : {
      getCout() << "\n  RESTRICTIONTRANSPOSE : Unknown variant id = " << vid << std::endl;
    }

  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

void RESTRICTIONTRANSPOSE::defineOpenMPVariantTunings()
{
  for (VariantID vid : {Base_OpenMP, Lambda_OpenMP, RAJA_OpenMP}) {
    addVariantTuning<&RESTRICTIONTRANSPOSE::runOpenMPVariant<false, false>>(vid, "byNODES");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runOpenMPVariant<false, true>>(vid, "byVDIM");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runOpenMPVariant<true, false>>(vid, "add_byNODES");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runOpenMPVariant<true, true>>(vid, "add_byVDIM");
  }
}

} // end namespace apps
} // end namespace rajaperf
