//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// ENERGY_FUSED kernel reference implementation:
///
/// The six loops of the ENERGY kernel (see ENERGY.hpp) fused into a single
/// loop. Every loop of ENERGY reads and writes only index i, so the fused
/// loop performs the same operations, in the same order, for each i.
/// e_new[i] and q_new[i] are kept in registers between the six steps and
/// each input array element is loaded once.
///
/// for (Index_type i = ibegin; i < iend; ++i ) {
///   const Real_type r_delvc = delvc[i];
///   const Real_type r_pq_old = p_old[i] + q_old[i];
///   const Real_type r_work = work[i];
///   const Real_type r_pHalfStep = pHalfStep[i];
///
///   // ENERGY_BODY1
///   Real_type r_e_new = e_old[i] - 0.5 * r_delvc * r_pq_old + 0.5 * r_work;
///
///   // ENERGY_BODY2
///   Real_type r_q_new;
///   if ( r_delvc > 0.0 ) {
///      r_q_new = 0.0 ;
///   }
///   else {
///      Real_type vhalf = 1.0 / (1.0 + compHalfStep[i]) ;
///      Real_type ssc = ( pbvc[i] * r_e_new
///         + vhalf * vhalf * bvc[i] * r_pHalfStep ) / rho0 ;
///      if ( ssc <= 0.1111111e-36 ) {
///         ssc = 0.3333333e-18 ;
///      } else {
///         ssc = sqrt(ssc) ;
///      }
///      r_q_new = (ssc*ql_old[i] + qq_old[i]) ;
///   }
///
///   // ENERGY_BODY3
///   r_e_new = r_e_new + 0.5 * r_delvc
///             * ( 3.0*(r_pq_old)
///                 - 4.0*(r_pHalfStep + r_q_new)) ;
///
///   // ENERGY_BODY4
///   r_e_new += 0.5 * r_work;
///   if ( fabs(r_e_new) < e_cut ) { r_e_new = 0.0  ; }
///   if ( r_e_new  < emin ) { r_e_new = emin ; }
///
///   // ENERGY_BODY5
///   const Real_type r_p_new = p_new[i];
///   Real_type q_tilde ;
///   if (r_delvc > 0.0) {
///      q_tilde = 0. ;
///   }
///   else {
///      Real_type ssc = ( pbvc[i] * r_e_new
///          + vnewc[i] * vnewc[i] * bvc[i] * r_p_new ) / rho0 ;
///      if ( ssc <= 0.1111111e-36 ) {
///         ssc = 0.3333333e-18 ;
///      } else {
///         ssc = sqrt(ssc) ;
///      }
///      q_tilde = (ssc*ql_old[i] + qq_old[i]) ;
///   }
///   r_e_new = r_e_new - ( 7.0*(r_pq_old)
///                        - 8.0*(r_pHalfStep + r_q_new)
///                        + (r_p_new + q_tilde)) * r_delvc / 6.0 ;
///   if ( fabs(r_e_new) < e_cut ) {
///      r_e_new = 0.0  ;
///   }
///   if ( r_e_new  < emin ) {
///      r_e_new = emin ;
///   }
///
///   // ENERGY_BODY6
///   if ( r_delvc <= 0.0 ) {
///      Real_type ssc = ( pbvc[i] * r_e_new
///              + vnewc[i] * vnewc[i] * bvc[i] * r_p_new ) / rho0 ;
///      if ( ssc <= 0.1111111e-36 ) {
///         ssc = 0.3333333e-18 ;
///      } else {
///         ssc = sqrt(ssc) ;
///      }
///      r_q_new = (ssc*ql_old[i] + qq_old[i]) ;
///      if (fabs(r_q_new) < q_cut) r_q_new = 0.0 ;
///   }
///
///   e_new[i] = r_e_new;
///   q_new[i] = r_q_new;
/// }
///

#ifndef RAJAPerf_Apps_ENERGY_FUSED_HPP
#define RAJAPerf_Apps_ENERGY_FUSED_HPP

#define ENERGY_FUSED_DATA_SETUP \
  Real_ptr e_new = m_e_new; \
  Real_ptr e_old = m_e_old; \
  Real_ptr delvc = m_delvc; \
  Real_ptr p_new = m_p_new; \
  Real_ptr p_old = m_p_old; \
  Real_ptr q_new = m_q_new; \
  Real_ptr q_old = m_q_old; \
  Real_ptr work = m_work; \
  Real_ptr compHalfStep = m_compHalfStep; \
  Real_ptr pHalfStep = m_pHalfStep; \
  Real_ptr bvc = m_bvc; \
  Real_ptr pbvc = m_pbvc; \
  Real_ptr ql_old = m_ql_old; \
  Real_ptr qq_old = m_qq_old; \
  Real_ptr vnewc = m_vnewc; \
  const Real_type rho0 = m_rho0; \
  const Real_type e_cut = m_e_cut; \
  const Real_type emin = m_emin; \
  const Real_type q_cut = m_q_cut;

