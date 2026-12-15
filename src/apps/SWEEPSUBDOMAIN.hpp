//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// Diamond-difference transport sweep over one subdomain for one octant:
/// each zone's angular flux depends on its upwind i, j and k neighbors
/// through the face fluxes, so zones on the hyperplane i + j + k = h are
/// independent and hyperplanes are processed in order.
///
/// Based on Kripke's Kernel::sweepSubdomain (ZGD layout).
/// Reference implementation - Kripke
/// https://github.com/LLNL/Kripke/blob/develop/src/Kripke/Kernel/SweepSubdomain.cpp
///
/// for (Index_type g = 0; g < num_g; ++g) {
///   for (Index_type d = 0; d < num_d; ++d) {
///     for (Index_type k = 0; k < nk; ++k) {
///       for (Index_type j = 0; j < nj; ++j) {
///         for (Index_type i = 0; i < ni; ++i) {
///           Real_type xcos_dxi = 2.0 * xcos[d] / dx[i];
///           Real_type ycos_dyj = 2.0 * ycos[d] / dy[j];
///           Real_type zcos_dzk = 2.0 * zcos[d] / dz[k];
///           Real_type psi_d_g_z = (rhs(d,g,z) + psi_lf(d,g,j,k) * xcos_dxi +
///                                  psi_fr(d,g,i,k) * ycos_dyj +
///                                  psi_bo(d,g,i,j) * zcos_dzk) /
///                                 (xcos_dxi + ycos_dyj + zcos_dzk + sigt(g,z));
///           psi(d,g,z) = psi_d_g_z;
///           psi_lf(d,g,j,k) = 2.0 * psi_d_g_z - psi_lf(d,g,j,k);
///           psi_fr(d,g,i,k) = 2.0 * psi_d_g_z - psi_fr(d,g,i,k);
///           psi_bo(d,g,i,j) = 2.0 * psi_d_g_z - psi_bo(d,g,i,j);
///         }
///       }
///     }
///   }
/// }
///

#ifndef RAJAPerf_Apps_SWEEPSUBDOMAIN_HPP
#define RAJAPerf_Apps_SWEEPSUBDOMAIN_HPP

#define SWEEPSUBDOMAIN_DATA_SETUP                                              \
  const Index_type ni = m_ni;                                                  \
  const Index_type nj = m_nj;                                                  \
  const Index_type nk = m_nk;                                                  \
  const Index_type num_d = m_num_d;                                            \
  const Index_type num_g = m_num_g;                                            \
  Real_ptr xcos = m_xcos;                                                      \
  Real_ptr ycos = m_ycos;                                                      \
  Real_ptr zcos = m_zcos;                                                      \
  Real_ptr dx = m_dx;                                                          \
  Real_ptr dy = m_dy;                                                          \
  Real_ptr dz = m_dz;                                                          \
  Real_ptr sigt = m_sigt;                                                      \
  Real_ptr rhs = m_rhs;                                                        \
  Real_ptr psi = m_psi;                                                        \
  Real_ptr psi_lf = m_psi_lf;                                                  \
  Real_ptr psi_fr = m_psi_fr;                                                  \
  Real_ptr psi_bo = m_psi_bo;

// Zone (i, j, k) of the sweep for direction d and group g, ZGD layout
// (direction fastest, then group, then zone).
#define SWEEPSUBDOMAIN_BODY                                                    \
  const Real_type xcos_dxi = 2.0 * xcos[d] / dx[i];                            \
  const Real_type ycos_dyj = 2.0 * ycos[d] / dy[j];                            \
  const Real_type zcos_dzk = 2.0 * zcos[d] / dz[k];                            \
  const Index_type z = i + ni * (j + nj * k);                                  \
  const Index_type dgz = d + num_d * (g + num_g * z);                          \
  const Index_type lf = d + num_d * (g + num_g * (j + nj * k));                \
  const Index_type fr = d + num_d * (g + num_g * (i + ni * k));                \
  const Index_type bo = d + num_d * (g + num_g * (i + ni * j));                \
  const Real_type psi_d_g_z =                                                  \
      (rhs[dgz] + psi_lf[lf] * xcos_dxi + psi_fr[fr] * ycos_dyj +              \
       psi_bo[bo] * zcos_dzk) /                                                \
      (xcos_dxi + ycos_dyj + zcos_dzk + sigt[g + num_g * z]);                  \
  psi[dgz] = psi_d_g_z;                                                        \
  psi_lf[lf] = 2.0 * psi_d_g_z - psi_lf[lf];                                   \
  psi_fr[fr] = 2.0 * psi_d_g_z - psi_fr[fr];                                   \
  psi_bo[bo] = 2.0 * psi_d_g_z - psi_bo[bo];

#include "common/KernelBase.hpp"

#include "RAJA/RAJA.hpp"

namespace rajaperf {
class RunParams;

namespace apps {

class SWEEPSUBDOMAIN : public KernelBase {
public:
  SWEEPSUBDOMAIN(const RunParams &params);

  ~SWEEPSUBDOMAIN();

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
  // GPU blocks are (bx, by) = (min(ni, 1024), min(nj, 1024 / bx)) threads
  // tiling the i-j plane of one (direction, group) sweep.
  static const Index_type max_gpu_block_size = 1024;

  Index_type m_ni;
  Index_type m_nj;
  Index_type m_nk;
  Index_type m_num_d;
  Index_type m_num_g;

  Index_type m_input_len;
  Index_type m_output_len;

  // m_input holds xcos, ycos, zcos, dx, dy, dz, sigt, rhs (read only);
  // m_output holds psi and the three face fluxes (written).
  Real_ptr m_input;
  Real_ptr m_output;

  Real_ptr m_xcos;
  Real_ptr m_ycos;
  Real_ptr m_zcos;
  Real_ptr m_dx;
  Real_ptr m_dy;
  Real_ptr m_dz;
  Real_ptr m_sigt;
  Real_ptr m_rhs;
  Real_ptr m_psi;
  Real_ptr m_psi_lf;
  Real_ptr m_psi_fr;
  Real_ptr m_psi_bo;
};

} // end namespace apps
} // end namespace rajaperf

#endif // closing endif for header file include guard
