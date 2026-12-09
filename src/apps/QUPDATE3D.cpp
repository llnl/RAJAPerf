// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#include "QUPDATE3D.hpp"
#include "common/DataUtils.hpp"
#include <algorithm>
namespace rajaperf { namespace apps {
QUPDATE3D::QUPDATE3D(const RunParams &params) : KernelBase(Apps_QUPDATE3D, params) {
  setDefaultProblemSize(8000 * qupdate::NQ);
  setDefaultReps(20);
  setSize(params.getTargetSize(getDefaultProblemSize()), params.getReps(getDefaultReps()));
  setChecksumConsistency(ChecksumConsistency::Consistent);
  setChecksumTolerance(ChecksumTolerance::normal);
  setComplexity(Complexity::N);
  setMaxPerfectLoopDimensions(1);
  setProblemDimensionality(1);
  setUsesFeature(Forall);
  setUsesFeature(Reduction);
  addVariantTunings();
}
QUPDATE3D::~QUPDATE3D() {}
void QUPDATE3D::setSize(Index_type target, Index_type reps) {
  m_NE = std::max(Index_type(1), (target+qupdate::NQ/2)/qupdate::NQ);
  const Index_type n = m_NE*qupdate::NQ;
  setActualProblemSize(n);
  setRunReps(reps);
  setItsPerRep(n);
  setKernelsPerRep(2);
  setBytesAllocatedPerRep(sizeof(Real_type)*(39*n + m_NE + qupdate::NQ));
  // Physics reads 27 matrix entries, density, energy, gamma and weight per
  // point. The following reduction reads the updated timestep once more.
  setBytesReadPerRep(sizeof(Real_type)*32*n);
  setBytesWrittenPerRep(sizeof(Real_type)*9*n);
  setBytesModifyWrittenPerRep(sizeof(Real_type)*n);
  setBytesAtomicModifyWrittenPerRep(0);
  // Eigen/singular-value iterations and branches have data-dependent work.
  // No constant algorithmic FLOP estimate; analysis uses hardware counters.
  setFLOPsPerRep(0);
}
qupdate::Data QUPDATE3D::data() const {
  return {m_NE, m_gamma, m_weights, m_J, m_rho, m_energy, m_grad_v,
          m_J0inv, m_dt, m_stress};
}
void QUPDATE3D::setUp(VariantID vid, size_t) {
  const Index_type n=getActualProblemSize();
  {
    auto gamma = allocAndInitDataConstForInit(m_gamma,m_NE,Real_type(0),vid);
    auto weights = allocAndInitDataConstForInit(m_weights,qupdate::NQ,Real_type(0),vid);
    auto jac = allocAndInitDataConstForInit(m_J,9*n,Real_type(0),vid);
    auto rho = allocAndInitDataConstForInit(m_rho,n,Real_type(0),vid);
    auto energy = allocAndInitDataConstForInit(m_energy,n,Real_type(0),vid);
    auto grad = allocAndInitDataConstForInit(m_grad_v,9*n,Real_type(0),vid);
    auto initial = allocAndInitDataConstForInit(m_J0inv,9*n,Real_type(0),vid);
    // Tensor-product 4-point Gauss weights on [0,1]. Inputs represent a
    // deformed mesh with smooth density/energy and signed velocity gradients.
    const Real_type w[4]={0.1739274225687269,0.3260725774312731,
                         0.3260725774312731,0.1739274225687269};
    for (Index_type q=0;q<qupdate::NQ;++q)
      m_weights[q]=w[q%4]*w[(q/4)%4]*w[q/16];
    for (Index_type e=0;e<m_NE;++e) m_gamma[e]=1.4+0.01*(e%7);
    for (Index_type i=0;i<n;++i) {
      Real_type *J=m_J+9*i, *Ji=m_J0inv+9*i, *G=m_grad_v+9*i;
      const Real_type u=Real_type(i%97)/97;
      for (int c=0;c<3;++c) for (int r=0;r<3;++r) {
        J[r+3*c]=(r==c) ? 0.45+0.025*c+0.05*u : 0.015*(r-c)*(u+0.25);
        Ji[r+3*c]=(r==c) ? 2.0 : 0.0;
        // Different compression/expansion and shear states within a warp.
        const Real_type sign=(i%5<3) ? -1.0 : 1.0;
        G[r+3*c]=(r==c) ? sign*(0.02+0.03*u)*(c+1) : 0.01*(r-c)*(1-u);
      }
      if (i%11==0) for (int k=0;k<9;++k) G[k]=0;
      m_rho[i]=m_weights[i%qupdate::NQ]*0.125*(1+0.2*u);
      m_energy[i]=2.0+0.5*u;
    }
  }
  allocAndInitDataConst(m_dt,n,std::numeric_limits<Real_type>::infinity(),vid);
  allocAndInitDataConst(m_stress,9*n,Real_type(0),vid);
  m_min_dt=std::numeric_limits<Real_type>::infinity();
}
void QUPDATE3D::updateChecksum(VariantID vid, size_t) {
  addToChecksum(m_stress,9*getActualProblemSize(),vid);
  addToChecksum(m_dt,getActualProblemSize(),vid);
  addToChecksum(m_min_dt);
}
void QUPDATE3D::tearDown(VariantID vid, size_t) {
  for (Real_ptr *p : {&m_gamma,&m_weights,&m_J,&m_rho,&m_energy,
                      &m_grad_v,&m_J0inv,&m_dt,&m_stress}) deallocData(*p,vid);
}
}}
