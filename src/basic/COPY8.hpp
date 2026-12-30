//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// COPY8 kernel reference implementation:
///
/// for (Index_type i = ibegin; i < iend; ++i ) {
///   y0[i] = x0[i] ;
///   y1[i] = x1[i] ;
///   y2[i] = x2[i] ;
///   y3[i] = x3[i] ;
///   y4[i] = x4[i] ;
///   y5[i] = x5[i] ;
///   y6[i] = x6[i] ;
///   y7[i] = x7[i] ;
/// }
///

#ifndef RAJAPerf_Basic_COPY8_HPP
#define RAJAPerf_Basic_COPY8_HPP

#define COPY8_DATA_SETUP \
  Real_ptr x0 = m_x0; \
  Real_ptr x1 = m_x1; \
  Real_ptr x2 = m_x2; \
  Real_ptr x3 = m_x3; \
  Real_ptr x4 = m_x4; \
  Real_ptr x5 = m_x5; \
  Real_ptr x6 = m_x6; \
  Real_ptr x7 = m_x7; \
  Real_ptr y0 = m_y0; \
  Real_ptr y1 = m_y1; \
  Real_ptr y2 = m_y2; \
  Real_ptr y3 = m_y3; \
  Real_ptr y4 = m_y4; \
  Real_ptr y5 = m_y5; \
  Real_ptr y6 = m_y6; \
  Real_ptr y7 = m_y7;

#define COPY8_BODY(group_size)  \
  RAJAPERF_NONODR_USE_IF_CUDA(group_size, \
                              x0, x1, x2, x3, x4, x5, x6, x7, \
                              y0, y1, y2, y3, y4, y5, y6, y7 ); \
  static_assert( \
    group_size == 1 || group_size == 2 || \
    group_size == 4 || group_size == 8, \
    "Invalid group_size passed to COPY8_BODY"); \
  if constexpr (group_size == 1) { \
    y0[i] = x0[i] ; \
    y1[i] = x1[i] ; \
    y2[i] = x2[i] ; \
    y3[i] = x3[i] ; \
    y4[i] = x4[i] ; \
    y5[i] = x5[i] ; \
    y6[i] = x6[i] ; \
    y7[i] = x7[i] ; \
  } else if constexpr (group_size == 2) { \
    Real_type t0 = x0[i] ; \
    Real_type t1 = x1[i] ; \
    y0[i] = t0 ; \
    y1[i] = t1 ; \
    t0 = x2[i] ; \
    t1 = x3[i] ; \
    y2[i] = t0 ; \
    y3[i] = t1 ; \
    t0 = x4[i] ; \
    t1 = x5[i] ; \
    y4[i] = t0 ; \
    y5[i] = t1 ; \
    t0 = x6[i] ; \
    t1 = x7[i] ; \
    y6[i] = t0 ; \
    y7[i] = t1 ; \
  } else if constexpr (group_size == 4) { \
    Real_type t0 = x0[i] ; \
    Real_type t1 = x1[i] ; \
    Real_type t2 = x2[i] ; \
    Real_type t3 = x3[i] ; \
    y0[i] = t0 ; \
    y1[i] = t1 ; \
    y2[i] = t2 ; \
    y3[i] = t3 ; \
    t0 = x4[i] ; \
    t1 = x5[i] ; \
    t2 = x6[i] ; \
    t3 = x7[i] ; \
    y4[i] = t0 ; \
    y5[i] = t1 ; \
    y6[i] = t2 ; \
    y7[i] = t3 ; \
  } else if constexpr (group_size == 8) { \
    Real_type t0 = x0[i] ; \
    Real_type t1 = x1[i] ; \
    Real_type t2 = x2[i] ; \
    Real_type t3 = x3[i] ; \
    Real_type t4 = x4[i] ; \
    Real_type t5 = x5[i] ; \
    Real_type t6 = x6[i] ; \
    Real_type t7 = x7[i] ; \
    y0[i] = t0 ; \
    y1[i] = t1 ; \
    y2[i] = t2 ; \
    y3[i] = t3 ; \
    y4[i] = t4 ; \
    y5[i] = t5 ; \
    y6[i] = t6 ; \
    y7[i] = t7 ; \
  }


#include "common/KernelBase.hpp"

namespace rajaperf
{
class RunParams;

namespace basic
{

class COPY8 : public KernelBase
{
public:

  COPY8(const RunParams& params);

  ~COPY8();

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
  using group_sizes_type = integer::list_type<1, 2, 4, 8>;

  Real_ptr m_x0;
  Real_ptr m_x1;
  Real_ptr m_x2;
  Real_ptr m_x3;
  Real_ptr m_x4;
  Real_ptr m_x5;
  Real_ptr m_x6;
  Real_ptr m_x7;
  Real_ptr m_y0;
  Real_ptr m_y1;
  Real_ptr m_y2;
  Real_ptr m_y3;
  Real_ptr m_y4;
  Real_ptr m_y5;
  Real_ptr m_y6;
  Real_ptr m_y7;
};

} // end namespace basic
} // end namespace rajaperf

#endif // closing endif for header file include guard
