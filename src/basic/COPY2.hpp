//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// COPY2 kernel reference implementation:
///
/// for (Index_type i = ibegin; i < iend; ++i ) {
///   y0[i] = x0[i] ;
///   y1[i] = x1[i] ;
/// }
///

#ifndef RAJAPerf_Basic_COPY2_HPP
#define RAJAPerf_Basic_COPY2_HPP

#define COPY2_DATA_SETUP \
  Real_ptr x0 = m_x0; \
  Real_ptr x1 = m_x1; \
  Real_ptr y0 = m_y0; \
  Real_ptr y1 = m_y1;

#define COPY2_BODY(group_size)  \
  RAJAPERF_NONODR_USE_IF_CUDA(group_size, \
                              x0, x1, \
                              y0, y1 ); \
  static_assert( \
    group_size == 1 || group_size == 2, \
    "Invalid group_size passed to COPY2_BODY"); \
  if constexpr (group_size == 1) { \
    y0[i] = x0[i] ; \
    y1[i] = x1[i] ; \
  } else if constexpr (group_size == 2) { \
    Real_type t0 = x0[i] ; \
    Real_type t1 = x1[i] ; \
    y0[i] = t0 ; \
    y1[i] = t1 ; \
  }


#include "common/KernelBase.hpp"

namespace rajaperf
{
class RunParams;

namespace basic
{

class COPY2 : public KernelBase
{
public:

  COPY2(const RunParams& params);

  ~COPY2();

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
  using group_sizes_type = integer::list_type<1, 2>;

  Real_ptr m_x0;
  Real_ptr m_x1;
  Real_ptr m_y0;
  Real_ptr m_y1;
};

} // end namespace basic
} // end namespace rajaperf

#endif // closing endif for header file include guard
