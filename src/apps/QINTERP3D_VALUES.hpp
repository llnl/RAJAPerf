//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


///
/// Interpolate a 3-component Q2 hex element vector to the 4^3 tensor
/// quadrature points of each element (QuadratureInterpolator VALUES).
///
/// Based on MFEM's QuadratureInterpolator tensor kernels
/// (fem/qinterp/eval.hpp, grad.hpp, det.hpp), specialized to Q2 hexes with
/// D1D = 3, Q1D = 4 and shared-memory evaluation.
/// Reference implementation - MFEM (LLNL-CODE-806117)
/// https://github.com/mfem/mfem/tree/master/fem/qinterp
///
/// Tunings select the output QVectorLayout:
///   byNODES: Y(qx,qy,qz,c,e),  byVDIM: Y(c,qx,qy,qz,e).
///
/// for (Index_type e = 0; e < NE; ++e) {
///   for (Index_type c = 0; c < VDIM; ++c) {
///     for (qz, qy, qx) {
///       Y(qx,qy,qz,c,e) = sum_{dx,dy,dz} B(qx,dx) B(qy,dy) B(qz,dz) X(dx,dy,dz,c,e);
///     }
///   }
/// }
///
/// The contraction is factored one dimension at a time through shared
/// buffers, as in MFEM.
///
#ifndef RAJAPerf_Apps_QINTERP3D_VALUES_HPP
#define RAJAPerf_Apps_QINTERP3D_VALUES_HPP

#define QINTERP3D_VALUES_DATA_SETUP                                            \
  Real_ptr B = m_B;                                                            \
  Real_ptr X = m_X;                                                            \
  Real_ptr Y = m_Y;                                                            \
  Index_type NE = m_NE;

#include "FEM_MACROS.hpp"
#include "common/KernelBase.hpp"

#include "RAJA/RAJA.hpp"

namespace qiv {
constexpr RAJA::Index_type DIM = 3;
constexpr RAJA::Index_type VDIM = 3;
constexpr RAJA::Index_type D1D = 3; // Q2 dofs per dimension
constexpr RAJA::Index_type Q1D = 4; // quadrature points per dimension
constexpr RAJA::Index_type ND = D1D * D1D * D1D;
constexpr RAJA::Index_type NQ = Q1D * Q1D * Q1D;
} // namespace qiv

// Global arrays use MFEM's first-index-contiguous layout.
#define QIV_B(q, d) B[(q) + qiv::Q1D * (d)]
#define QIV_X(dx, dy, dz, c, e)                                                \
  X[(dx) + qiv::D1D * ((dy) + qiv::D1D * ((dz) + qiv::D1D * ((c) + qiv::VDIM * (e))))]
// Output layout is the compile-time tuning parameter byvdim.
#define QIV_Y(qx, qy, qz, c, e)                                                \
  (byvdim ? Y[(c) + qiv::VDIM * ((qx) + qiv::Q1D * ((qy) + qiv::Q1D * ((qz) + qiv::Q1D * (e))))] \
          : Y[(qx) + qiv::Q1D * ((qy) + qiv::Q1D * ((qz) + qiv::Q1D * ((c) + qiv::VDIM * (e))))])

// Shared buffer views (MFEM DeviceTensor index order); sm0/sm1 are reused
// with different shapes between contractions.
#define QIV_sB(d, q) sB[(d) + qiv::D1D * (q)]
#define QIV_DDD(dx, dy, dz) sm0[(dx) + qiv::D1D * ((dy) + qiv::D1D * (dz))]
#define QIV_DDQ(dz, dy, qx) sm1[(dz) + qiv::D1D * ((dy) + qiv::D1D * (qx))]
#define QIV_DQQ(dz, qy, qx) sm0[(dz) + qiv::D1D * ((qy) + qiv::Q1D * (qx))]
#define QIV_QQQ(qz, qy, qx) sm1[(qz) + qiv::Q1D * ((qy) + qiv::Q1D * (qx))]

// Stage 1 (thread plane z == 0, loops d:y, q:x): load basis
#define QINTERP3D_VALUES_1 QIV_sB(d, q) = QIV_B(q, d);

// Stages 2-6 run once per component c.
// Stage 2 (dz:z, dy:y, dx:x): load component c of the element vector
#define QINTERP3D_VALUES_2 QIV_DDD(dx, dy, dz) = QIV_X(dx, dy, dz, c, e);

