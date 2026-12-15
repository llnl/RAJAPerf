//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


///
/// Reference-space gradient of a 3-component Q2 hex element vector at the
/// 4^3 tensor quadrature points of each element (QuadratureInterpolator
/// DERIVATIVES).
///
/// Based on MFEM's QuadratureInterpolator tensor kernels
/// (fem/qinterp/eval.hpp, grad.hpp, det.hpp), specialized to Q2 hexes with
/// D1D = 3, Q1D = 4 and shared-memory evaluation.
/// Reference implementation - MFEM (LLNL-CODE-806117)
/// https://github.com/mfem/mfem/tree/master/fem/qinterp
///
/// Tunings select the output QVectorLayout:
///   byNODES: Y(qx,qy,qz,c,d,e),  byVDIM: Y(c,d,qx,qy,qz,e).
///
/// for (Index_type e = 0; e < NE; ++e) {
///   for (Index_type c = 0; c < VDIM; ++c) {
///     for (qz, qy, qx) {
///       Y(qx,qy,qz,c,0,e) = sum_{dx,dy,dz} G(qx,dx) B(qy,dy) B(qz,dz) X(dx,dy,dz,c,e);
///       Y(qx,qy,qz,c,1,e) = sum_{dx,dy,dz} B(qx,dx) G(qy,dy) B(qz,dz) X(dx,dy,dz,c,e);
///       Y(qx,qy,qz,c,2,e) = sum_{dx,dy,dz} B(qx,dx) B(qy,dy) G(qz,dz) X(dx,dy,dz,c,e);
///     }
///   }
/// }
///
/// The contractions are factored one dimension at a time through shared
/// buffers, as in MFEM.
///
#ifndef RAJAPerf_Apps_QINTERP3D_DERIVATIVES_HPP
#define RAJAPerf_Apps_QINTERP3D_DERIVATIVES_HPP

#define QINTERP3D_DERIVATIVES_DATA_SETUP                                       \
  Real_ptr B = m_B;                                                            \
  Real_ptr G = m_G;                                                            \
  Real_ptr X = m_X;                                                            \
  Real_ptr Y = m_Y;                                                            \
  Index_type NE = m_NE;

#include "FEM_MACROS.hpp"
#include "common/KernelBase.hpp"

#include "RAJA/RAJA.hpp"

namespace qid {
constexpr RAJA::Index_type DIM = 3;
constexpr RAJA::Index_type VDIM = 3;
constexpr RAJA::Index_type D1D = 3; // Q2 dofs per dimension
constexpr RAJA::Index_type Q1D = 4; // quadrature points per dimension
constexpr RAJA::Index_type ND = D1D * D1D * D1D;
constexpr RAJA::Index_type NQ = Q1D * Q1D * Q1D;
} // namespace qid

// Global arrays use MFEM's first-index-contiguous layout.
#define QID_B(q, d) B[(q) + qid::Q1D * (d)]
#define QID_G(q, d) G[(q) + qid::Q1D * (d)]
#define QID_X(dx, dy, dz, c, e)                                                \
  X[(dx) + qid::D1D * ((dy) + qid::D1D * ((dz) + qid::D1D * ((c) + qid::VDIM * (e))))]
// Output layout is the compile-time tuning parameter byvdim.
#define QID_Y(qx, qy, qz, c, d, e)                                             \
  (byvdim ? Y[(c) + qid::VDIM * ((d) + qid::DIM * ((qx) + qid::Q1D * ((qy) + qid::Q1D * ((qz) + qid::Q1D * (e)))))] \
          : Y[(qx) + qid::Q1D * ((qy) + qid::Q1D * ((qz) + qid::Q1D * ((c) + qid::VDIM * ((d) + qid::DIM * (e)))))])

// Shared buffer views (MFEM DeviceTensor index order).
#define QID_sB(d, q) BG[0][(d) + qid::D1D * (q)]
#define QID_sG(d, q) BG[1][(d) + qid::D1D * (q)]
#define QID_sX(dx, dy, dz) sm0[2][(dx) + qid::D1D * ((dy) + qid::D1D * (dz))]
#define QID_DDQ(i, dz, dy, qx) sm0[i][(dz) + qid::D1D * ((dy) + qid::D1D * (qx))]
#define QID_DQQ(i, dz, qy, qx) sm1[i][(dz) + qid::D1D * ((qy) + qid::Q1D * (qx))]

// Stage 1 (thread plane z == 0, loops d:y, q:x): load basis and gradient
#define QINTERP3D_DERIVATIVES_1                                                \
  QID_sB(d, q) = QID_B(q, d);                                                  \
  QID_sG(d, q) = QID_G(q, d);

