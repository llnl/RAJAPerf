//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "QINTERP3D_VALUES.hpp"

#include "RAJA/RAJA.hpp"

#include "AppsData.hpp"
#include "common/DataUtils.hpp"

#include <algorithm>
#include <vector>

namespace rajaperf {
namespace apps {

QINTERP3D_VALUES::QINTERP3D_VALUES(const RunParams &params)
    : KernelBase(rajaperf::Apps_QINTERP3D_VALUES, params)
{
  Index_type NE_default = 8000;
  setDefaultProblemSize(NE_default * qiv::ND);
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

void QINTERP3D_VALUES::setSize(Index_type target_size, Index_type target_reps)
{
  // Problem size counts scalar Q2 element dofs, as other PA kernels do.
  m_NE = std::max(Index_type(1), (target_size + qiv::ND / 2) / qiv::ND);

  setActualProblemSize(m_NE * qiv::ND);
  setRunReps(target_reps);

  setItsPerRep(m_NE);
  setKernelsPerRep(1);

  const Index_type input_size = qiv::VDIM * qiv::ND * m_NE;
  const Index_type output_size = qiv::VDIM * qiv::NQ * m_NE;
  setBytesAllocatedPerRep(sizeof(Real_type) *
                          (qiv::Q1D * qiv::D1D + input_size + output_size));
  setBytesReadPerRep(sizeof(Real_type) * (input_size + 12 * m_NE));
  setBytesWrittenPerRep(sizeof(Real_type) * output_size);
  setBytesModifyWrittenPerRep(0);
  setBytesAtomicModifyWrittenPerRep(0);

  // Tensor contractions, with each multiply-add counted as two FLOPs.
  setFLOPsPerRep(m_NE * 2664);
}

QINTERP3D_VALUES::~QINTERP3D_VALUES() {}

void QINTERP3D_VALUES::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  {
    Real_type G_unused[qiv::Q1D * qiv::D1D];
    auto b_init = allocAndInitDataConstForInit(m_B, qiv::Q1D * qiv::D1D,
                                               Real_type(0), vid);
    setQ2Basis1D(m_B, G_unused);
  }
  {
    auto x_init = allocAndInitDataConstForInit(m_X, qiv::VDIM * qiv::ND * m_NE,
                                               Real_type(0), vid);
    setQ2ElementVector(m_NE, m_X);
  }
  allocAndInitDataConst(m_Y, qiv::VDIM * qiv::NQ * m_NE, Real_type(0), vid);
}

void QINTERP3D_VALUES::updateChecksum(VariantID vid, size_t tune_idx)
{
  // Canonicalize to the byNODES layout so both tunings checksum the same
  // result. Every back-end defines byNODES first and byVDIM second.
  const bool byvdim = (tune_idx == 1);
  const Index_type len = 1 * qiv::VDIM * qiv::NQ * m_NE;
  std::vector<Real_type> actual(len), canonical(len);
  copyData(DataSpace::Host, actual.data(), getDataSpace(vid), m_Y, len);
  for (Index_type e = 0; e < m_NE; ++e) {
    for (Index_type d = 0; d < 1; ++d) {
      for (Index_type c = 0; c < qiv::VDIM; ++c) {
        for (Index_type q = 0; q < qiv::NQ; ++q) {
          const Index_type nodes = q + qiv::NQ * (c + qiv::VDIM * (d + 1 * e));
          const Index_type vdim = c + qiv::VDIM * (d + 1 * (q + qiv::NQ * e));
          canonical[nodes] = actual[byvdim ? vdim : nodes];
        }
      }
    }
  }
  addToChecksum(DataSpace::Host, canonical.data(), len);
}

void QINTERP3D_VALUES::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_B, vid);
  deallocData(m_X, vid);
  deallocData(m_Y, vid);
}

} // end namespace apps
} // end namespace rajaperf
