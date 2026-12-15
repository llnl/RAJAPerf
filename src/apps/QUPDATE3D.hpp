//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// Laghos 3D quadrature-point physics update (equation of state, artificial
/// viscosity, stress * J^-T and time step estimate) followed by the global
/// minimum time step reduction.
///
/// Based on Laghos QUpdate::UpdateQuadratureData (QUpdateBody<3>).
/// Reference implementation - Laghos (LLNL-CODE-734707)
/// https://github.com/CEED/Laghos/blob/master/laghos_qupdate.cpp
/// Small dense-matrix routines are from MFEM linalg/kernels.hpp and live in
/// QUPDATE3D_BODY.hpp.
///
/// Problem size counts quadrature points (NQ = 64 per element). Matrices are
/// point-contiguous column-major; stress output is component-major.
///
/// for (Index_type i = 0; i < NE*NQ; ++i) {   // QUPDATE3D_Physics
///   const Index_type e = i / NQ, q = i % NQ;
///   detJ, Jinv          <- J(e,q)
///   rho, p, sound speed <- rho0DetJ0w, energy, gamma(e), weight(q)
///   stress = -p I + visc_coeff * sym(grad_v Jinv)  (eigenvalues for mu,
///                                                    compression direction)
///   dt(e,q)  = min(dt(e,q), cfl / (S/h_min + 2.5 visc/(rho h_min^2)))
///   stressJinvT(vd,gd,e,q) = weight * detJ * (stress Jinv^T)(vd,gd)
/// }
/// min_dt = infinity;
/// for (Index_type i = 0; i < NE*NQ; ++i) {   // QUPDATE3D_MinDt
///   min_dt = fmin(min_dt, dt[i]);
/// }
///

#ifndef RAJAPerf_Apps_QUPDATE3D_HPP
#define RAJAPerf_Apps_QUPDATE3D_HPP

#define QUPDATE3D_DATA_SETUP                                                   \
  const Index_type NE = m_NE;                                                  \
  Real_ptr gamma = m_gamma;                                                    \
  Real_ptr weights = m_weights;                                                \
  Real_ptr J = m_J;                                                            \
  Real_ptr rho0DetJ0w = m_rho;                                                 \
  Real_ptr energy = m_energy;                                                  \
  Real_ptr grad_v = m_grad_v;                                                  \
  Real_ptr J0inv = m_J0inv;                                                    \
  Real_ptr dt = m_dt;                                                          \
  Real_ptr stress = m_stress;                                                  \
  const bool use_viscosity = m_use_viscosity;                                  \
  const bool use_vorticity = m_use_vorticity;                                  \
  const Real_type h0 = m_h0;                                                   \
  const Real_type h1order = m_h1order;                                         \
  const Real_type cfl = m_cfl;

// Per-quadrature-point physics; i indexes (element, point) as e*NQ + q.
#define QUPDATE3D_BODY                                                         \
  Real_type Jinv[9], stress_local[9], sgrad_v[9], eig_val[3], eig_vec[9];      \
  Real_type compr_dir[3], Jpi[9], ph_dir[3], stressJiT[9];                     \
  qupdate::QUpdateBody<3>(NE, i / qupdate::NQ, qupdate::NQ, i % qupdate::NQ,   \
      use_viscosity, use_vorticity, h0, h1order, cfl,                          \
      std::numeric_limits<Real_type>::infinity(),                              \
      Jinv, stress_local, sgrad_v, eig_val, eig_vec, compr_dir, Jpi, ph_dir,   \
      stressJiT, gamma, weights, J, rho0DetJ0w, energy, grad_v, J0inv,         \
      dt, stress);

#define QUPDATE3D_MINDT_BODY_BASE                                              \
  min_dt = fmin(min_dt, dt[i]);

#define QUPDATE3D_MINDT_BODY_RAJA                                              \
  min_dt.min(dt[i]);

#include "QUPDATE3D_BODY.hpp"

#include "common/KernelBase.hpp"

#include "RAJA/RAJA.hpp"

#include <limits>

namespace rajaperf {
class RunParams;

namespace apps {

namespace qupdate {
constexpr Index_type NQ = 64;  // quadrature points per element (4^3)
} // namespace qupdate

class QUPDATE3D : public KernelBase {
public:
  QUPDATE3D(const RunParams &params);

  ~QUPDATE3D();

  void setSize(Index_type target_size, Index_type target_reps);
  void setUp(VariantID vid, size_t tune_idx);
  void updateChecksum(VariantID vid, size_t tune_idx);
  void tearDown(VariantID vid, size_t tune_idx);

  void defineSeqVariantTunings();
  void defineOpenMPVariantTunings();
  void defineOpenMPTargetVariantTunings();
  void defineCudaVariantTunings();
  void defineHipVariantTunings();
  void defineSyclVariantTunings();

  void runSeqVariant(VariantID vid);
  void runOpenMPVariant(VariantID vid);
  void runOpenMPTargetVariant(VariantID vid);
  void runCudaVariant(VariantID vid);
  void runHipVariant(VariantID vid);
  void runSyclVariant(VariantID vid);

private:
  static const size_t default_gpu_block_size = 256;

  Index_type m_NE;

  Real_ptr m_gamma;
  Real_ptr m_weights;
  Real_ptr m_J;
  Real_ptr m_rho;
  Real_ptr m_energy;
  Real_ptr m_grad_v;
  Real_ptr m_J0inv;
  Real_ptr m_dt;
  Real_ptr m_stress;

  bool m_use_viscosity;
  bool m_use_vorticity;
  Real_type m_h0;
  Real_type m_h1order;
  Real_type m_cfl;

  Real_type m_min_dt;
};

} // end namespace apps
} // end namespace rajaperf

#endif // closing endif for header file include guard
