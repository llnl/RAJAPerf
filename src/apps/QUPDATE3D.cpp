//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "QUPDATE3D.hpp"

#include "RAJA/RAJA.hpp"

#include "common/DataUtils.hpp"

#include <algorithm>
#include <limits>

namespace rajaperf {
namespace apps {

QUPDATE3D::QUPDATE3D(const RunParams &params)
    : KernelBase(rajaperf::Apps_QUPDATE3D, params)
{
  Index_type NE_default = 8000;
  setDefaultProblemSize(NE_default * qupdate::NQ);
  setDefaultReps(20);

  setSize(params.getTargetSize(getDefaultProblemSize()),
          params.getReps(getDefaultReps()));

  // Laghos parameters for this quadrature update.
  m_use_viscosity = true;
  m_use_vorticity = false;
  m_h0 = 0.5;
  m_h1order = 2.0;
  m_cfl = 0.5;

  setChecksumConsistency(ChecksumConsistency::Consistent);
  setChecksumTolerance(ChecksumTolerance::normal);

  setComplexity(Complexity::N);

  setMaxPerfectLoopDimensions(1);
  setProblemDimensionality(1);

  setUsesFeature(Forall);
  setUsesFeature(Reduction);

  addVariantTunings();
}

void QUPDATE3D::setSize(Index_type target_size, Index_type target_reps)
{
  m_NE = std::max(Index_type(1), (target_size + qupdate::NQ / 2) / qupdate::NQ);
  const Index_type n = m_NE * qupdate::NQ;

  setActualProblemSize(n);
  setRunReps(target_reps);

  setItsPerRep(n);
  setKernelsPerRep(2);

  setBytesAllocatedPerRep(sizeof(Real_type) * (39 * n + m_NE + qupdate::NQ));
  // Physics reads 27 matrix entries, density, energy, gamma and weight per
  // point. The following reduction reads the updated timestep once more.
  setBytesReadPerRep(sizeof(Real_type) * 32 * n);
  setBytesWrittenPerRep(sizeof(Real_type) * 9 * n);
  setBytesModifyWrittenPerRep(sizeof(Real_type) * n);
  setBytesAtomicModifyWrittenPerRep(0);

  // Eigen/singular-value iterations and branches have data-dependent work,
  // so no constant algorithmic FLOP estimate is given.
  setFLOPsPerRep(0);
}

QUPDATE3D::~QUPDATE3D() {}

void QUPDATE3D::setUp(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  const Index_type n = getActualProblemSize();
  {
    auto gamma_init = allocAndInitDataConstForInit(m_gamma, m_NE, Real_type(0), vid);
    auto weights_init = allocAndInitDataConstForInit(m_weights, qupdate::NQ, Real_type(0), vid);
    auto J_init = allocAndInitDataConstForInit(m_J, 9 * n, Real_type(0), vid);
    auto rho_init = allocAndInitDataConstForInit(m_rho, n, Real_type(0), vid);
    auto energy_init = allocAndInitDataConstForInit(m_energy, n, Real_type(0), vid);
    auto grad_v_init = allocAndInitDataConstForInit(m_grad_v, 9 * n, Real_type(0), vid);
    auto J0inv_init = allocAndInitDataConstForInit(m_J0inv, 9 * n, Real_type(0), vid);

    // Tensor-product 4-point Gauss weights on [0,1]. Inputs represent a
    // deformed mesh with smooth density/energy and signed velocity gradients.
    const Real_type w[4] = {0.1739274225687269, 0.3260725774312731,
                            0.3260725774312731, 0.1739274225687269};
    for (Index_type q = 0; q < qupdate::NQ; ++q) {
      m_weights[q] = w[q % 4] * w[(q / 4) % 4] * w[q / 16];
    }
    for (Index_type e = 0; e < m_NE; ++e) {
      m_gamma[e] = 1.4 + 0.01 * (e % 7);
    }
    for (Index_type i = 0; i < n; ++i) {
      Real_type *Jm = m_J + 9 * i, *Ji = m_J0inv + 9 * i, *G = m_grad_v + 9 * i;
      const Real_type u = Real_type(i % 97) / 97;
      for (int c = 0; c < 3; ++c) {
        for (int r = 0; r < 3; ++r) {
          Jm[r + 3 * c] = (r == c) ? 0.45 + 0.025 * c + 0.05 * u
                                   : 0.015 * (r - c) * (u + 0.25);
          Ji[r + 3 * c] = (r == c) ? 2.0 : 0.0;
          // Different compression/expansion and shear states within a warp.
          const Real_type sign = (i % 5 < 3) ? -1.0 : 1.0;
          G[r + 3 * c] = (r == c) ? sign * (0.02 + 0.03 * u) * (c + 1)
                                  : 0.01 * (r - c) * (1 - u);
        }
      }
      if (i % 11 == 0) {
        for (int k = 0; k < 9; ++k) { G[k] = 0; }
      }
      m_rho[i] = m_weights[i % qupdate::NQ] * 0.125 * (1 + 0.2 * u);
      m_energy[i] = 2.0 + 0.5 * u;
    }
  }
  allocAndInitDataConst(m_dt, n, std::numeric_limits<Real_type>::infinity(), vid);
  allocAndInitDataConst(m_stress, 9 * n, Real_type(0), vid);
  m_min_dt = std::numeric_limits<Real_type>::infinity();
}

void QUPDATE3D::updateChecksum(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  addToChecksum(m_stress, 9 * getActualProblemSize(), vid);
  addToChecksum(m_dt, getActualProblemSize(), vid);
  addToChecksum(m_min_dt);
}

void QUPDATE3D::tearDown(VariantID vid, size_t RAJAPERF_UNUSED_ARG(tune_idx))
{
  deallocData(m_gamma, vid);
  deallocData(m_weights, vid);
  deallocData(m_J, vid);
  deallocData(m_rho, vid);
  deallocData(m_energy, vid);
  deallocData(m_grad_v, vid);
  deallocData(m_J0inv, vid);
  deallocData(m_dt, vid);
  deallocData(m_stress, vid);
}

} // end namespace apps
} // end namespace rajaperf
