//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "FORCE3DPA.hpp"
#include "common/DataUtils.hpp"
#include <algorithm>
namespace rajaperf {
namespace apps {
FORCE3DPA::FORCE3DPA(const RunParams &params) : FORCE3DPA(params, false) {}
FORCE3DPA::FORCE3DPA(const RunParams &params, bool transpose)
    : KernelBase(transpose ? Apps_FORCE3DPA_TRANSPOSE : Apps_FORCE3DPA, params),
      m_transpose(transpose) {
  setDefaultProblemSize(8000 * fpa::D1D * fpa::D1D * fpa::D1D);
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
FORCE3DPA::~FORCE3DPA() {}
void FORCE3DPA::setSize(Index_type target_size, Index_type target_reps) {
  constexpr Index_type d = fpa::D1D, q = fpa::Q1D, l = fpa::L1D;
  // Both operators label size by scalar H1 element dofs, as other PA kernels.
  // The actual L2 and vector H1 lengths differ and are accounted for below.
  m_NE = std::max((target_size + d * d * d / 2) / (d * d * d), Index_type(1));
  m_input_size = m_NE * (m_transpose ? fpa::H1Size : fpa::L2Size);
  m_output_size = m_NE * (m_transpose ? fpa::L2Size : fpa::H1Size);
  setActualProblemSize(m_NE * d * d * d);
  setRunReps(target_reps);
  setItsPerRep(m_NE * q * q * q);
  setKernelsPerRep(1);
  const Index_type basis_size = q * l + 2 * q * d;
  setBytesAllocatedPerRep(
      sizeof(Real_type) *
      (basis_size + fpa::StressSize * m_NE + m_input_size + m_output_size));
  setBytesReadPerRep(sizeof(Real_type) *
                     (basis_size + fpa::StressSize * m_NE + m_input_size));
  setBytesWrittenPerRep(sizeof(Real_type) * m_output_size);
  setBytesModifyWrittenPerRep(0);
  setBytesAtomicModifyWrittenPerRep(0);
  // Algorithmic metadata counts each multiply-add as two FLOPs. Similarity
  // analysis uses measured hardware FLOP/s, not this estimate.
  const Index_type forward =
      2 * q * l * l * l + 2 * q * q * l * l + 2 * q * q * q * l +
      3 * (3 * q * q * q + 6 * d * q * q * q + 6 * d * d * q * q +
           6 * d * d * d * q + 2 * d * d * d);
  const Index_type transpose = 3 * (4 * q * d * d * d + 6 * q * q * d * d +
                                    6 * q * q * q * d + 6 * q * q * q) +
                               2 * l * q * q * q + 2 * l * l * q * q +
                               2 * l * l * l * q;
  setFLOPsPerRep(m_NE * (m_transpose ? transpose : forward));
}
void FORCE3DPA::setUp(VariantID vid, size_t) {
  // Nonuniform basis, full tensor, and input values expose indexing errors.
  // Transpose variants store the same basis values with reversed dimensions.
  {
    auto bl = allocAndInitDataConstForInit(m_BL, fpa::Q1D * fpa::L1D,
                                           Real_type(0), vid);
    auto bh = allocAndInitDataConstForInit(m_BH, fpa::Q1D * fpa::D1D,
                                           Real_type(0), vid);
    auto gh = allocAndInitDataConstForInit(m_GH, fpa::Q1D * fpa::D1D,
                                           Real_type(0), vid);
    for (Index_type q = 0; q < fpa::Q1D; ++q) {
      for (Index_type l = 0; l < fpa::L1D; ++l) {
        const Index_type i = m_transpose ? l + fpa::L1D * q : q + fpa::Q1D * l;
        m_BL[i] = Real_type(1 + q + 2 * l) / 16;
      }
      for (Index_type d = 0; d < fpa::D1D; ++d) {
        const Index_type i = m_transpose ? q + fpa::Q1D * d : d + fpa::D1D * q;
        m_BH[i] = Real_type(2 + 2 * q + d) / 16;
        m_GH[i] = Real_type((q + 1) * (d + 1) - 5) / 16;
      }
    }
  }
  allocAndInitData(m_S, fpa::StressSize * m_NE, vid);
  allocAndInitData(m_X, m_input_size, vid);
  allocAndInitDataConst(m_Y, m_output_size, Real_type(0), vid);
}
void FORCE3DPA::updateChecksum(VariantID vid, size_t) {
  addToChecksum(m_Y, m_output_size, vid);
}
void FORCE3DPA::tearDown(VariantID vid, size_t) {
  deallocData(m_BL, vid);
  deallocData(m_BH, vid);
  deallocData(m_GH, vid);
  deallocData(m_S, vid);
  deallocData(m_X, vid);
  deallocData(m_Y, vid);
}
} // namespace apps
} // namespace rajaperf
