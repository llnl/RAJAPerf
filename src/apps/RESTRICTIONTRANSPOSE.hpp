//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// Deterministic (atomic-free) transpose of an element restriction: gather
/// element-local DOF values into global DOFs through a signed CSR map.
///
/// Based on MFEM's ElementRestriction::TAddMultTranspose.
/// Reference implementation - MFEM (LLNL-CODE-806117)
/// https://github.com/mfem/mfem/blob/master/fem/restriction.cpp
///
/// Q2 hex elements (27 local DOFs) with VDIM = 3 components. Input X is
/// ordered (local dof, component, element). Tunings select the output layout
/// (byNODES: Y[i + ndofs*c], byVDIM: Y[c + 3*i]) and whether the result
/// overwrites or is added to Y.
///
/// for (Index_type i = 0; i < ndofs; ++i) {
///   const Index_type offset = offsets[i];
///   const Index_type next_offset = offsets[i + 1];
///   for (Index_type c = 0; c < 3; ++c) {
///     Real_type dof_value = 0;
///     for (Index_type j = offset; j < next_offset; ++j) {
///       const Int_type idx_j = (indices[j] >= 0) ? indices[j] : -1 - indices[j];
///       dof_value += (indices[j] >= 0) ?  X(idx_j % 27, c, idx_j / 27)
///                                      : -X(idx_j % 27, c, idx_j / 27);
///     }
///     Y(i, c) = dof_value;      // or Y(i, c) += dof_value for add tunings
///   }
/// }
///

#ifndef RAJAPerf_Apps_RESTRICTIONTRANSPOSE_HPP
#define RAJAPerf_Apps_RESTRICTIONTRANSPOSE_HPP

#define RESTRICTIONTRANSPOSE_DATA_SETUP                                        \
  const Index_type NE = m_NE;                                                  \
  const Index_type ndofs = m_ndofs;                                            \
  Int_ptr offsets = m_offsets;                                                 \
  Int_ptr indices = m_indices;                                                 \
  Real_ptr X = m_X;                                                            \
  Real_ptr Y = m_Y;                                                            \
  RAJA_UNUSED_VAR(NE);

#define RT_X(d, c, e) X[(d) + rt::ND * ((c) + rt::VDIM * (e))]

// Output layout and overwrite/add semantics are compile-time tuning
// parameters (byvdim, ADD) of the variant implementations.
#define RT_Y(i, c) Y[byvdim ? ((c) + rt::VDIM * (i)) : ((i) + ndofs * (c))]

#define RESTRICTIONTRANSPOSE_BODY                                              \
  const Index_type offset = offsets[i];                                        \
  const Index_type next_offset = offsets[i + 1];                               \
  for (Index_type c = 0; c < rt::VDIM; ++c) {                                  \
    Real_type dof_value = 0;                                                   \
    for (Index_type j = offset; j < next_offset; ++j) {                        \
      const Int_type idx_j = (indices[j] >= 0) ? indices[j] : -1 - indices[j]; \
      dof_value += (indices[j] >= 0) ? RT_X(idx_j % rt::ND, c, idx_j / rt::ND) \
                                     : -RT_X(idx_j % rt::ND, c, idx_j / rt::ND); \
    }                                                                          \
    if (ADD) {                                                                 \
      RT_Y(i, c) += dof_value;                                                 \
    } else {                                                                   \
      RT_Y(i, c) = dof_value;                                                  \
    }                                                                          \
  }

#include "common/KernelBase.hpp"

#include "RAJA/RAJA.hpp"

namespace rajaperf {
class RunParams;

namespace apps {

namespace rt {
constexpr Index_type ND = 27;   // Q2 hex element-local scalar dofs
constexpr Index_type VDIM = 3;  // vector components
} // namespace rt

class RESTRICTIONTRANSPOSE : public KernelBase {
public:
  RESTRICTIONTRANSPOSE(const RunParams &params);

  ~RESTRICTIONTRANSPOSE();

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

  template <bool ADD, bool byvdim> void runSeqVariant(VariantID vid);
  template <bool ADD, bool byvdim> void runOpenMPVariant(VariantID vid);
  template <bool ADD, bool byvdim> void runOpenMPTargetVariant(VariantID vid);
  template <bool ADD, bool byvdim> void runCudaVariantImpl(VariantID vid);
  template <bool ADD, bool byvdim> void runHipVariantImpl(VariantID vid);
  template <bool ADD, bool byvdim> void runSyclVariantImpl(VariantID vid);

private:
  // Every back-end defines its tunings in this order, so setUp and
  // updateChecksum can recover the layout and add semantics from tune_idx:
  //   0: byNODES, 1: byVDIM, 2: add_byNODES, 3: add_byVDIM
  static bool tuningAdds(size_t tune_idx) { return tune_idx >= 2; }
  static bool tuningByVDIM(size_t tune_idx) { return (tune_idx % 2) == 1; }

  static const size_t default_gpu_block_size = 256;

  Index_type m_NE;
  Index_type m_ndofs;

  Int_ptr m_offsets;
  Int_ptr m_indices;
  Real_ptr m_X;
  Real_ptr m_Y;

  bool m_add;
  bool m_byvdim;
};

} // end namespace apps
} // end namespace rajaperf

#endif // closing endif for header file include guard
