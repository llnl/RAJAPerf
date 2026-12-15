//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "QINTERP3D_DET.hpp"

#include "RAJA/RAJA.hpp"

#include "AppsData.hpp"
#include "common/DataUtils.hpp"

#include <algorithm>
#include <vector>

namespace rajaperf {
namespace apps {

QINTERP3D_DET::QINTERP3D_DET(const RunParams &params)
    : KernelBase(rajaperf::Apps_QINTERP3D_DET, params)
{
  Index_type NE_default = 8000;
  setDefaultProblemSize(NE_default * qidet::ND);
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

void QINTERP3D_DET::setSize(Index_type target_size, Index_type target_reps)
{
  // Problem size counts scalar Q2 element dofs, as other PA kernels do.
  m_NE = std::max(Index_type(1), (target_size + qidet::ND / 2) / qidet::ND);

  setActualProblemSize(m_NE * qidet::ND);
  setRunReps(target_reps);

  setItsPerRep(m_NE);
  setKernelsPerRep(1);

  const Index_type input_size = qidet::VDIM * qidet::ND * m_NE;
  const Index_type output_size = 1 * qidet::NQ * m_NE;
  setBytesAllocatedPerRep(sizeof(Real_type) *
                          (2 * qidet::Q1D * qidet::D1D + input_size + output_size));
  setBytesReadPerRep(sizeof(Real_type) * (input_size + 24 * m_NE));
  setBytesWrittenPerRep(sizeof(Real_type) * output_size);
  setBytesModifyWrittenPerRep(0);
  setBytesAtomicModifyWrittenPerRep(0);

  // Tensor contractions, with each multiply-add counted as two FLOPs.
  setFLOPsPerRep(m_NE * 8240);
}

QINTERP3D_DET::~QINTERP3D_DET() {}

void QINTERP3D_DET::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  {
    
    auto b_init = allocAndInitDataConstForInit(m_B, qidet::Q1D * qidet::D1D,
                                               Real_type(0), vid);
    auto g_init = allocAndInitDataConstForInit(m_G, qidet::Q1D * qidet::D1D,
                                               Real_type(0), vid);
    setQ2Basis1D(m_B, m_G);
  }
  {
    auto x_init = allocAndInitDataConstForInit(m_X, qidet::VDIM * qidet::ND * m_NE,
                                               Real_type(0), vid);
    setQ2ElementVector(m_NE, m_X);
  }
  allocAndInitDataConst(m_Y, 1 * qidet::NQ * m_NE, Real_type(0), vid);
}

void QINTERP3D_DET::updateChecksum(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  addToChecksum(m_Y, 1 * qidet::NQ * m_NE, vid);
}

void QINTERP3D_DET::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_B, vid);
  deallocData(m_G, vid);
  deallocData(m_X, vid);
  deallocData(m_Y, vid);
}

} // end namespace apps
} // end namespace rajaperf
