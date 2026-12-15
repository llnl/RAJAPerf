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

#include "AppsData.hpp"
#include "common/DataUtils.hpp"

#include <algorithm>
#include <vector>

namespace rajaperf {
namespace apps {

RESTRICTIONTRANSPOSE::RESTRICTIONTRANSPOSE(const RunParams &params)
    : KernelBase(rajaperf::Apps_RESTRICTIONTRANSPOSE, params)
{
  Index_type NE_default = 8000;
  setDefaultProblemSize(NE_default * rt::ND);
  setDefaultReps(20);

  setSize(params.getTargetSize(getDefaultProblemSize()),
          params.getReps(getDefaultReps()));

  setChecksumConsistency(ChecksumConsistency::Consistent);
  setChecksumTolerance(ChecksumTolerance::normal);

  setComplexity(Complexity::N);

  setMaxPerfectLoopDimensions(1);
  setProblemDimensionality(1);

  setUsesFeature(Forall);

  addVariantTunings();
}

void RESTRICTIONTRANSPOSE::setSize(Index_type target_size,
                                   Index_type target_reps)
{
  // Problem size counts 27 scalar element-local dofs per element.
  m_NE = std::max(Index_type(1), (target_size + rt::ND / 2) / rt::ND);
  m_ndofs = getQ2RestrictionNumDofs(m_NE);

  setActualProblemSize(rt::ND * m_NE);
  setRunReps(target_reps);

  setItsPerRep(m_ndofs);
  setKernelsPerRep(1);

  setBytesAllocatedPerRep(
      sizeof(Real_type) * (rt::VDIM * rt::ND * m_NE + rt::VDIM * m_ndofs) +
      sizeof(Int_type) * (m_ndofs + 1 + rt::ND * m_NE));
  setBytesReadPerRep(sizeof(Real_type) * rt::VDIM * rt::ND * m_NE +
                     sizeof(Int_type) * (2 * m_ndofs + rt::VDIM * rt::ND * m_NE));
  // Overwrite tunings are the defaults here; setUp adjusts these for add.
  setBytesWrittenPerRep(sizeof(Real_type) * rt::VDIM * m_ndofs);
  setBytesModifyWrittenPerRep(0);
  setBytesAtomicModifyWrittenPerRep(0);

  setFLOPsPerRep(rt::VDIM * rt::ND * m_NE);
}

RESTRICTIONTRANSPOSE::~RESTRICTIONTRANSPOSE() {}

void RESTRICTIONTRANSPOSE::setUp(VariantID vid, size_t tune_idx)
{
  m_add = tuningAdds(tune_idx);
  m_byvdim = tuningByVDIM(tune_idx);

  {
    auto offsets_init = allocAndInitDataConstForInit(m_offsets, m_ndofs + 1,
                                                     Int_type(0), vid);
    auto indices_init = allocAndInitDataConstForInit(m_indices, rt::ND * m_NE,
                                                     Int_type(0), vid);
    setQ2RestrictionTopology(m_NE, m_offsets, m_indices);
  }
  {
    auto x_init = allocAndInitDataConstForInit(
        m_X, rt::VDIM * rt::ND * m_NE, Real_type(0), vid);
    for (Index_type i = 0; i < rt::VDIM * rt::ND * m_NE; ++i) {
      m_X[i] = 0.125 * ((i % 29) - 14) + 0.003 * (i % 7);
    }
  }
  allocAndInitDataConst(m_Y, rt::VDIM * m_ndofs, Real_type(0), vid);

  setBytesWrittenPerRep(m_add ? 0 : sizeof(Real_type) * rt::VDIM * m_ndofs);
  setBytesModifyWrittenPerRep(m_add ? sizeof(Real_type) * rt::VDIM * m_ndofs
                                    : 0);
  setFLOPsPerRep(rt::VDIM * rt::ND * m_NE + (m_add ? rt::VDIM * m_ndofs : 0));
}

void RESTRICTIONTRANSPOSE::updateChecksum(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  // Canonicalize to the byNODES layout and, for add tunings, divide out the
  // accumulation over reps so every tuning checksums the same result.
  const Index_type len = rt::VDIM * m_ndofs;
  std::vector<Real_type> actual(len), canonical(len);
  copyData(DataSpace::Host, actual.data(), getDataSpace(vid), m_Y, len);
  const Real_type scale = m_add ? Real_type(getRunReps()) : Real_type(1);
  for (Index_type c = 0; c < rt::VDIM; ++c) {
    for (Index_type i = 0; i < m_ndofs; ++i) {
      const Index_type src = m_byvdim ? c + rt::VDIM * i : i + m_ndofs * c;
      canonical[i + m_ndofs * c] = actual[src] / scale;
    }
  }
  addToChecksum(DataSpace::Host, canonical.data(), len);
}

void RESTRICTIONTRANSPOSE::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_offsets, vid);
  deallocData(m_indices, vid);
  deallocData(m_X, vid);
  deallocData(m_Y, vid);
}

} // end namespace apps
} // end namespace rajaperf