#define ENERGY_FUSED_BODY \
  const Real_type r_delvc = delvc[i]; \
  const Real_type r_pq_old = p_old[i] + q_old[i]; \
  const Real_type r_work = work[i]; \
  const Real_type r_pHalfStep = pHalfStep[i]; \
  /* ENERGY_BODY1 */ \
  Real_type r_e_new = e_old[i] - 0.5 * r_delvc * r_pq_old + 0.5 * r_work; \
  /* ENERGY_BODY2 */ \
  Real_type r_q_new; \
  if ( r_delvc > 0.0 ) { \
     r_q_new = 0.0 ; \
  } \
  else { \
     Real_type vhalf = 1.0 / (1.0 + compHalfStep[i]) ; \
     Real_type ssc = ( pbvc[i] * r_e_new \
        + vhalf * vhalf * bvc[i] * r_pHalfStep ) / rho0 ; \
     if ( ssc <= 0.1111111e-36 ) { \
        ssc = 0.3333333e-18 ; \
     } else { \
        ssc = sqrt(ssc) ; \
     } \
     r_q_new = (ssc*ql_old[i] + qq_old[i]) ; \
  } \
  /* ENERGY_BODY3 */ \
  r_e_new = r_e_new + 0.5 * r_delvc \
            * ( 3.0*(r_pq_old) \
                - 4.0*(r_pHalfStep + r_q_new)) ; \
  /* ENERGY_BODY4 */ \
  r_e_new += 0.5 * r_work; \
  if ( fabs(r_e_new) < e_cut ) { r_e_new = 0.0  ; } \
  if ( r_e_new  < emin ) { r_e_new = emin ; } \
  /* ENERGY_BODY5 */ \
  const Real_type r_p_new = p_new[i]; \
  Real_type q_tilde ; \
  if (r_delvc > 0.0) { \
     q_tilde = 0. ; \
  } \
  else { \
     Real_type ssc = ( pbvc[i] * r_e_new \
         + vnewc[i] * vnewc[i] * bvc[i] * r_p_new ) / rho0 ; \
     if ( ssc <= 0.1111111e-36 ) { \
        ssc = 0.3333333e-18 ; \
     } else { \
        ssc = sqrt(ssc) ; \
     } \
     q_tilde = (ssc*ql_old[i] + qq_old[i]) ; \
  } \
  r_e_new = r_e_new - ( 7.0*(r_pq_old) \
                       - 8.0*(r_pHalfStep + r_q_new) \
                       + (r_p_new + q_tilde)) * r_delvc / 6.0 ; \
  if ( fabs(r_e_new) < e_cut ) { \
     r_e_new = 0.0  ; \
  } \
  if ( r_e_new  < emin ) { \
     r_e_new = emin ; \
  } \
  /* ENERGY_BODY6 */ \
  if ( r_delvc <= 0.0 ) { \
     Real_type ssc = ( pbvc[i] * r_e_new \
             + vnewc[i] * vnewc[i] * bvc[i] * r_p_new ) / rho0 ; \
     if ( ssc <= 0.1111111e-36 ) { \
        ssc = 0.3333333e-18 ; \
     } else { \
        ssc = sqrt(ssc) ; \
     } \
     r_q_new = (ssc*ql_old[i] + qq_old[i]) ; \
     if (fabs(r_q_new) < q_cut) r_q_new = 0.0 ; \
  } \
  e_new[i] = r_e_new; \
  q_new[i] = r_q_new;


#include "common/KernelBase.hpp"

namespace rajaperf
{
class RunParams;

namespace apps
{

class ENERGY_FUSED : public KernelBase
{
public:

  ENERGY_FUSED(const RunParams& params);

  ~ENERGY_FUSED();

  void setSize(Index_type target_size, Index_type target_reps);
  void setUp(VariantID vid, size_t tune_idx);
  void updateChecksum(VariantID vid, size_t tune_idx);
  void tearDown(VariantID vid, size_t tune_idx);

  void defineSeqVariantTunings();
  void defineOpenMPVariantTunings();
  void defineCudaVariantTunings();
  void defineHipVariantTunings();

  void runSeqVariant(VariantID vid);
  void runOpenMPVariant(VariantID vid);

  template < size_t block_size >
  void runCudaVariantImpl(VariantID vid);
  template < size_t block_size >
  void runHipVariantImpl(VariantID vid);

private:
  static const size_t default_gpu_block_size = 256;
  using gpu_block_sizes_type = integer::make_gpu_block_size_list_type<default_gpu_block_size>;

  Real_ptr m_e_new;
  Real_ptr m_e_old;
  Real_ptr m_delvc;
  Real_ptr m_p_new;
  Real_ptr m_p_old;
  Real_ptr m_q_new;
  Real_ptr m_q_old;
  Real_ptr m_work;
  Real_ptr m_compHalfStep;
  Real_ptr m_pHalfStep;
  Real_ptr m_bvc;
  Real_ptr m_pbvc;
  Real_ptr m_ql_old;
  Real_ptr m_qq_old;
  Real_ptr m_vnewc;

  Real_type m_rho0;
  Real_type m_e_cut;
  Real_type m_emin;
  Real_type m_q_cut;
};

} // end namespace apps
} // end namespace rajaperf

#endif // closing endif for header file include guard
