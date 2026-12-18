//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "NODAL_ACCUMULATION_3D.hpp"

#include "RAJA/RAJA.hpp"

#include "AppsData.hpp"

#include <iostream>
#include <vector>

namespace rajaperf
{
namespace apps
{


void NODAL_ACCUMULATION_3D::runOpenMPVariant(VariantID vid)
{
#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = m_domain->n_real_zones;

  NODAL_ACCUMULATION_3D_DATA_SETUP;


  switch ( vid ) {

    case Base_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("NODAL_ACCUMULATION_3D_1");
        #pragma omp parallel for
        for (Index_type ii = ibegin ; ii < iend ; ++ii ) {
          NODAL_ACCUMULATION_3D_BODY_INDEX;
          NODAL_ACCUMULATION_3D_BODY(RAJAPERF_ATOMIC_ADD_OMP);
        }
        RP_CALI_SUBKERNEL_END("NODAL_ACCUMULATION_3D_1");

      }
      stopTimer();

      break;
    }

    case Lambda_OpenMP : {

      auto nodal_accumulation_3d_lam = [=](Index_type ii) {
            NODAL_ACCUMULATION_3D_BODY_INDEX;
            NODAL_ACCUMULATION_3D_BODY(RAJAPERF_ATOMIC_ADD_OMP);
          };

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("NODAL_ACCUMULATION_3D_1");
        #pragma omp parallel for
        for (Index_type ii = ibegin ; ii < iend ; ++ii ) {
          nodal_accumulation_3d_lam(ii);
        }
        RP_CALI_SUBKERNEL_END("NODAL_ACCUMULATION_3D_1");

      }
      stopTimer();

      break;
    }

    case RAJA_OpenMP : {

      auto res{getHostResource()};

      RAJA::TypedListSegment<Index_type> zones(real_zones, iend,
                                               res, RAJA::Unowned);

      auto nodal_accumulation_3d_lam = [=](Index_type i) {
                                         NODAL_ACCUMULATION_3D_BODY(RAJAPERF_ATOMIC_ADD_RAJA_OMP);
                                       };

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("NODAL_ACCUMULATION_3D_1");
        RAJA::forall<RAJA::omp_parallel_for_exec>( res,
          zones, nodal_accumulation_3d_lam);
        RP_CALI_SUBKERNEL_END("NODAL_ACCUMULATION_3D_1");

      }
      stopTimer();

      break;
    }

    default : {
      getCout() << "\n  NODAL_ACCUMULATION_3D : Unknown variant id = " << vid << std::endl;
    }

  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

//
// "gather" tuning: computes the same nodal sums without atomics. Instead of
// each real zone adding 0.125 * vol to its 8 corner nodes, each node sums
// 0.125 * vol over the real zones that have it as a corner and updates its
// own entry once, so no two threads write the same entry. Node n is corner k
// of zone n - offset[k], with the offsets of NDPTRSET. A mask of real zones,
// derived from the real_zones list, is built once per run outside the timed
// loop, as the real_zones list itself is built in setUp.
//
void NODAL_ACCUMULATION_3D::runOpenMPVariantGather(VariantID vid)
{
#if defined(RAJA_ENABLE_OPENMP) && defined(RUN_OPENMP)

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = m_domain->n_real_zones;

  Real_ptr x = m_x;
  Real_ptr vol = m_vol;
  Index_ptr real_zones = m_real_zones;

  const Index_type num_zone_idx = m_zonal_array_length;
  const Index_type num_node_idx = m_nodal_array_length;
  const Index_type jp = m_domain->jp;
  const Index_type kp = m_domain->kp;
  const Index_type offset[8] = { 0, 1, jp, 1 + jp,
                                 kp, 1 + kp, jp + kp, 1 + jp + kp };

  std::vector<unsigned char> real_zone_mask(num_zone_idx, 0);
  unsigned char* is_real_zone = real_zone_mask.data();
  #pragma omp parallel for
  for (Index_type ii = ibegin ; ii < iend ; ++ii ) {
    is_real_zone[real_zones[ii]] = 1;
  }

  auto nodal_gather_lam = [=](Index_type n) {
                            Real_type sum = 0.0;
                            for (int k = 0; k < 8; ++k) {
                              const Index_type z = n - offset[k];
                              if (z >= 0 && z < num_zone_idx && is_real_zone[z]) {
                                sum += 0.125 * vol[z];
                              }
                            }
                            x[n] += sum;
                          };

  switch ( vid ) {

    case Base_OpenMP : {

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        #pragma omp parallel for schedule(static)
        for (Index_type n = 0 ; n < num_node_idx ; ++n ) {
          Real_type sum = 0.0;
          for (int k = 0; k < 8; ++k) {
            const Index_type z = n - offset[k];
            if (z >= 0 && z < num_zone_idx && is_real_zone[z]) {
              sum += 0.125 * vol[z];
            }
          }
          x[n] += sum;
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
        for (Index_type n = 0 ; n < num_node_idx ; ++n ) {
          nodal_gather_lam(n);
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
          RAJA::RangeSegment(0, num_node_idx), nodal_gather_lam);

      }
      stopTimer();

      break;
    }

    default : {
      getCout() << "\n  NODAL_ACCUMULATION_3D : Unknown variant id = " << vid << std::endl;
    }

  }

#else
  RAJA_UNUSED_VAR(vid);
#endif
}

void NODAL_ACCUMULATION_3D::defineOpenMPVariantTunings()
{
  for (VariantID vid : {Base_OpenMP, Lambda_OpenMP, RAJA_OpenMP}) {

    addVariantTuning<&NODAL_ACCUMULATION_3D::runOpenMPVariant>(
        vid, getDefaultTuningName());

    addVariantTuning<&NODAL_ACCUMULATION_3D::runOpenMPVariantGather>(
        vid, "gather");

  }
}

} // end namespace apps
} // end namespace rajaperf
