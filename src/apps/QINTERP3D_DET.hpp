//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


///
/// Determinant of the reference-to-physical Jacobian of a Q2 hex mesh at the
/// 4^3 tensor quadrature points of each element (QuadratureInterpolator
/// DETERMINANTS).
///
/// Based on MFEM's QuadratureInterpolator tensor kernels
/// (fem/qinterp/eval.hpp, grad.hpp, det.hpp), specialized to Q2 hexes with
/// D1D = 3, Q1D = 4 and shared-memory evaluation.
/// Reference implementation - MFEM (LLNL-CODE-806117)
/// https://github.com/mfem/mfem/tree/master/fem/qinterp
///
/// for (Index_type e = 0; e < NE; ++e) {
///   for (qz, qy, qx) {
///     for (c, d)
///       J[c + 3*d] = sum_{dx,dy,dz} dphi_d(dx,dy,dz; qx,qy,qz) X(dx,dy,dz,c,e);
///     Y(qx,qy,qz,e) = det(J);
///   }
/// }
///
/// where dphi_d is the tensor product of G in direction d and B in the
/// other two. All 9 Jacobian entries are factored through shared buffers,
/// as in MFEM.
///
#ifndef RAJAPerf_Apps_QINTERP3D_DET_HPP
#define RAJAPerf_Apps_QINTERP3D_DET_HPP

#define QINTERP3D_DET_DATA_SETUP                                               \
  Real_ptr B = m_B;                                                            \
  Real_ptr G = m_G;                                                            \
  Real_ptr X = m_X;                                                            \
  Real_ptr Y = m_Y;                                                            \
  Index_type NE = m_NE;

#include "FEM_MACROS.hpp"
#include "common/KernelBase.hpp"

#include "RAJA/RAJA.hpp"

namespace qidet {
constexpr RAJA::Index_type DIM = 3;
constexpr RAJA::Index_type VDIM = 3;
constexpr RAJA::Index_type D1D = 3; // Q2 dofs per dimension
constexpr RAJA::Index_type Q1D = 4; // quadrature points per dimension
constexpr RAJA::Index_type ND = D1D * D1D * D1D;
constexpr RAJA::Index_type NQ = Q1D * Q1D * Q1D;
} // namespace qidet

// Global arrays use MFEM's first-index-contiguous layout.
#define QIDET_B(q, d) B[(q) + qidet::Q1D * (d)]
#define QIDET_G(q, d) G[(q) + qidet::Q1D * (d)]
#define QIDET_X(dx, dy, dz, c, e)                                              \
  X[(dx) + qidet::D1D * ((dy) + qidet::D1D * ((dz) + qidet::D1D * ((c) + qidet::DIM * (e))))]
#define QIDET_Y(qx, qy, qz, e)                                                 \
  Y[(qx) + qidet::Q1D * ((qy) + qidet::Q1D * ((qz) + qidet::Q1D * (e)))]

// Shared buffer views (MFEM DeviceTensor index order). SM0 holds the input
// (3 x D^3) then the y-contractions (9 x Q^2 D); SM1 holds the
// x-contractions (6 x Q D^2) then the z-contractions (9 x Q^3).
#define QIDET_sB(d, q) BG[0][(d) + qidet::D1D * (q)]
#define QIDET_sG(d, q) BG[1][(d) + qidet::D1D * (q)]
#define QIDET_DDD(i, dx, dy, dz)                                               \
  SM0[(i) * qidet::D1D * qidet::D1D * qidet::D1D + (dx) + qidet::D1D * ((dy) + qidet::D1D * (dz))]
#define QIDET_DDQ(i, qx, dy, dz)                                               \
  SM1[(i) * qidet::D1D * qidet::D1D * qidet::Q1D + (qx) + qidet::Q1D * ((dy) + qidet::D1D * (dz))]
#define QIDET_DQQ(i, qx, qy, dz)                                               \
  SM0[(i) * qidet::D1D * qidet::Q1D * qidet::Q1D + (qx) + qidet::Q1D * ((qy) + qidet::Q1D * (dz))]
#define QIDET_QQQ(i, qx, qy, qz)                                               \
  SM1[(i) * qidet::Q1D * qidet::Q1D * qidet::Q1D + (qx) + qidet::Q1D * ((qy) + qidet::Q1D * (qz))]

// Stage 1 (dz:z, dy:y, dx:x): load all three components
#define QINTERP3D_DET_1                                                        \
  QIDET_DDD(0, dx, dy, dz) = QIDET_X(dx, dy, dz, 0, e);                        \
  QIDET_DDD(1, dx, dy, dz) = QIDET_X(dx, dy, dz, 1, e);                        \
  QIDET_DDD(2, dx, dy, dz) = QIDET_X(dx, dy, dz, 2, e);

// Stage 2 (thread plane z == 0, loops d:y, q:x): load basis and gradient
#define QINTERP3D_DET_2                                                        \
  QIDET_sB(d, q) = QIDET_B(q, d);                                              \
  QIDET_sG(d, q) = QIDET_G(q, d);

