//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "FORCE3DPA.hpp"

#include "RAJA/RAJA.hpp"

#include "common/DataUtils.hpp"

#include <algorithm>

namespace rajaperf {
namespace apps {

FORCE3DPA::FORCE3DPA(const RunParams &params)
    : KernelBase(rajaperf::Apps_FORCE3DPA, params)
{
  Index_type NE_default = 8000;
  setDefaultProblemSize(NE_default * fpa::D1D * fpa::D1D * fpa::D1D);
  setDefaultReps(50);

  setSize(params.getTargetSize(getDefaultProblemSize()),
          params.getReps(getDefaultReps()));

  setChecksumConsistency(ChecksumConsistency::Consistent);
  setChecksumTolerance(ChecksumTolerance::normal);

  setComplexity(Complexity::N);

  setMaxPerfectLoopDimensions(3);
  setProblemDimensionality(3);

  setUsesFeature(Launch);

  addVariantTunings();
}

void FORCE3DPA::setSize(Index_type target_size, Index_type target_reps)
{
  constexpr Index_type d = fpa::D1D, q = fpa::Q1D, l = fpa::L1D;

  // Problem size counts scalar H1 element dofs, as other PA kernels do.
  m_NE = std::max((target_size + d * d * d / 2) / (d * d * d), Index_type(1));

  setActualProblemSize(m_NE * d * d * d);
  setRunReps(target_reps);

  setItsPerRep(m_NE * q * q * q);
  setKernelsPerRep(1);

  const Index_type basis_size = q * l + 2 * q * d;
  setBytesAllocatedPerRep(sizeof(Real_type) *
                          (basis_size + fpa::StressSize * m_NE +
                           fpa::L2Size * m_NE + fpa::H1Size * m_NE));
  setBytesReadPerRep(sizeof(Real_type) *
                     (basis_size + fpa::StressSize * m_NE + fpa::L2Size * m_NE));
  setBytesWrittenPerRep(sizeof(Real_type) * fpa::H1Size * m_NE);
  setBytesModifyWrittenPerRep(0);
  setBytesAtomicModifyWrittenPerRep(0);

  // Each multiply-add counts as two FLOPs.
  setFLOPsPerRep(m_NE * (2 * q * l * l * l + 2 * q * q * l * l +
                         2 * q * q * q * l +
                         3 * (3 * q * q * q + 6 * d * q * q * q +
                              6 * d * d * q * q + 6 * d * d * d * q +
                              2 * d * d * d)));
}

FORCE3DPA::~FORCE3DPA() {}

void FORCE3DPA::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  // Nonuniform basis, full tensor, and input values expose indexing errors.
  {
    auto b_init = allocAndInitDataConstForInit(m_B, fpa::Q1D * fpa::L1D,
                                               Real_type(0), vid);
    auto bt_init = allocAndInitDataConstForInit(m_Bt, fpa::Q1D * fpa::D1D,
                                                Real_type(0), vid);
    auto gt_init = allocAndInitDataConstForInit(m_Gt, fpa::Q1D * fpa::D1D,
                                                Real_type(0), vid);
    for (Index_type q = 0; q < fpa::Q1D; ++q) {
      for (Index_type l = 0; l < fpa::L1D; ++l) {
        m_B[q + fpa::Q1D * l] = Real_type(1 + q + 2 * l) / 16;
      }
      for (Index_type d = 0; d < fpa::D1D; ++d) {
        m_Bt[d + fpa::D1D * q] = Real_type(2 + 2 * q + d) / 16;
        m_Gt[d + fpa::D1D * q] = Real_type((q + 1) * (d + 1) - 5) / 16;
      }
    }
  }
  allocAndInitData(m_S, fpa::StressSize * m_NE, vid);
  allocAndInitData(m_X, fpa::L2Size * m_NE, vid);
  allocAndInitDataConst(m_Y, fpa::H1Size * m_NE, Real_type(0), vid);
}

void FORCE3DPA::updateChecksum(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  addToChecksum(m_Y, fpa::H1Size * m_NE, vid);
}

void FORCE3DPA::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_B, vid);
  deallocData(m_Bt, vid);
  deallocData(m_Gt, vid);
  deallocData(m_S, vid);
  deallocData(m_X, vid);
  deallocData(m_Y, vid);
}

} // end namespace apps
} // end namespace rajaperf
