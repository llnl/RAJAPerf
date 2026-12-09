//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "FORCE3DPA.hpp"
#include <iostream>
namespace rajaperf {
namespace apps {
void FORCE3DPA::runSeqVariant(VariantID vid) {
  const Index_type run_reps = getRunReps();
  const Index_type NE = m_NE;
  const bool transpose = m_transpose;
  const Real_ptr BL = m_BL, BH = m_BH, GH = m_GH, S = m_S, X = m_X, Y = m_Y;
  auto body = [=](Index_type e) {
    if (transpose) {
      fpa::TransposeScratch scratch;
      fpa::applyTranspose(fpa::SerialContext{}, scratch, e, NE, BL, BH, GH, S,
                          X, Y);
    } else {
      fpa::ForwardScratch scratch;
      fpa::applyForward(fpa::SerialContext{}, scratch, e, NE, BL, BH, GH, S, X,
                        Y);
    }
  };
  switch (vid) {
  case Base_Seq:
#if defined(RUN_RAJA_SEQ)
  case Lambda_Seq:
  case RAJA_Seq:
#endif
    startTimer();
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {
      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_1");
#if defined(RUN_RAJA_SEQ)
      if (vid == RAJA_Seq) {
        RAJA::forall<RAJA::seq_exec>(getHostResource(),
                                     RAJA::RangeSegment(0, NE), body);
      } else
#endif
      {
        for (Index_type e = 0; e < NE; ++e) {
          body(e);
        }
      }
      RP_CALI_SUBKERNEL_END("FORCE3DPA_1");
    }
    stopTimer();
    break;
  default:
    getCout() << "Unknown FORCE3DPA sequential variant: " << vid << std::endl;
  }
}
RAJAPERF_DEFAULT_TUNING_DEFINE_BOILERPLATE(FORCE3DPA, Seq, Base_Seq, Lambda_Seq,
                                           RAJA_Seq)
} // namespace apps
} // namespace rajaperf