// Stage 3 (dz:z, dy:y, qx:x). Buffers 0..5 are XxB, XxG, XyB, XyG, XzB, XzG.
#define QINTERP3D_DET_3                                                        \
  Real_type u[3] = {0.0, 0.0, 0.0};                                            \
  Real_type v[3] = {0.0, 0.0, 0.0};                                            \
  for (Index_type dx = 0; dx < qidet::D1D; ++dx) {                             \
    const Real_type xx = QIDET_DDD(0, dx, dy, dz);                             \
    const Real_type xy = QIDET_DDD(1, dx, dy, dz);                             \
    const Real_type xz = QIDET_DDD(2, dx, dy, dz);                             \
    const Real_type Bx = QIDET_sB(dx, qx);                                     \
    const Real_type Gx = QIDET_sG(dx, qx);                                     \
    u[0] += Bx * xx;                                                           \
    u[1] += Bx * xy;                                                           \
    u[2] += Bx * xz;                                                           \
    v[0] += Gx * xx;                                                           \
    v[1] += Gx * xy;                                                           \
    v[2] += Gx * xz;                                                           \
  }                                                                            \
  QIDET_DDQ(0, qx, dy, dz) = u[0];                                             \
  QIDET_DDQ(2, qx, dy, dz) = u[1];                                             \
  QIDET_DDQ(4, qx, dy, dz) = u[2];                                             \
  QIDET_DDQ(1, qx, dy, dz) = v[0];                                             \
  QIDET_DDQ(3, qx, dy, dz) = v[1];                                             \
  QIDET_DDQ(5, qx, dy, dz) = v[2];

// Stage 4 (dz:z, qy:y, qx:x). Buffers 0..8 are
// XxBB, XxBG, XxGB, XyBB, XyBG, XyGB, XzBB, XzBG, XzGB.
#define QINTERP3D_DET_4                                                        \
  Real_type u[3] = {0.0, 0.0, 0.0};                                            \
  Real_type v[3] = {0.0, 0.0, 0.0};                                            \
  Real_type w[3] = {0.0, 0.0, 0.0};                                            \
  for (Index_type dy = 0; dy < qidet::D1D; ++dy) {                             \
    const Real_type By = QIDET_sB(dy, qy);                                     \
    const Real_type Gy = QIDET_sG(dy, qy);                                     \
    u[0] += QIDET_DDQ(0, qx, dy, dz) * By;                                     \
    u[1] += QIDET_DDQ(2, qx, dy, dz) * By;                                     \
    u[2] += QIDET_DDQ(4, qx, dy, dz) * By;                                     \
    v[0] += QIDET_DDQ(1, qx, dy, dz) * By;                                     \
    v[1] += QIDET_DDQ(3, qx, dy, dz) * By;                                     \
    v[2] += QIDET_DDQ(5, qx, dy, dz) * By;                                     \
    w[0] += QIDET_DDQ(0, qx, dy, dz) * Gy;                                     \
    w[1] += QIDET_DDQ(2, qx, dy, dz) * Gy;                                     \
    w[2] += QIDET_DDQ(4, qx, dy, dz) * Gy;                                     \
  }                                                                            \
  QIDET_DQQ(0, qx, qy, dz) = u[0];                                             \
  QIDET_DQQ(3, qx, qy, dz) = u[1];                                             \
  QIDET_DQQ(6, qx, qy, dz) = u[2];                                             \
  QIDET_DQQ(1, qx, qy, dz) = v[0];                                             \
  QIDET_DQQ(4, qx, qy, dz) = v[1];                                             \
  QIDET_DQQ(7, qx, qy, dz) = v[2];                                             \
  QIDET_DQQ(2, qx, qy, dz) = w[0];                                             \
  QIDET_DQQ(5, qx, qy, dz) = w[1];                                             \
  QIDET_DQQ(8, qx, qy, dz) = w[2];

