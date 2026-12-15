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

#include <iostream>
#include <limits>

namespace rajaperf {
namespace apps {

void QUPDATE3D::runOpenMPVariant(VariantID vid)
{
#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = getActualProblemSize();

  QUPDATE3D_DATA_SETUP;

  auto qupdate3d_lam = [=](Index_type i) {
                         QUPDATE3D_BODY;
                       };

  switch (vid) {

    case Base_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
        #pragma omp parallel for
        for (Index_type i = ibegin; i < iend; ++i) {
          QUPDATE3D_BODY;
        }
        RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");

        RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
        Real_type min_dt = std::numeric_limits<Real_type>::infinity();
        #pragma omp parallel for reduction(min:min_dt)
        for (Index_type i = ibegin; i < iend; ++i) {
          QUPDATE3D_MINDT_BODY_BASE;
        }
        m_min_dt = min_dt;
        RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");

      }
      stopTimer();

      break;
    }

    case Lambda_OpenMP : {

      auto qupdate3d_mindt_lam = [=](Index_type i, Real_type &min_dt) {
                                   QUPDATE3D_MINDT_BODY_BASE;
                                 };

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
        #pragma omp parallel for
        for (Index_type i = ibegin; i < iend; ++i) {
          qupdate3d_lam(i);
        }
        RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");

        RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
        Real_type min_dt = std::numeric_limits<Real_type>::infinity();
        #pragma omp parallel for reduction(min:min_dt)
        for (Index_type i = ibegin; i < iend; ++i) {
          qupdate3d_mindt_lam(i, min_dt);
        }
        m_min_dt = min_dt;
        RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");

      }
      stopTimer();

      break;
    }

    case RAJA_OpenMP : {

      auto res{getHostResource()};

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
        RAJA::forall<RAJA::omp_parallel_for_exec>( res,
          RAJA::RangeSegment(ibegin, iend), qupdate3d_lam);
        RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");

        RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
        RAJA::ReduceMin<RAJA::omp_reduce, Real_type>
            min_dt(std::numeric_limits<Real_type>::infinity());
        RAJA::forall<RAJA::omp_parallel_for_exec>( res,
          RAJA::RangeSegment(ibegin, iend), [=](Index_type i) {
          QUPDATE3D_MINDT_BODY_RAJA;
        });
        m_min_dt = min_dt.get();
        RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");

      }
      stopTimer();

      break;
    }

    default : {
      getCout() << "\n  QUPDATE3D : Unknown variant id = " << vid << std::endl;
    }

  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

RAJAPERF_DEFAULT_TUNING_DEFINE_BOILERPLATE(QUPDATE3D, OpenMP, Base_OpenMP, Lambda_OpenMP, RAJA_OpenMP)

} // end namespace apps
} // end namespace rajaperf
