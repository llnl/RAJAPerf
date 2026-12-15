//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "SWEEPSUBDOMAIN.hpp"

#include "RAJA/RAJA.hpp"

#include "common/DataUtils.hpp"

#include <algorithm>
#include <cmath>

namespace rajaperf {
namespace apps {

SWEEPSUBDOMAIN::SWEEPSUBDOMAIN(const RunParams &params)
    : KernelBase(rajaperf::Apps_SWEEPSUBDOMAIN, params)
{
  m_num_d = params.getLtimesNumD();
  m_num_g = params.getLtimesNumG();

  setDefaultProblemSize(57344);
  setDefaultReps(20);

  setSize(params.getTargetSize(getDefaultProblemSize()),
          params.getReps(getDefaultReps()));

  setChecksumConsistency(ChecksumConsistency::Consistent);
  setChecksumTolerance(ChecksumTolerance::normal);

  setComplexity(Complexity::N);

  setMaxPerfectLoopDimensions(2);
  setProblemDimensionality(3);

  setUsesFeature(Kernel);

  addVariantTunings();
}

void SWEEPSUBDOMAIN::setSize(Index_type target_size, Index_type target_reps)
{
  // Problem size is the number of zones in a 7:4:4 subdomain.
  const Index_type side = std::max(
      Index_type(1), Index_type(std::llround(std::cbrt(double(target_size) / 112))));
  m_ni = 7 * side;
  m_nj = 4 * side;
  m_nk = 4 * side;

  const Index_type nz = m_ni * m_nj * m_nk;
  const Index_type nflux = m_num_d * m_num_g * nz;
  const Index_type nface =
      m_num_d * m_num_g * (m_ni * m_nj + m_ni * m_nk + m_nj * m_nk);

  m_input_len = 3 * m_num_d + m_ni + m_nj + m_nk + m_num_g * nz + nflux;
  m_output_len = nflux + nface;

  setActualProblemSize(nz);
  setRunReps(target_reps);

  setItsPerRep(nflux);
  setKernelsPerRep(1);

  setBytesAllocatedPerRep(sizeof(Real_type) * (m_input_len + m_output_len));
  setBytesReadPerRep(sizeof(Real_type) * 8 * nflux);
  setBytesWrittenPerRep(sizeof(Real_type) * nflux);
  setBytesModifyWrittenPerRep(sizeof(Real_type) * 3 * nflux);
  setBytesAtomicModifyWrittenPerRep(0);

  setFLOPsPerRep(22 * nflux);
}

SWEEPSUBDOMAIN::~SWEEPSUBDOMAIN() {}

void SWEEPSUBDOMAIN::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  const Index_type nz = m_ni * m_nj * m_nk;
  const Index_type nflux = m_num_d * m_num_g * nz;

  {
    auto in_init = allocAndInitDataConstForInit(m_input, m_input_len,
                                                Real_type(0), vid);
    Index_type o = 0;
    for (Index_type c = 0; c < 3; ++c) {
      for (Index_type d = 0; d < m_num_d; ++d) {
        m_input[o++] = 0.2 + 0.6 * double((d * 7 + c * 11) % 29) / 29;
      }
    }
    for (Index_type c = 0; c < 3; ++c) {
      const Index_type n = (c == 0) ? m_ni : (c == 1) ? m_nj : m_nk;
      for (Index_type i = 0; i < n; ++i) {
        m_input[o++] = 0.8 + 0.01 * (i % 17);
      }
    }
    for (Index_type i = 0; i < m_num_g * nz; ++i) {
      m_input[o++] = 0.1 + 0.001 * (i % 31);
    }
    for (Index_type i = 0; i < nflux; ++i) {
      m_input[o++] = 0.3 + 0.001 * (i % 127);
    }
  }
  {
    auto out_init = allocAndInitDataConstForInit(m_output, m_output_len,
                                                 Real_type(0), vid);
    for (Index_type i = nflux; i < m_output_len; ++i) {
      m_output[i] = 0.05 + 0.0001 * (i % 43);
    }
  }

  Index_type o = 0;
  m_xcos = m_input + o;  o += m_num_d;
  m_ycos = m_input + o;  o += m_num_d;
  m_zcos = m_input + o;  o += m_num_d;
  m_dx   = m_input + o;  o += m_ni;
  m_dy   = m_input + o;  o += m_nj;
  m_dz   = m_input + o;  o += m_nk;
  m_sigt = m_input + o;  o += m_num_g * nz;
  m_rhs  = m_input + o;

  o = 0;
  m_psi    = m_output + o;  o += nflux;
  m_psi_lf = m_output + o;  o += m_num_d * m_num_g * m_nj * m_nk;
  m_psi_fr = m_output + o;  o += m_num_d * m_num_g * m_ni * m_nk;
  m_psi_bo = m_output + o;
}

void SWEEPSUBDOMAIN::updateChecksum(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  addToChecksum(m_output, m_output_len, vid);
}

void SWEEPSUBDOMAIN::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_input, vid);
  deallocData(m_output, vid);
}

} // end namespace apps
} // end namespace rajaperf
