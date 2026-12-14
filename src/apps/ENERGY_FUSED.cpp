//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "ENERGY_FUSED.hpp"

#include "RAJA/RAJA.hpp"

#include "common/DataUtils.hpp"

namespace rajaperf
{
namespace apps
{


ENERGY_FUSED::ENERGY_FUSED(const RunParams& params)
  : KernelBase(rajaperf::Apps_ENERGY_FUSED, params)
{
  setDefaultProblemSize(1000000);
  setDefaultReps(130);

  setSize(params.getTargetSize(getDefaultProblemSize()),
          params.getReps(getDefaultReps()));

  setChecksumConsistency(ChecksumConsistency::ConsistentPerVariantTuning);
  setChecksumTolerance(ChecksumTolerance::normal);

  setComplexity(Complexity::N);

  setMaxPerfectLoopDimensions(1);
  setProblemDimensionality(1);

  setUsesFeature(Forall);

  addVariantTunings();
}

void ENERGY_FUSED::setSize(Index_type target_size, Index_type target_reps)
{
  setActualProblemSize( target_size );
  setRunReps( target_reps );

  // same iteration space and operations as ENERGY, in one loop
  setItsPerRep( getActualProblemSize() );
  setKernelsPerRep(1);

  setBytesAllocatedPerRep( 15*sizeof(Real_type) * getActualProblemSize() ); // e_new, e_old, delvc, p_new, p_old, q_new, q_old, work, compHalfStep, pHalfStep, bvc, pbvc, ql_old, qq_old, vnewc
  // some branches are never taken due to the nature of the initialization of delvc
  // the additional reads that would be done if those branches were taken are noted in the comments
  setBytesReadPerRep( 7*sizeof(Real_type) * // e_old, delvc, p_old, q_old, work, pHalfStep, p_new (+7 : compHalfStep, pbvc, bvc, ql_old, qq_old, vnewc)
                      getActualProblemSize() );
  setBytesWrittenPerRep( 2*sizeof(Real_type) * // e_new, q_new
                         getActualProblemSize() );
  setBytesModifyWrittenPerRep( 0 );
  setBytesAtomicModifyWrittenPerRep( 0 );
  // same operation count as ENERGY
  setFLOPsPerRep((6  +
                  11 + // 1 sqrt
                  8  +
                  2  +
                  19 + // 1 sqrt
                  9    // 1 sqrt
                  ) * getActualProblemSize());
}

ENERGY_FUSED::~ENERGY_FUSED()
{
}

void ENERGY_FUSED::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  // same arrays, initialized in the same order, as ENERGY
  allocAndInitDataConst(m_e_new, getActualProblemSize(), 0.0, vid);
  allocAndInitData(m_e_old, getActualProblemSize(), vid);
  allocAndInitData(m_delvc, getActualProblemSize(), vid);
  allocAndInitData(m_p_new, getActualProblemSize(), vid);
  allocAndInitData(m_p_old, getActualProblemSize(), vid);
  allocAndInitDataConst(m_q_new, getActualProblemSize(), 0.0, vid);
  allocAndInitData(m_q_old, getActualProblemSize(), vid);
  allocAndInitData(m_work, getActualProblemSize(), vid);
  allocAndInitData(m_compHalfStep, getActualProblemSize(), vid);
  allocAndInitData(m_pHalfStep, getActualProblemSize(), vid);
  allocAndInitData(m_bvc, getActualProblemSize(), vid);
  allocAndInitData(m_pbvc, getActualProblemSize(), vid);
  allocAndInitData(m_ql_old, getActualProblemSize(), vid);
  allocAndInitData(m_qq_old, getActualProblemSize(), vid);
  allocAndInitData(m_vnewc, getActualProblemSize(), vid);

  initData(m_rho0, vid);
  initData(m_e_cut, vid);
  initData(m_emin, vid);
  initData(m_q_cut, vid);
}

void ENERGY_FUSED::updateChecksum(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  addToChecksum(m_e_new, getActualProblemSize(), vid);
  addToChecksum(m_q_new, getActualProblemSize(), vid);
}

void ENERGY_FUSED::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_e_new, vid);
  deallocData(m_e_old, vid);
  deallocData(m_delvc, vid);
  deallocData(m_p_new, vid);
  deallocData(m_p_old, vid);
  deallocData(m_q_new, vid);
  deallocData(m_q_old, vid);
  deallocData(m_work, vid);
  deallocData(m_compHalfStep, vid);
  deallocData(m_pHalfStep, vid);
  deallocData(m_bvc, vid);
  deallocData(m_pbvc, vid);
  deallocData(m_ql_old, vid);
  deallocData(m_qq_old, vid);
  deallocData(m_vnewc, vid);
}

} // end namespace apps
} // end namespace rajaperf
