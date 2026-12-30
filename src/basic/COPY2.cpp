//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "COPY2.hpp"

#include "RAJA/RAJA.hpp"

#include "common/DataUtils.hpp"

namespace rajaperf
{
namespace basic
{


COPY2::COPY2(const RunParams& params)
  : KernelBase(rajaperf::Basic_COPY2, params)
{
  setDefaultProblemSize(1000000);
  setDefaultReps(50);

  setSize(params.getTargetSize(getDefaultProblemSize()),
          params.getReps(getDefaultReps()));

  setChecksumConsistency(ChecksumConsistency::Consistent);
  setChecksumTolerance(ChecksumTolerance::zero);

  setComplexity(Complexity::N);

  setMaxPerfectLoopDimensions(1);
  setProblemDimensionality(1);

  setUsesFeature(Forall);

  addVariantTunings();
}

void COPY2::setSize(Index_type target_size, Index_type target_reps)
{
  setActualProblemSize( target_size );
  setRunReps( target_reps );

  setItsPerRep( getActualProblemSize() );
  setKernelsPerRep(1);

  setBytesAllocatedPerRep( 2*sizeof(Real_type) * getActualProblemSize() + // y0, y1
                           2*sizeof(Real_type) * getActualProblemSize() ); // x0, x1
  setBytesReadPerRep( 2*sizeof(Real_type) * getActualProblemSize() ); // x0, x1
  setBytesWrittenPerRep( 2*sizeof(Real_type) * getActualProblemSize() ); // y0, y1
  setBytesModifyWrittenPerRep( 0 );
  setBytesAtomicModifyWrittenPerRep( 0 );
  setFLOPsPerRep(0);
}

COPY2::~COPY2()
{
}

void COPY2::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  allocAndInitDataConst(m_y0, getActualProblemSize(), 0.0, vid);
  allocAndInitDataConst(m_y1, getActualProblemSize(), 0.0, vid);
  allocAndInitData(m_x0, getActualProblemSize(), vid);
  allocAndInitData(m_x1, getActualProblemSize(), vid);
}

void COPY2::updateChecksum(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  addToChecksum(m_y0, getActualProblemSize(), vid);
  addToChecksum(m_y1, getActualProblemSize(), vid);
}

void COPY2::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_x0, vid);
  deallocData(m_x1, vid);
  deallocData(m_y0, vid);
  deallocData(m_y1, vid);
}

} // end namespace basic
} // end namespace rajaperf
