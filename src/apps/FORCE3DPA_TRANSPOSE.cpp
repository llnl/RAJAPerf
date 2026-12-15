//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "FORCE3DPA_TRANSPOSE.hpp"

#include "RAJA/RAJA.hpp"

#include "common/DataUtils.hpp"

#include <algorithm>

namespace rajaperf {
namespace apps {

FORCE3DPA_TRANSPOSE::FORCE3DPA_TRANSPOSE(const RunParams &params)
    : KernelBase(rajaperf::Apps_FORCE3DPA_TRANSPOSE, params)
{
  Index_type NE_default = 8000;
  setDefaultProblemSize(NE_default * fpat::D1D * fpat::D1D * fpat::D1D);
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

void FORCE3DPA_TRANSPOSE::setSize(Index_type target_size, Index_type target_reps)
{
  constexpr Index_type d = fpat::D1D, q = fpat::Q1D, l = fpat::L1D;

  // Problem size counts scalar H1 element dofs, as other PA kernels do.
  m_NE = std::max((target_size + d * d * d / 2) / (d * d * d), Index_type(1));

  setActualProblemSize(m_NE * d * d * d);
  setRunReps(target_reps);

  setItsPerRep(m_NE * q * q * q);
  setKernelsPerRep(1);

  const Index_type basis_size = q * l + 2 * q * d;
  setBytesAllocatedPerRep(sizeof(Real_type) *
                          (basis_size + fpat::StressSize * m_NE +
                           fpat::H1Size * m_NE + fpat::L2Size * m_NE));
  setBytesReadPerRep(sizeof(Real_type) *
                     (basis_size + fpat::StressSize * m_NE + fpat::H1Size * m_NE));
  setBytesWrittenPerRep(sizeof(Real_type) * fpat::L2Size * m_NE);
  setBytesModifyWrittenPerRep(0);
  setBytesAtomicModifyWrittenPerRep(0);

  // Each multiply-add counts as two FLOPs.
  setFLOPsPerRep(m_NE * (3 * (4 * q * d * d * d + 6 * q * q * d * d +
                              6 * q * q * q * d + 6 * q * q * q) +
                         2 * l * q * q * q + 2 * l * l * q * q +
                         2 * l * l * l * q));
}

FORCE3DPA_TRANSPOSE::~FORCE3DPA_TRANSPOSE() {}

void FORCE3DPA_TRANSPOSE::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  // Same basis values as FORCE3DPA, stored with reversed dimensions.
  {
    auto bt_init = allocAndInitDataConstForInit(m_Bt, fpat::Q1D * fpat::L1D,
                                                Real_type(0), vid);
    auto b_init = allocAndInitDataConstForInit(m_B, fpat::Q1D * fpat::D1D,
                                               Real_type(0), vid);
    auto g_init = allocAndInitDataConstForInit(m_G, fpat::Q1D * fpat::D1D,
                                               Real_type(0), vid);
    for (Index_type q = 0; q < fpat::Q1D; ++q) {
      for (Index_type l = 0; l < fpat::L1D; ++l) {
        m_Bt[l + fpat::L1D * q] = Real_type(1 + q + 2 * l) / 16;
      }
      for (Index_type d = 0; d < fpat::D1D; ++d) {
        m_B[q + fpat::Q1D * d] = Real_type(2 + 2 * q + d) / 16;
        m_G[q + fpat::Q1D * d] = Real_type((q + 1) * (d + 1) - 5) / 16;
      }
    }
  }
  allocAndInitData(m_S, fpat::StressSize * m_NE, vid);
  allocAndInitData(m_X, fpat::H1Size * m_NE, vid);
  allocAndInitDataConst(m_Y, fpat::L2Size * m_NE, Real_type(0), vid);
}

void FORCE3DPA_TRANSPOSE::updateChecksum(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  addToChecksum(m_Y, fpat::L2Size * m_NE, vid);
}

void FORCE3DPA_TRANSPOSE::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_Bt, vid);
  deallocData(m_B, vid);
  deallocData(m_G, vid);
  deallocData(m_S, vid);
  deallocData(m_X, vid);
  deallocData(m_Y, vid);
}

} // end namespace apps
} // end namespace rajaperf