// Stage 3 (dz:z, dy:y, qx:x)
#define QINTERP3D_VALUES_3                                                     \
  Real_type u = 0.0;                                                           \
  for (Index_type dx = 0; dx < qiv::D1D; ++dx) {                               \
    const Real_type Bx = QIV_sB(dx, qx);                                       \
    u += Bx * QIV_DDD(dx, dy, dz);                                             \
  }                                                                            \
  QIV_DDQ(dz, dy, qx) = u;

// Stage 4 (dz:z, qy:y, qx:x)
#define QINTERP3D_VALUES_4                                                     \
  Real_type u = 0.0;                                                           \
  for (Index_type dy = 0; dy < qiv::D1D; ++dy) {                               \
    const Real_type By = QIV_sB(dy, qy);                                       \
    u += QIV_DDQ(dz, dy, qx) * By;                                             \
  }                                                                            \
  QIV_DQQ(dz, qy, qx) = u;

// Stage 5 (qz:z, qy:y, qx:x)
#define QINTERP3D_VALUES_5                                                     \
  Real_type u = 0.0;                                                           \
  for (Index_type dz = 0; dz < qiv::D1D; ++dz) {                               \
    const Real_type Bz = QIV_sB(dz, qz);                                       \
    u += QIV_DQQ(dz, qy, qx) * Bz;                                             \
  }                                                                            \
  QIV_QQQ(qz, qy, qx) = u;

// Stage 6 (qz:z, qy:y, qx:x): store
#define QINTERP3D_VALUES_6                                                     \
  const Real_type u = QIV_QQQ(qz, qy, qx);                                     \
  QIV_Y(qx, qy, qz, c, e) = u;

#define QINTERP3D_VALUES_SMEM_DECL(SHARED) \
  SHARED Real_type sB[qiv::D1D * qiv::Q1D];\
  SHARED Real_type sm0[qiv::Q1D * qiv::Q1D * qiv::Q1D];\
  SHARED Real_type sm1[qiv::Q1D * qiv::Q1D * qiv::Q1D];

#define QINTERP3D_VALUES_0_CPU QINTERP3D_VALUES_SMEM_DECL()

#define QINTERP3D_VALUES_0_GPU QINTERP3D_VALUES_SMEM_DECL(RAJA_TEAM_SHARED)

// SYCL work-group local memory is one QINTERP3D_VALUES_SharedMem struct.
#define QINTERP3D_VALUES_0_SYCL(smem) \
  auto &sB = (smem).sB;\
  auto &sm0 = (smem).sm0;\
  auto &sm1 = (smem).sm1;

namespace rajaperf {
class RunParams;

namespace apps {

// SYCL work-group local memory is allocated by the runtime as one struct.
struct QINTERP3D_VALUES_SharedMem {
  Real_type sB[qiv::D1D * qiv::Q1D];
  Real_type sm0[qiv::Q1D * qiv::Q1D * qiv::Q1D];
  Real_type sm1[qiv::Q1D * qiv::Q1D * qiv::Q1D];
};

class QINTERP3D_VALUES : public KernelBase {
public:
  QINTERP3D_VALUES(const RunParams &params);

  ~QINTERP3D_VALUES();

  void setSize(Index_type target_size, Index_type target_reps);
  void setUp(VariantID vid, size_t tune_idx);
  void updateChecksum(VariantID vid, size_t tune_idx);
  void tearDown(VariantID vid, size_t tune_idx);

  void defineSeqVariantTunings();
  void defineOpenMPVariantTunings();
  void defineCudaVariantTunings();
  void defineHipVariantTunings();
  void defineSyclVariantTunings();

  template <bool byvdim> void runSeqVariant(VariantID vid);
  template <bool byvdim> void runOpenMPVariant(VariantID vid);

  template <size_t block_size, bool byvdim> void runCudaVariantImpl(VariantID vid);
  template <size_t block_size, bool byvdim> void runHipVariantImpl(VariantID vid);
  template <size_t work_group_size, bool byvdim> void runSyclVariantImpl(VariantID vid);

private:
  static const size_t default_gpu_block_size = qiv::Q1D * qiv::Q1D * qiv::Q1D;
  using gpu_block_sizes_type = integer::list_type<default_gpu_block_size>;

  Real_ptr m_B;
  Real_ptr m_X;
  Real_ptr m_Y;

  Index_type m_NE;
};

} // end namespace apps
} // end namespace rajaperf

#endif // closing endif for header file include guard
