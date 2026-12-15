//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "SCATTERING.hpp"

#include "RAJA/RAJA.hpp"

#include "common/DataUtils.hpp"

#include <algorithm>
#include <cmath>

namespace rajaperf {
namespace apps {

SCATTERING::SCATTERING(const RunParams &params)
    : KernelBase(rajaperf::Apps_SCATTERING, params)
{
  m_num_m = params.getLtimesNumM();
  m_num_groups = params.getLtimesNumG();
  m_num_gs = m_num_groups;
  m_num_gd = m_num_groups;
  m_num_legendre =
      static_cast<Index_type>(std::ceil(std::sqrt(double(m_num_m))));

  setDefaultProblemSize(57344);
  setDefaultReps(20);

  setSize(params.getTargetSize(getDefaultProblemSize()),
          params.getReps(getDefaultReps()));

  setChecksumConsistency(ChecksumConsistency::Consistent);
  setChecksumTolerance(ChecksumTolerance::normal);

  setComplexity(Complexity::N);

  setMaxPerfectLoopDimensions(3);
  setProblemDimensionality(4);

  setUsesFeature(Kernel);

  addVariantTunings();
}

void SCATTERING::setSize(Index_type target_size, Index_type target_reps)
{
  // Problem size is the number of zones.
  m_num_z = std::max(Index_type(1), target_size);

  // Each zone holds 1, 2, or 3 materials.
  m_num_mix = 0;
  for (Index_type z = 0; z < m_num_z; ++z) {
    m_num_mix += 1 + z % 3;
  }

  m_sigs_len = 3 * m_num_legendre * m_num_groups * m_num_groups;
  m_phi_len = m_num_m * m_num_gs * m_num_z;
  m_phi_out_len = m_num_m * m_num_gd * m_num_z;

  const Index_type its = m_num_m * m_num_gd * m_num_gs * m_num_z;
  const Index_type mix_its = m_num_m * m_num_gd * m_num_gs * m_num_mix;

  setActualProblemSize(m_num_z);
  setRunReps(target_reps);

  setItsPerRep(its);
  setKernelsPerRep(1);

  setBytesAllocatedPerRep(
      sizeof(Real_type) * (m_sigs_len + m_num_mix + m_phi_len + m_phi_out_len) +
      sizeof(Int_type) * (m_num_m + 2 * m_num_z + m_num_mix));
  setBytesReadPerRep(sizeof(Real_type) * (its + 2 * mix_its) +
                     sizeof(Int_type) * (3 * its + mix_its));
  setBytesWrittenPerRep(0);
  setBytesModifyWrittenPerRep(sizeof(Real_type) * its);
  setBytesAtomicModifyWrittenPerRep(0);

  setFLOPsPerRep(2 * (its + mix_its));
}

SCATTERING::~SCATTERING() {}

void SCATTERING::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  {
    auto ml_init = allocAndInitDataConstForInit(m_moment_legendre, m_num_m,
                                                Int_type(0), vid);
    auto ms_init = allocAndInitDataConstForInit(m_mix_start, m_num_z,
                                                Int_type(0), vid);
    auto mc_init = allocAndInitDataConstForInit(m_mix_count, m_num_z,
                                                Int_type(0), vid);
    auto mat_init = allocAndInitDataConstForInit(m_material, m_num_mix,
                                                 Int_type(0), vid);
    auto frac_init = allocAndInitDataConstForInit(m_fraction, m_num_mix,
                                                  Real_type(0), vid);

    for (Index_type m = 0; m < m_num_m; ++m) {
      m_moment_legendre[m] = Int_type(std::sqrt(double(m)));
    }
    Index_type pos = 0;
    for (Index_type z = 0; z < m_num_z; ++z) {
      const Int_type nmat = Int_type(1 + z % 3);
      m_mix_start[z] = Int_type(pos);
      m_mix_count[z] = nmat;
      for (Int_type j = 0; j < nmat; ++j) {
        m_material[pos] = Int_type((z + j) % 3);
        m_fraction[pos] = 1.0 / nmat;
        ++pos;
      }
    }
  }
  {
    auto sigs_init = allocAndInitDataConstForInit(m_sigs, m_sigs_len,
                                                  Real_type(0), vid);
    auto phi_init = allocAndInitDataConstForInit(m_phi, m_phi_len,
                                                 Real_type(0), vid);
    for (Index_type i = 0; i < m_sigs_len; ++i) {
      m_sigs[i] = 0.01 + 0.0001 * (i % 97);
    }
    for (Index_type i = 0; i < m_phi_len; ++i) {
      m_phi[i] = 0.2 + 0.001 * (i % 101);
    }
  }
  allocAndInitDataConst(m_phi_out, m_phi_out_len, Real_type(0.1), vid);
}

void SCATTERING::updateChecksum(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  addToChecksum(m_phi_out, m_phi_out_len, vid);
}

void SCATTERING::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_moment_legendre, vid);
  deallocData(m_mix_start, vid);
  deallocData(m_mix_count, vid);
  deallocData(m_material, vid);
  deallocData(m_sigs, vid);
  deallocData(m_fraction, vid);
  deallocData(m_phi, vid);
  deallocData(m_phi_out, vid);
}

} // end namespace apps
} // end namespace rajaperf