// Stages 2-5 run once per component c.
// Stage 2 (dz:z, dy:y, dx:x): load component c of the element vector
#define QINTERP3D_DERIVATIVES_2 QID_sX(dx, dy, dz) = QID_X(dx, dy, dz, c, e);

// Stage 3 (dz:z, dy:y, qx:x)
#define QINTERP3D_DERIVATIVES_3                                                \
  Real_type u = 0.0;                                                           \
  Real_type v = 0.0;                                                           \
  for (Index_type dx = 0; dx < qid::D1D; ++dx) {                               \
    const Real_type input = QID_sX(dx, dy, dz);                                \
    u += input * QID_sB(dx, qx);                                               \
    v += input * QID_sG(dx, qx);                                               \
  }                                                                            \
  QID_DDQ(0, dz, dy, qx) = u;                                                  \
  QID_DDQ(1, dz, dy, qx) = v;

// Stage 4 (dz:z, qy:y, qx:x)
#define QINTERP3D_DERIVATIVES_4                                                \
  Real_type u = 0.0;                                                           \
  Real_type v = 0.0;                                                           \
  Real_type w = 0.0;                                                           \
  for (Index_type dy = 0; dy < qid::D1D; ++dy) {                               \
    u += QID_DDQ(1, dz, dy, qx) * QID_sB(dy, qy);                              \
    v += QID_DDQ(0, dz, dy, qx) * QID_sG(dy, qy);                              \
    w += QID_DDQ(0, dz, dy, qx) * QID_sB(dy, qy);                              \
  }                                                                            \
  QID_DQQ(0, dz, qy, qx) = u;                                                  \
  QID_DQQ(1, dz, qy, qx) = v;                                                  \
  QID_DQQ(2, dz, qy, qx) = w;

// Stage 5 (qz:z, qy:y, qx:x): last contraction and store
#define QINTERP3D_DERIVATIVES_5                                                \
  Real_type u = 0.0;                                                           \
  Real_type v = 0.0;                                                           \
  Real_type w = 0.0;                                                           \
  for (Index_type dz = 0; dz < qid::D1D; ++dz) {                               \
    u += QID_DQQ(0, dz, qy, qx) * QID_sB(dz, qz);                              \
    v += QID_DQQ(1, dz, qy, qx) * QID_sB(dz, qz);                              \
    w += QID_DQQ(2, dz, qy, qx) * QID_sG(dz, qz);                              \
  }                                                                            \
  QID_Y(qx, qy, qz, c, 0, e) = u;                                              \
  QID_Y(qx, qy, qz, c, 1, e) = v;                                              \
  QID_Y(qx, qy, qz, c, 2, e) = w;

#define QINTERP3D_DERIVATIVES_SMEM_DECL(SHARED) \
  SHARED Real_type BG[2][qid::D1D * qid::Q1D];\
  SHARED Real_type sm0[3][qid::D1D * qid::D1D * qid::Q1D];\
  SHARED Real_type sm1[3][qid::D1D * qid::Q1D * qid::Q1D];

#define QINTERP3D_DERIVATIVES_0_CPU QINTERP3D_DERIVATIVES_SMEM_DECL()

#define QINTERP3D_DERIVATIVES_0_GPU QINTERP3D_DERIVATIVES_SMEM_DECL(RAJA_TEAM_SHARED)

// SYCL work-group local memory is one QINTERP3D_DERIVATIVES_SharedMem struct.
#define QINTERP3D_DERIVATIVES_0_SYCL(smem) \
  auto &BG = (smem).BG;\
  auto &sm0 = (smem).sm0;\
  auto &sm1 = (smem).sm1;

namespace rajaperf {
class RunParams;

namespace apps {

// SYCL work-group local memory is allocated by the runtime as one struct.
struct QINTERP3D_DERIVATIVES_SharedMem {
  Real_type BG[2][qid::D1D * qid::Q1D];
  Real_type sm0[3][qid::D1D * qid::D1D * qid::Q1D];
  Real_type sm1[3][qid::D1D * qid::Q1D * qid::Q1D];
};

class QINTERP3D_DERIVATIVES : public KernelBase {
public:
  QINTERP3D_DERIVATIVES(const RunParams &params);

  ~QINTERP3D_DERIVATIVES();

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
  static const size_t default_gpu_block_size = qid::Q1D * qid::Q1D * qid::Q1D;
  using gpu_block_sizes_type = integer::list_type<default_gpu_block_size>;

  Real_ptr m_B;
  Real_ptr m_G;
  Real_ptr m_X;
  Real_ptr m_Y;

  Index_type m_NE;
};

} // end namespace apps
} // end namespace rajaperf

#endif // closing endif for header file include guard
