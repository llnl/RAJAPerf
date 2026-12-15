//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "QINTERP3D_DERIVATIVES.hpp"

#include "RAJA/RAJA.hpp"

#include "AppsData.hpp"
#include "common/DataUtils.hpp"

#include <algorithm>
#include <vector>

namespace rajaperf {
namespace apps {

QINTERP3D_DERIVATIVES::QINTERP3D_DERIVATIVES(const RunParams &params)
    : KernelBase(rajaperf::Apps_QINTERP3D_DERIVATIVES, params)
{
  Index_type NE_default = 8000;
  setDefaultProblemSize(NE_default * qid::ND);
  setDefaultReps(20);

  setSize(params.getTargetSize(getDefaultProblemSize()),
          params.getReps(getDefaultReps()));

  setChecksumConsistency(ChecksumConsistency::Consistent);
  setChecksumTolerance(ChecksumTolerance::normal);

  setComplexity(Complexity::N);

  setMaxPerfectLoopDimensions(1);
  setProblemDimensionality(3);

  setUsesFeature(Launch);

  addVariantTunings();
}

void QINTERP3D_DERIVATIVES::setSize(Index_type target_size, Index_type target_reps)
{
  // Problem size counts scalar Q2 element dofs, as other PA kernels do.
  m_NE = std::max(Index_type(1), (target_size + qid::ND / 2) / qid::ND);

  setActualProblemSize(m_NE * qid::ND);
  setRunReps(target_reps);

  setItsPerRep(m_NE);
  setKernelsPerRep(1);

  const Index_type input_size = qid::VDIM * qid::ND * m_NE;
  const Index_type output_size = qid::DIM * qid::VDIM * qid::NQ * m_NE;
  setBytesAllocatedPerRep(sizeof(Real_type) *
                          (2 * qid::Q1D * qid::D1D + input_size + output_size));
  setBytesReadPerRep(sizeof(Real_type) * (input_size + 24 * m_NE));
  setBytesWrittenPerRep(sizeof(Real_type) * output_size);
  setBytesModifyWrittenPerRep(0);
  setBytesAtomicModifyWrittenPerRep(0);

  // Tensor contractions, with each multiply-add counted as two FLOPs.
  setFLOPsPerRep(m_NE * 7344);
}

QINTERP3D_DERIVATIVES::~QINTERP3D_DERIVATIVES() {}

void QINTERP3D_DERIVATIVES::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  {
    
    auto b_init = allocAndInitDataConstForInit(m_B, qid::Q1D * qid::D1D,
                                               Real_type(0), vid);
    auto g_init = allocAndInitDataConstForInit(m_G, qid::Q1D * qid::D1D,
                                               Real_type(0), vid);
    setQ2Basis1D(m_B, m_G);
  }
  {
    auto x_init = allocAndInitDataConstForInit(m_X, qid::VDIM * qid::ND * m_NE,
                                               Real_type(0), vid);
    setQ2ElementVector(m_NE, m_X);
  }
  allocAndInitDataConst(m_Y, qid::DIM * qid::VDIM * qid::NQ * m_NE, Real_type(0), vid);
}

void QINTERP3D_DERIVATIVES::updateChecksum(VariantID vid, size_t tune_idx)
{
  // Canonicalize to the byNODES layout so both tunings checksum the same
  // result. Every back-end defines byNODES first and byVDIM second.
  const bool byvdim = (tune_idx == 1);
  const Index_type len = qid::DIM * qid::VDIM * qid::NQ * m_NE;
  std::vector<Real_type> actual(len), canonical(len);
  copyData(DataSpace::Host, actual.data(), getDataSpace(vid), m_Y, len);
  for (Index_type e = 0; e < m_NE; ++e) {
    for (Index_type d = 0; d < qid::DIM; ++d) {
      for (Index_type c = 0; c < qid::VDIM; ++c) {
        for (Index_type q = 0; q < qid::NQ; ++q) {
          const Index_type nodes = q + qid::NQ * (c + qid::VDIM * (d + qid::DIM * e));
          const Index_type vdim = c + qid::VDIM * (d + qid::DIM * (q + qid::NQ * e));
          canonical[nodes] = actual[byvdim ? vdim : nodes];
        }
      }
    }
  }
  addToChecksum(DataSpace::Host, canonical.data(), len);
}

void QINTERP3D_DERIVATIVES::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_B, vid);
  deallocData(m_G, vid);
  deallocData(m_X, vid);
  deallocData(m_Y, vid);
}

} // end namespace apps
} // end namespace rajaperf
