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
void RESTRICTIONTRANSPOSE::runSeqVariant(VariantID vid)
{
  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = m_ndofs;

  RESTRICTIONTRANSPOSE_DATA_SETUP;

#if defined(RUN_RAJA_SEQ)
  auto restrictiontranspose_lam = [=](Index_type i) {
                                    RESTRICTIONTRANSPOSE_BODY;
                                  };
#endif

  switch (vid) {

    case Base_Seq : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
        for (Index_type i = ibegin; i < iend; ++i) {
          RESTRICTIONTRANSPOSE_BODY;
        }
        RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

      }
      stopTimer();

      break;
    }

#if defined(RUN_RAJA_SEQ)
    case Lambda_Seq : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
        for (Index_type i = ibegin; i < iend; ++i) {
          restrictiontranspose_lam(i);
        }
        RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

      }
      stopTimer();

      break;
    }

    case RAJA_Seq : {

      auto res{getHostResource()};

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
        RAJA::forall<RAJA::seq_exec>( res,
          RAJA::RangeSegment(ibegin, iend), restrictiontranspose_lam);
        RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

      }
      stopTimer();

      break;
    }
#endif // RUN_RAJA_SEQ

    default : {
      getCout() << "\n  RESTRICTIONTRANSPOSE : Unknown variant id = " << vid
                << std::endl;
    }

  }

}

void RESTRICTIONTRANSPOSE::defineSeqVariantTunings()
{
  for (VariantID vid : {Base_Seq, Lambda_Seq, RAJA_Seq}) {
    addVariantTuning<&RESTRICTIONTRANSPOSE::runSeqVariant<false, false>>(vid, "byNODES");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runSeqVariant<false, true>>(vid, "byVDIM");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runSeqVariant<true, false>>(vid, "add_byNODES");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runSeqVariant<true, true>>(vid, "add_byVDIM");
  }
}

} // end namespace apps
} // end namespace rajaperf
