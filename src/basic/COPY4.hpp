//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// COPY4 kernel reference implementation:
///
/// for (Index_type i = ibegin; i < iend; ++i ) {
///   y0[i] = x0[i] ;
///   y1[i] = x1[i] ;
///   y2[i] = x2[i] ;
///   y3[i] = x3[i] ;
/// }
///

#ifndef RAJAPerf_Basic_COPY4_HPP
#define RAJAPerf_Basic_COPY4_HPP

#define COPY4_DATA_SETUP \
  Real_ptr x0 = m_x0; \
  Real_ptr x1 = m_x1; \
  Real_ptr x2 = m_x2; \
  Real_ptr x3 = m_x3; \
  Real_ptr y0 = m_y0; \
  Real_ptr y1 = m_y1; \
  Real_ptr y2 = m_y2; \
  Real_ptr y3 = m_y3;

#define COPY4_BODY(group_size)  \
  RAJAPERF_NONODR_USE_IF_CUDA(group_size, \
                              x0, x1, x2, x3, \
                              y0, y1, y2, y3 ); \
  static_assert( \
    group_size == 1 || group_size == 2 || \
    group_size == 4, \
    "Invalid group_size passed to COPY4_BODY"); \
  if constexpr (group_size == 1) { \
    y0[i] = x0[i] ; \
    y1[i] = x1[i] ; \
    y2[i] = x2[i] ; \
    y3[i] = x3[i] ; \
  } else if constexpr (group_size == 2) { \
    Real_type t0 = x0[i] ; \
    Real_type t1 = x1[i] ; \
    y0[i] = t0 ; \
    y1[i] = t1 ; \
    t0 = x2[i] ; \
    t1 = x3[i] ; \
    y2[i] = t0 ; \
    y3[i] = t1 ; \
  } else if constexpr (group_size == 4) { \
    Real_type t0 = x0[i] ; \
    Real_type t1 = x1[i] ; \
    Real_type t2 = x2[i] ; \
    Real_type t3 = x3[i] ; \
    y0[i] = t0 ; \
    y1[i] = t1 ; \
    y2[i] = t2 ; \
    y3[i] = t3 ; \
  }


#include "common/KernelBase.hpp"

namespace rajaperf
{
class RunParams;

namespace basic
{

class COPY4 : public KernelBase
{
public:

  COPY4(const RunParams& params);

  ~COPY4();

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

  template < size_t group_size >
  void runSeqVariantImpl(VariantID vid);
  template < size_t group_size >
  void runOpenMPVariantImpl(VariantID vid);
  template < size_t group_size >
  void runOpenMPTargetVariantImpl(VariantID vid);

  template < size_t group_size, size_t block_size, typename MappingHelper >
  void runCudaVariantImpl(VariantID vid);
  template < size_t group_size, size_t block_size, typename MappingHelper >
  void runHipVariantImpl(VariantID vid);
  template < size_t group_size, size_t work_group_size >
  void runSyclVariantImpl(VariantID vid);

private:
  static const size_t default_gpu_block_size = 256;
  using gpu_block_sizes_type = integer::make_gpu_block_size_list_type<default_gpu_block_size>;
  using group_sizes_type = integer::list_type<1, 2, 4>;

  Real_ptr m_x0;
  Real_ptr m_x1;
  Real_ptr m_x2;
  Real_ptr m_x3;
  Real_ptr m_y0;
  Real_ptr m_y1;
  Real_ptr m_y2;
  Real_ptr m_y3;
};

} // end namespace basic
} // end namespace rajaperf

#endif // closing endif for header file include guard
