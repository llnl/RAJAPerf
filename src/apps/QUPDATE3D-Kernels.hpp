// Derived from Laghos (LLNL-CODE-734707) and MFEM (LLNL-CODE-806117).
// Copyright (c) Lawrence Livermore National Security, LLC.
// SPDX-License-Identifier: BSD-3-Clause
#ifndef RAJAPerf_Apps_QUPDATE3D_KERNELS_HPP
#define RAJAPerf_Apps_QUPDATE3D_KERNELS_HPP
#include "QUPDATE3D-Math.hpp"
namespace rajaperf { namespace apps { namespace qupdate {
constexpr Index_type NQ = 64;
RAJA_HOST_DEVICE inline Real_type smooth_step_01(Real_type x, Real_type eps)
{
   const Real_type y = (x + eps) / (2.0 * eps);
   if (y < 0.0) { return 0.0; }
   if (y > 1.0) { return 1.0; }
   return (3.0 - 2.0 * y) * y * y;
}

template<int H, int W, typename T>
RAJA_HOST_DEVICE inline
Real_type Trace(const T * __restrict__ data)
{
   Real_type t = 0.0;
   for (int i = 0; i < W; i++) { t += data[i+i*H]; }
   return t;
}

template<int H, int W, typename T>
RAJA_HOST_DEVICE static inline
void SFNorm(Real_type &scale_factor, Real_type &scaled_fnorm2,
            const T * __restrict__ data)
{
   int i;
   constexpr int hw = H * W;
   T max_norm = 0.0, entry, fnorm2;

   for (i = 0; i < hw; i++)
   {
      entry = fabs(data[i]);
      if (entry > max_norm)
      {
         max_norm = entry;
      }
   }

   if (max_norm == 0.0)
   {
      scale_factor = scaled_fnorm2 = 0.0;
      return;
   }

   fnorm2 = 0.0;
   for (i = 0; i < hw; i++)
   {
      entry = data[i] / max_norm;
      fnorm2 += entry * entry;
   }

   scale_factor = max_norm;
   scaled_fnorm2 = fnorm2;
}

template<int H, int W, typename T>
RAJA_HOST_DEVICE inline
Real_type FNorm(const T * __restrict__ data)
{
   Real_type s, n2;
   SFNorm<H,W>(s, n2, data);
   return s*sqrt(n2);
}

template<int DIM> RAJA_HOST_DEVICE static inline
void QUpdateBody(const int NE, const int e,
                 const int NQ, const int q,
                 const bool use_viscosity,
                 const bool use_vorticity,
                 const Real_type h0,
                 const Real_type h1order,
                 const Real_type cfl,
                 const Real_type infinity,
                 Real_type* __restrict__ Jinv,
                 Real_type* __restrict__ stress,
                 Real_type* __restrict__ sgrad_v,
                 Real_type* __restrict__ eig_val_data,
                 Real_type* __restrict__ eig_vec_data,
                 Real_type* __restrict__ compr_dir,
                 Real_type* __restrict__ Jpi,
                 Real_type* __restrict__ ph_dir,
                 Real_type* __restrict__ stressJiT,
                 const Real_type* __restrict__ d_gamma,
                 const Real_type* __restrict__ d_weights,
                 const Real_type* __restrict__ d_Jacobians,
                 const Real_type* __restrict__ d_rho0DetJ0w,
                 const Real_type* __restrict__ d_e_quads,
                 const Real_type* __restrict__ d_grad_v_ext,
                 const Real_type* __restrict__ d_Jac0inv,
                 Real_type *d_dt_est,
                 Real_type *d_stressJinvT)
{
   constexpr int DIM2 = DIM*DIM;
   Real_type min_detJ = infinity;

   const int eq = e * NQ + q;
   const Real_type gamma = d_gamma[e];
   const Real_type weight =  d_weights[q];
   const Real_type inv_weight = 1. / weight;
   const Real_type *J = d_Jacobians + DIM2*(NQ*e + q);
   const Real_type detJ = kernels::Det<DIM>(J);
   min_detJ = fmin(min_detJ, detJ);
   kernels::CalcInverse<DIM>(J, Jinv);
   const Real_type R = inv_weight * d_rho0DetJ0w[eq] / detJ;
   const Real_type E = fmax(0.0, d_e_quads[eq]);
   const Real_type P = (gamma - 1.0) * R * E;
   const Real_type S = sqrt(gamma * (gamma - 1.0) * E);
   for (int k = 0; k < DIM2; k++) { stress[k] = 0.0; }
   for (int d = 0; d < DIM; d++) { stress[d*DIM+d] = -P; }
   Real_type visc_coeff = 0.0;
   if (use_viscosity)
   {
      // Compression-based length scale at the point. The first
      // eigenvector of the symmetric velocity gradient gives the
      // direction of maximal compression. This is used to define the
      // relative change of the initial length scale.
      const Real_type *dV = d_grad_v_ext + DIM2*(NQ*e + q);
      kernels::Mult(DIM, DIM, DIM, dV, Jinv, sgrad_v);

      Real_type vorticity_coeff = 1.0;
      if (use_vorticity)
      {
         const Real_type grad_norm = FNorm<DIM,DIM>(sgrad_v);
         const Real_type div_v = fabs(Trace<DIM,DIM>(sgrad_v));
         vorticity_coeff = (grad_norm > 0.0) ? div_v / grad_norm : 1.0;
      }

      kernels::Symmetrize(DIM, sgrad_v);
      if (DIM == 1)
      {
         eig_val_data[0] = sgrad_v[0];
         eig_vec_data[0] = 1.;
      }
      else
      {
         kernels::CalcEigenvalues<DIM>(sgrad_v, eig_val_data, eig_vec_data);
      }
      for (int k=0; k<DIM; k++) { compr_dir[k] = eig_vec_data[k]; }
      // Computes the initial->physical transformation Jacobian.
      kernels::Mult(DIM, DIM, DIM, J, d_Jac0inv + eq*DIM*DIM, Jpi);
      kernels::Mult(DIM, DIM, Jpi, compr_dir, ph_dir);
      // Change of the initial mesh size in the compression direction.
      const Real_type ph_dir_nl2 = kernels::Norml2(DIM, ph_dir);
      const Real_type compr_dir_nl2 = kernels::Norml2(DIM, compr_dir);
      const Real_type H = h0 * ph_dir_nl2 / compr_dir_nl2;
      // Measure of maximal compression.
      const Real_type mu = eig_val_data[0];
      visc_coeff = 2.0 * R * H * H * fabs(mu);
      // The following represents a "smooth" version of the statement
      // "if (mu < 0) visc_coeff += 0.5 rho h sound_speed".  Note that
      // eps must be scaled appropriately if a different unit system is
      // being used.
      const Real_type eps = 1e-12;
      visc_coeff += 0.5 * R * H  * S * vorticity_coeff *
                    (1.0 - smooth_step_01(mu-2.0*eps, eps));
      kernels::Add(DIM, DIM, visc_coeff, stress, sgrad_v, stress);
   }
   // Time step estimate at the point. Here the more relevant length
   // scale is related to the actual mesh deformation; we use the min
   // singular value of the ref->physical Jacobian. In addition, the
   // time step estimate should be aware of the presence of shocks.
   const Real_type sv = kernels::CalcSingularvalue<DIM>(J, DIM - 1);
   const Real_type h_min = sv / h1order;
   const Real_type ih_min = 1. / h_min;
   const Real_type irho_ih_min_sq = ih_min * ih_min / R ;
   const Real_type idt = S * ih_min + 2.5 * visc_coeff * irho_ih_min_sq;
   if (min_detJ < 0.0)
   {
      // This will force repetition of the step with smaller dt.
      d_dt_est[eq] = 0.0;
   }
   else
   {
      if (idt > 0.0)
      {
         const Real_type cfl_inv_dt = cfl / idt;
         d_dt_est[eq] = fmin(d_dt_est[eq], cfl_inv_dt);
      }
   }
   // Quadrature data for partial assembly of the force operator.
   kernels::MultABt(DIM, DIM, DIM, stress, Jinv, stressJiT);
   for (int k = 0; k < DIM2; k++) { stressJiT[k] *= weight * detJ; }
   for (int vd = 0 ; vd < DIM; vd++)
   {
      for (int gd = 0; gd < DIM; gd++)
      {
         const int offset = eq + NQ*NE*(gd + vd*DIM);
         d_stressJinvT[offset] = stressJiT[vd + gd*DIM];
      }
   }
}

struct Data {
  Index_type NE;
  const Real_type *gamma, *weights, *J, *rho0DetJ0w, *energy, *grad_v, *J0inv;
  Real_type *dt, *stress;
  bool viscosity = true, vorticity = false;
  Real_type h0 = 0.5, h1order = 2.0, cfl = 0.5;
  RAJA_HOST_DEVICE void operator()(Index_type i) const {
    Real_type Jinv[9], stress_local[9], sgrad_v[9], eig_val[3], eig_vec[9];
    Real_type compr_dir[3], Jpi[9], ph_dir[3], stressJiT[9];
    QUpdateBody<3>(NE, i/NQ, NQ, i%NQ, viscosity, vorticity, h0, h1order,
      cfl, std::numeric_limits<Real_type>::infinity(), Jinv, stress_local,
      sgrad_v, eig_val, eig_vec, compr_dir, Jpi, ph_dir, stressJiT,
      gamma, weights, J, rho0DetJ0w, energy, grad_v, J0inv, dt, stress);
  }
};
}}}
#endif
