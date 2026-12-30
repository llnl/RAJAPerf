//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "COPY4.hpp"

#include "RAJA/RAJA.hpp"

#include "common/DataUtils.hpp"

namespace rajaperf
{
namespace basic
{


COPY4::COPY4(const RunParams& params)
  : KernelBase(rajaperf::Basic_COPY4, params)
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

void COPY4::setSize(Index_type target_size, Index_type target_reps)
{
  setActualProblemSize( target_size );
  setRunReps( target_reps );

  setItsPerRep( getActualProblemSize() );
  setKernelsPerRep(1);

  setBytesAllocatedPerRep( 4*sizeof(Real_type) * getActualProblemSize() + // y0, y1, y2, y3
                           4*sizeof(Real_type) * getActualProblemSize() ); // x0, x1, x2, x3
  setBytesReadPerRep( 4*sizeof(Real_type) * getActualProblemSize() ); // x0, x1, x2, x3
  setBytesWrittenPerRep( 4*sizeof(Real_type) * getActualProblemSize() ); // y0, y1, y2, y3
  setBytesModifyWrittenPerRep( 0 );
  setBytesAtomicModifyWrittenPerRep( 0 );
  setFLOPsPerRep(0);
}

COPY4::~COPY4()
{
}

void COPY4::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  allocAndInitDataConst(m_y0, getActualProblemSize(), 0.0, vid);
  allocAndInitDataConst(m_y1, getActualProblemSize(), 0.0, vid);
  allocAndInitDataConst(m_y2, getActualProblemSize(), 0.0, vid);
  allocAndInitDataConst(m_y3, getActualProblemSize(), 0.0, vid);
  allocAndInitData(m_x0, getActualProblemSize(), vid);
  allocAndInitData(m_x1, getActualProblemSize(), vid);
  allocAndInitData(m_x2, getActualProblemSize(), vid);
  allocAndInitData(m_x3, getActualProblemSize(), vid);
}

void COPY4::updateChecksum(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  addToChecksum(m_y0, getActualProblemSize(), vid);
  addToChecksum(m_y1, getActualProblemSize(), vid);
  addToChecksum(m_y2, getActualProblemSize(), vid);
  addToChecksum(m_y3, getActualProblemSize(), vid);
}

void COPY4::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_x0, vid);
  deallocData(m_x1, vid);
  deallocData(m_x2, vid);
  deallocData(m_x3, vid);
  deallocData(m_y0, vid);
  deallocData(m_y1, vid);
  deallocData(m_y2, vid);
  deallocData(m_y3, vid);
}

} // end namespace basic
} // end namespace rajaperf
