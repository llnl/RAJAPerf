//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "MASSVEC3DPA_FUSED.hpp"

#include "RAJA/RAJA.hpp"

#include "common/DataUtils.hpp"

#include <algorithm>

namespace rajaperf {
namespace apps {

MASSVEC3DPA_FUSED::MASSVEC3DPA_FUSED(const RunParams &params)
    : KernelBase(rajaperf::Apps_MASSVEC3DPA_FUSED, params)
{
  const Index_type NE_initial = 5208;
  setDefaultProblemSize(NE_initial * mvpaf::DIM * mvpaf::D1D * mvpaf::D1D * mvpaf::D1D);
  setDefaultReps(50);

  setSize(params.getTargetSize(getDefaultProblemSize()),
          params.getReps(getDefaultReps()));

  setChecksumConsistency(ChecksumConsistency::ConsistentPerVariantTuning);
  setChecksumTolerance(ChecksumTolerance::normal);

  setComplexity(Complexity::N);

  setMaxPerfectLoopDimensions(3);
  setProblemDimensionality(3);

  setUsesFeature(Launch);

  addVariantTunings();
}

void MASSVEC3DPA_FUSED::setSize(Index_type target_size, Index_type target_reps)
{
  m_NE =
      std::max((target_size + (mvpaf::DIM * mvpaf::D1D * mvpaf::D1D * mvpaf::D1D) / 2) /
                   (mvpaf::DIM * mvpaf::D1D * mvpaf::D1D * mvpaf::D1D),
               Index_type(1));

  setActualProblemSize(m_NE * mvpaf::DIM * mvpaf::D1D * mvpaf::D1D * mvpaf::D1D);
  setRunReps( target_reps );

  setItsPerRep(getActualProblemSize());
  setKernelsPerRep(1);

  setBytesAllocatedPerRep( 1*sizeof(Real_type) * mvpaf::Q1D*mvpaf::D1D + // B
                           1*sizeof(Real_type) * mvpaf::Q1D*mvpaf::Q1D*mvpaf::Q1D*m_NE + // D
                           2*sizeof(Real_type) * mvpaf::D1D*mvpaf::D1D*mvpaf::D1D*mvpaf::DIM*m_NE ); // X, Y
  setBytesReadPerRep( 1*sizeof(Real_type) * mvpaf::Q1D*mvpaf::D1D + // B
                      1*sizeof(Real_type) * mvpaf::D1D*mvpaf::D1D*mvpaf::D1D*mvpaf::DIM*m_NE + // X
                      1*sizeof(Real_type) * mvpaf::Q1D*mvpaf::Q1D*mvpaf::Q1D*m_NE ); // D
  setBytesWrittenPerRep( 1*sizeof(Real_type) * mvpaf::D1D*mvpaf::D1D*mvpaf::D1D*mvpaf::DIM*m_NE ); // Y
  setBytesModifyWrittenPerRep( 0 );
  setBytesAtomicModifyWrittenPerRep(0);

  //3 for the dimension loop
  setFLOPsPerRep( m_NE*mvpaf::DIM *
                  ( 2 * mvpaf::D1D*mvpaf::Q1D*mvpaf::D1D*mvpaf::D1D +
                    2 * mvpaf::D1D*mvpaf::Q1D*mvpaf::Q1D*mvpaf::D1D +
                    2 * mvpaf::D1D*mvpaf::Q1D*mvpaf::Q1D*mvpaf::Q1D +
                    mvpaf::Q1D*mvpaf::Q1D*mvpaf::Q1D +
                    2 * mvpaf::Q1D*mvpaf::D1D*mvpaf::Q1D*mvpaf::Q1D +
                    2 * mvpaf::Q1D*mvpaf::D1D*mvpaf::D1D*mvpaf::Q1D +
                    2 * mvpaf::Q1D*mvpaf::D1D*mvpaf::D1D*mvpaf::D1D ) );
}

MASSVEC3DPA_FUSED::~MASSVEC3DPA_FUSED() {}

void MASSVEC3DPA_FUSED::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{

  allocAndInitDataConst(m_B, mvpaf::Q1D*mvpaf::D1D, 1.0, vid);
  allocAndInitDataConst(m_D, mvpaf::Q1D*mvpaf::Q1D*mvpaf::Q1D*m_NE, 1.0, vid);
  allocAndInitDataConst(m_X, mvpaf::D1D*mvpaf::D1D*mvpaf::D1D*mvpaf::DIM*m_NE, 1.0, vid);
  allocAndInitDataConst(m_Y, mvpaf::D1D*mvpaf::D1D*mvpaf::D1D*mvpaf::DIM*m_NE, 0.0, vid);

}

void MASSVEC3DPA_FUSED::updateChecksum(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
   addToChecksum(m_Y, mvpaf::DIM * mvpaf::D1D * mvpaf::D1D * mvpaf::D1D * m_NE, vid);
}

void MASSVEC3DPA_FUSED::tearDown(VariantID vid,
                           size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_B, vid);
  deallocData(m_D, vid);
  deallocData(m_X, vid);
  deallocData(m_Y, vid);
}

} // end namespace apps
} // end namespace rajaperf
