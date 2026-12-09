// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#ifndef RAJAPerf_Apps_QUPDATE3D_HPP
#define RAJAPerf_Apps_QUPDATE3D_HPP
#include "QUPDATE3D-Kernels.hpp"
#include "common/KernelBase.hpp"
namespace rajaperf { namespace apps {
/** Laghos 3D quadrature physics followed by the global minimum timestep.
 * Size counts quadrature points (64 per element), rather than nodal dofs.
 * Matrices are point-contiguous column-major; stress is component-major.
 */
class QUPDATE3D : public KernelBase {
public:
  explicit QUPDATE3D(const RunParams&);
  ~QUPDATE3D();
  void setSize(Index_type, Index_type);
  void setUp(VariantID, size_t);
  void updateChecksum(VariantID, size_t);
  void tearDown(VariantID, size_t);
  void defineSeqVariantTunings();
  void defineHipVariantTunings();
  void runSeqVariant(VariantID);
  void runHipVariant(VariantID);
private:
  qupdate::Data data() const;
  Index_type m_NE;
  Real_ptr m_gamma=nullptr, m_weights=nullptr, m_J=nullptr, m_rho=nullptr;
  Real_ptr m_energy=nullptr, m_grad_v=nullptr, m_J0inv=nullptr;
  Real_ptr m_dt=nullptr, m_stress=nullptr;
  Real_type m_min_dt;
};
}}
#endif