// Stage 5 (qz:z, qy:y, qx:x). Buffers 0..8 are
// XxBBG, XxBGB, XxGBB, XyBBG, XyBGB, XyGBB, XzBBG, XzBGB, XzGBB.
#define QINTERP3D_DET_5                                                        \
  Real_type u[3] = {0.0, 0.0, 0.0};                                            \
  Real_type v[3] = {0.0, 0.0, 0.0};                                            \
  Real_type w[3] = {0.0, 0.0, 0.0};                                            \
  for (Index_type dz = 0; dz < qidet::D1D; ++dz) {                             \
    const Real_type Bz = QIDET_sB(dz, qz);                                     \
    const Real_type Gz = QIDET_sG(dz, qz);                                     \
    u[0] += QIDET_DQQ(1, qx, qy, dz) * Bz;                                     \
    u[1] += QIDET_DQQ(4, qx, qy, dz) * Bz;                                     \
    u[2] += QIDET_DQQ(7, qx, qy, dz) * Bz;                                     \
    v[0] += QIDET_DQQ(2, qx, qy, dz) * Bz;                                     \
    v[1] += QIDET_DQQ(5, qx, qy, dz) * Bz;                                     \
    v[2] += QIDET_DQQ(8, qx, qy, dz) * Bz;                                     \
    w[0] += QIDET_DQQ(0, qx, qy, dz) * Gz;                                     \
    w[1] += QIDET_DQQ(3, qx, qy, dz) * Gz;                                     \
    w[2] += QIDET_DQQ(6, qx, qy, dz) * Gz;                                     \
  }                                                                            \
  QIDET_QQQ(0, qx, qy, qz) = u[0];                                             \
  QIDET_QQQ(3, qx, qy, qz) = u[1];                                             \
  QIDET_QQQ(6, qx, qy, qz) = u[2];                                             \
  QIDET_QQQ(1, qx, qy, qz) = v[0];                                             \
  QIDET_QQQ(4, qx, qy, qz) = v[1];                                             \
  QIDET_QQQ(7, qx, qy, qz) = v[2];                                             \
  QIDET_QQQ(2, qx, qy, qz) = w[0];                                             \
  QIDET_QQQ(5, qx, qy, qz) = w[1];                                             \
  QIDET_QQQ(8, qx, qy, qz) = w[2];

// Stage 6 (qz:z, qy:y, qx:x): gather the Jacobian and store its determinant
#define QINTERP3D_DET_6                                                        \
  Real_type J[9];                                                              \
  J[0] = QIDET_QQQ(0, qx, qy, qz);                                             \
  J[3] = QIDET_QQQ(1, qx, qy, qz);                                             \
  J[6] = QIDET_QQQ(2, qx, qy, qz);                                             \
  J[1] = QIDET_QQQ(3, qx, qy, qz);                                             \
  J[4] = QIDET_QQQ(4, qx, qy, qz);                                             \
  J[7] = QIDET_QQQ(5, qx, qy, qz);                                             \
  J[2] = QIDET_QQQ(6, qx, qy, qz);                                             \
  J[5] = QIDET_QQQ(7, qx, qy, qz);                                             \
  J[8] = QIDET_QQQ(8, qx, qy, qz);                                             \
  QIDET_Y(qx, qy, qz, e) = (J[0] * (J[4] * J[8] - J[5] * J[7]) -               \
                            J[1] * (J[3] * J[8] - J[5] * J[6]) +               \
                            J[2] * (J[3] * J[7] - J[4] * J[6]));

#define QINTERP3D_DET_SMEM_DECL(SHARED) \
  SHARED Real_type BG[2][qidet::D1D * qidet::Q1D];\
  SHARED Real_type SM0[9 * qidet::Q1D * qidet::Q1D * qidet::Q1D];\
  SHARED Real_type SM1[9 * qidet::Q1D * qidet::Q1D * qidet::Q1D];

#define QINTERP3D_DET_0_CPU QINTERP3D_DET_SMEM_DECL()

#define QINTERP3D_DET_0_GPU QINTERP3D_DET_SMEM_DECL(RAJA_TEAM_SHARED)

// SYCL work-group local memory is one QINTERP3D_DET_SharedMem struct.
#define QINTERP3D_DET_0_SYCL(smem) \
  auto &BG = (smem).BG;\
  auto &SM0 = (smem).SM0;\
  auto &SM1 = (smem).SM1;

namespace rajaperf {
class RunParams;

namespace apps {

// SYCL work-group local memory is allocated by the runtime as one struct.
struct QINTERP3D_DET_SharedMem {
  Real_type BG[2][qidet::D1D * qidet::Q1D];
  Real_type SM0[9 * qidet::Q1D * qidet::Q1D * qidet::Q1D];
  Real_type SM1[9 * qidet::Q1D * qidet::Q1D * qidet::Q1D];
};

class QINTERP3D_DET : public KernelBase {
public:
  QINTERP3D_DET(const RunParams &params);

  ~QINTERP3D_DET();

  void setSize(Index_type target_size, Index_type target_reps);
  void setUp(VariantID vid, size_t tune_idx);
  void updateChecksum(VariantID vid, size_t tune_idx);
  void tearDown(VariantID vid, size_t tune_idx);

  void defineSeqVariantTunings();
  void defineOpenMPVariantTunings();
  void defineCudaVariantTunings();
  void defineHipVariantTunings();
  void defineSyclVariantTunings();

  void runSeqVariant(VariantID vid);
  void runOpenMPVariant(VariantID vid);

  template <size_t block_size> void runCudaVariantImpl(VariantID vid);
  template <size_t block_size> void runHipVariantImpl(VariantID vid);
  template <size_t work_group_size> void runSyclVariantImpl(VariantID vid);

private:
  static const size_t default_gpu_block_size = qidet::Q1D * qidet::Q1D * qidet::Q1D;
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
