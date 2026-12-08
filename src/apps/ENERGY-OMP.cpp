//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "ENERGY.hpp"

#include "RAJA/RAJA.hpp"

#include <iostream>

namespace rajaperf
{
namespace apps
{


void ENERGY::runOpenMPVariant(VariantID vid)
{
#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = getActualProblemSize();

  ENERGY_DATA_SETUP;

  auto energy_lam1 = [=](Index_type i) {
                       ENERGY_BODY1;
                     };
  auto energy_lam2 = [=](Index_type i) {
                       ENERGY_BODY2;
                     };
  auto energy_lam3 = [=](Index_type i) {
                       ENERGY_BODY3;
                     };
  auto energy_lam4 = [=](Index_type i) {
                       ENERGY_BODY4;
                     };
  auto energy_lam5 = [=](Index_type i) {
                       ENERGY_BODY5;
                     };
  auto energy_lam6 = [=](Index_type i) {
                       ENERGY_BODY6;
                     };

  switch ( vid ) {

    case Base_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        #pragma omp parallel
        {
          RP_CALI_SUBKERNEL_BEGIN("ENERGY_1");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            ENERGY_BODY1;
          }
          RP_CALI_SUBKERNEL_END("ENERGY_1");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_2");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            ENERGY_BODY2;
          }
          RP_CALI_SUBKERNEL_END("ENERGY_2");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_3");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            ENERGY_BODY3;
          }
          RP_CALI_SUBKERNEL_END("ENERGY_3");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_4");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            ENERGY_BODY4;
          }
          RP_CALI_SUBKERNEL_END("ENERGY_4");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_5");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            ENERGY_BODY5;
          }
          RP_CALI_SUBKERNEL_END("ENERGY_5");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_6");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            ENERGY_BODY6;
          }
          RP_CALI_SUBKERNEL_END("ENERGY_6");

        } // end omp parallel region

      }
      stopTimer();

      break;
    }

    case Lambda_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        #pragma omp parallel
        {
          RP_CALI_SUBKERNEL_BEGIN("ENERGY_1");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            energy_lam1(i);
          }
          RP_CALI_SUBKERNEL_END("ENERGY_1");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_2");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            energy_lam2(i);
          }
          RP_CALI_SUBKERNEL_END("ENERGY_2");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_3");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            energy_lam3(i);
          }
          RP_CALI_SUBKERNEL_END("ENERGY_3");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_4");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            energy_lam4(i);
          }
          RP_CALI_SUBKERNEL_END("ENERGY_4");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_5");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            energy_lam5(i);
          }
          RP_CALI_SUBKERNEL_END("ENERGY_5");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_6");
          #pragma omp for schedule(static) nowait
          for (Index_type i = ibegin; i < iend; ++i ) {
            energy_lam6(i);
          }
          RP_CALI_SUBKERNEL_END("ENERGY_6");

        } // end omp parallel region

      }
      stopTimer();

      break;
    }

    case RAJA_OpenMP : {

      auto res{getHostResource()};

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RAJA::region<RAJA::omp_parallel_region>( [=]() {

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_1");
          RAJA::forall< RAJA::omp_for_nowait_static_exec< > >( res,
            RAJA::RangeSegment(ibegin, iend), energy_lam1);
          RP_CALI_SUBKERNEL_END("ENERGY_1");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_2");
          RAJA::forall< RAJA::omp_for_nowait_static_exec< > >( res,
            RAJA::RangeSegment(ibegin, iend), energy_lam2);
          RP_CALI_SUBKERNEL_END("ENERGY_2");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_3");
          RAJA::forall< RAJA::omp_for_nowait_static_exec< > >( res,
            RAJA::RangeSegment(ibegin, iend), energy_lam3);
          RP_CALI_SUBKERNEL_END("ENERGY_3");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_4");
          RAJA::forall< RAJA::omp_for_nowait_static_exec< > >( res,
            RAJA::RangeSegment(ibegin, iend), energy_lam4);
          RP_CALI_SUBKERNEL_END("ENERGY_4");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_5");
          RAJA::forall< RAJA::omp_for_nowait_static_exec< > >( res,
            RAJA::RangeSegment(ibegin, iend), energy_lam5);
          RP_CALI_SUBKERNEL_END("ENERGY_5");

          RP_CALI_SUBKERNEL_BEGIN("ENERGY_6");
          RAJA::forall< RAJA::omp_for_nowait_static_exec< > >( res,
            RAJA::RangeSegment(ibegin, iend), energy_lam6);
          RP_CALI_SUBKERNEL_END("ENERGY_6");

        }); // end omp parallel region

      }
      stopTimer();
      break;
    }

    default : {
      getCout() << "\n  ENERGY : Unknown variant id = " << vid << std::endl;
    }

  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

//
// "fused" tuning: applies the six loop bodies to each zone in a single loop.
// Each body reads and writes only entries at index i, so the arithmetic per
// zone and the results are the same as the default tuning, which already runs
// the six loops with the same static schedule and no barriers between them.
// The difference is that each array is traversed once per repetition instead
// of up to six times, which reduces the data moved when the arrays do not fit
// in cache.
//
void ENERGY::runOpenMPVariantFused(VariantID vid)
{
#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = getActualProblemSize();

  ENERGY_DATA_SETUP;

  auto energy_fused_lam = [=](Index_type i) {
                            { ENERGY_BODY1; }
                            { ENERGY_BODY2; }
                            { ENERGY_BODY3; }
                            { ENERGY_BODY4; }
                            { ENERGY_BODY5; }
                            { ENERGY_BODY6; }
                          };

  switch ( vid ) {

    case Base_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        #pragma omp parallel for schedule(static)
        for (Index_type i = ibegin; i < iend; ++i ) {
          { ENERGY_BODY1; }
          { ENERGY_BODY2; }
          { ENERGY_BODY3; }
          { ENERGY_BODY4; }
          { ENERGY_BODY5; }
          { ENERGY_BODY6; }
        }

      }
      stopTimer();

      break;
    }

    case Lambda_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        #pragma omp parallel for schedule(static)
        for (Index_type i = ibegin; i < iend; ++i ) {
          energy_fused_lam(i);
        }

      }
      stopTimer();

      break;
    }

    case RAJA_OpenMP : {

      auto res{getHostResource()};

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RAJA::forall< RAJA::omp_parallel_for_static_exec< > >( res,
          RAJA::RangeSegment(ibegin, iend), energy_fused_lam);

      }
      stopTimer();

      break;
    }

    default : {
      getCout() << "\n  ENERGY : Unknown variant id = " << vid << std::endl;
    }

  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

void ENERGY::defineOpenMPVariantTunings()
{
  for (VariantID vid : {Base_OpenMP, Lambda_OpenMP, RAJA_OpenMP}) {

    addVariantTuning<&ENERGY::runOpenMPVariant>(
        vid, getDefaultTuningName());

    addVariantTuning<&ENERGY::runOpenMPVariantFused>(
        vid, "fused");

  }
}

} // end namespace apps
} // end namespace rajaperf
