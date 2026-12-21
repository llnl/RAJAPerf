//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// Element-wise action of the transpose of the 3D Lagrangian hydrodynamics
/// force operator (vector H1 velocity input with 3*D1D^3 dofs, scalar L2
/// energy output with L1D^3 dofs) via partial assembly and sum factorization.
///
/// Based on Laghos's ForceMultTranspose3D.
/// Reference implementation - Laghos (LLNL-CODE-734707)
/// https://github.com/CEED/Laghos/blob/master/laghos_assembly.cpp
///
/// for (Index_type e = 0; e < NE; ++e) {
///
///   QQQ = 0;
///   for (Index_type c = 0; c < 3; ++c) {
///     // gradient of velocity component c at quadrature points
///     for (qz, qy, qx) {
///       u = sum_d G[qx][dx] B[qy][dy] B[qz][dz] X(dx,dy,dz,c,e);
///       v = sum_d B[qx][dx] G[qy][dy] B[qz][dz] X(dx,dy,dz,c,e);
///       w = sum_d B[qx][dx] B[qy][dy] G[qz][dz] X(dx,dy,dz,c,e);
///       QQQ[qz][qy][qx] += u * S(qx,qy,qz,e,0,c) + v * S(qx,qy,qz,e,1,c)
///                        + w * S(qx,qy,qz,e,2,c);
///     }
///   }
///   // integrate against the L2 basis
///   for (lz, ly, lx)
///     Y(lx,ly,lz,e) = sum_q Bt[lx][qx] Bt[ly][qy] Bt[lz][qz] QQQ[qz][qy][qx];
///
/// } // element loop
///
/// The contractions are factored one dimension at a time through the shared
/// buffers below, exactly as in the Laghos source.
///

#ifndef RAJAPerf_Apps_FORCE3DPA_TRANSPOSE_HPP
#define RAJAPerf_Apps_FORCE3DPA_TRANSPOSE_HPP

#define FORCE3DPA_TRANSPOSE_DATA_SETUP                                         \
  Real_ptr Bt = m_Bt;                                                          \
  Real_ptr B = m_B;                                                            \
  Real_ptr G = m_G;                                                            \
  Real_ptr S = m_S;                                                            \
  Real_ptr X = m_X;                                                            \
  Real_ptr Y = m_Y;                                                            \
  Index_type NE = m_NE;

#include "FEM_MACROS.hpp"
#include "common/KernelBase.hpp"

#include "RAJA/RAJA.hpp"

// Number of Dofs/Qpts in 1D
namespace fpat {
constexpr RAJA::Index_type DIM = 3;
constexpr RAJA::Index_type D1D = 3; // H1 velocity (Q2)
constexpr RAJA::Index_type Q1D = 4; // quadrature points
constexpr RAJA::Index_type L1D = 2; // L2 energy (Q1)
constexpr RAJA::Index_type H1Size = DIM * D1D * D1D * D1D;
constexpr RAJA::Index_type L2Size = L1D * L1D * L1D;
constexpr RAJA::Index_type StressSize = DIM * DIM * Q1D * Q1D * Q1D;
} // namespace fpat

// Global arrays use MFEM's first-index-contiguous layout; the basis
// matrices are stored with the reverse orientation of FORCE3DPA's.
#define FPAT_Bt(l, q) Bt[(l) + fpat::L1D * (q)]
#define FPAT_B(q, d) B[(q) + fpat::Q1D * (d)]
#define FPAT_G(q, d) G[(q) + fpat::Q1D * (d)]
#define FPAT_X(dx, dy, dz, c, e)                                               \
  X[(dx) + fpat::D1D * ((dy) + fpat::D1D * ((dz) + fpat::D1D * ((c) + fpat::DIM * (e))))]
#define FPAT_Y(lx, ly, lz, e)                                                  \
  Y[(lx) + fpat::L1D * ((ly) + fpat::L1D * ((lz) + fpat::L1D * (e)))]
#define FPAT_S(qx, qy, qz, e, d, c)                                            \
  S[(qx) + fpat::Q1D * ((qy) + fpat::Q1D * ((qz) + fpat::Q1D *                 \
        ((e) + NE * ((d) + fpat::DIM * (c)))))]

// Shared (team) buffers; sm0/sm1 are re-viewed with different shapes
// between stages, as in Laghos.
#define FORCE3DPA_TRANSPOSE_SMEM_VIEWS                                         \
  Real_type(*V)[fpat::D1D][fpat::D1D] = (Real_type(*)[fpat::D1D][fpat::D1D])(sm0 + 0); \
  Real_type(*MMQ0)[fpat::D1D][fpat::Q1D] = (Real_type(*)[fpat::D1D][fpat::Q1D])(sm0 + 1); \
  Real_type(*MMQ1)[fpat::D1D][fpat::Q1D] = (Real_type(*)[fpat::D1D][fpat::Q1D])(sm0 + 2); \
  Real_type(*MQQ0)[fpat::Q1D][fpat::Q1D] = (Real_type(*)[fpat::Q1D][fpat::Q1D])(sm1 + 0); \
  Real_type(*MQQ1)[fpat::Q1D][fpat::Q1D] = (Real_type(*)[fpat::Q1D][fpat::Q1D])(sm1 + 1); \
  Real_type(*MQQ2)[fpat::Q1D][fpat::Q1D] = (Real_type(*)[fpat::Q1D][fpat::Q1D])(sm1 + 2); \
  Real_type(*QQQ0)[fpat::Q1D][fpat::Q1D] = (Real_type(*)[fpat::Q1D][fpat::Q1D])(sm0 + 0); \
  Real_type(*QQQ1)[fpat::Q1D][fpat::Q1D] = (Real_type(*)[fpat::Q1D][fpat::Q1D])(sm0 + 1); \
  Real_type(*QQQ2)[fpat::Q1D][fpat::Q1D] = (Real_type(*)[fpat::Q1D][fpat::Q1D])(sm0 + 2); \
  RAJA_UNUSED_VAR(V);                                                          \
  RAJA_UNUSED_VAR(MMQ0); RAJA_UNUSED_VAR(MMQ1);                                \
  RAJA_UNUSED_VAR(MQQ0); RAJA_UNUSED_VAR(MQQ1); RAJA_UNUSED_VAR(MQQ2);        \
  RAJA_UNUSED_VAR(QQQ0); RAJA_UNUSED_VAR(QQQ1); RAJA_UNUSED_VAR(QQQ2);

#define FORCE3DPA_TRANSPOSE_SMEM_DECL(SHARED)                                  \
  SHARED Real_type Btsmem[fpat::L1D][fpat::Q1D];                               \
  SHARED Real_type Bsmem[fpat::Q1D][fpat::D1D];                                \
  SHARED Real_type Gsmem[fpat::Q1D][fpat::D1D];                                \
  SHARED Real_type sm0[3][fpat::Q1D * fpat::Q1D * fpat::Q1D];                  \
  SHARED Real_type sm1[3][fpat::Q1D * fpat::Q1D * fpat::Q1D];                  \
  SHARED Real_type QQQ[fpat::Q1D][fpat::Q1D][fpat::Q1D];                       \
  FORCE3DPA_TRANSPOSE_SMEM_VIEWS

#define FORCE3DPA_TRANSPOSE_0_CPU FORCE3DPA_TRANSPOSE_SMEM_DECL()

#define FORCE3DPA_TRANSPOSE_0_GPU FORCE3DPA_TRANSPOSE_SMEM_DECL(RAJA_TEAM_SHARED)

// SYCL work-group local memory is one FORCE3DPA_TRANSPOSE_SharedMem struct.
#define FORCE3DPA_TRANSPOSE_0_SYCL(smem)                                       \
  auto &Btsmem = (smem).Bt;                                                    \
  auto &Bsmem = (smem).B;                                                      \
  auto &Gsmem = (smem).G;                                                      \
  auto &sm0 = (smem).sm0;                                                      \
  auto &sm1 = (smem).sm1;                                                      \
  auto &QQQ = (smem).QQQ;                                                      \
  FORCE3DPA_TRANSPOSE_SMEM_VIEWS

// Stage 1 (thread plane z == 0, loops (q:x, h:y) over Q1D x Q1D): load basis
#define FORCE3DPA_TRANSPOSE_1                                                  \
  if (h < fpat::D1D) { Bsmem[q][h] = FPAT_B(q, h); }                           \
  if (h < fpat::D1D) { Gsmem[q][h] = FPAT_G(q, h); }                           \
  if (h < fpat::L1D) { Btsmem[h][q] = FPAT_Bt(h, q); }

// Stage 2 (qz:z, qy:y, qx:x): zero the accumulator
#define FORCE3DPA_TRANSPOSE_2 QQQ[qz][qy][qx] = 0.0;

// Stages 3-7 run once per input component c.
// Stage 3 (dx:x, dy:y, dz:z over D1D^3): load velocity component c
#define FORCE3DPA_TRANSPOSE_3 V[dx][dy][dz] = FPAT_X(dx, dy, dz, c, e);

// Stage 4 (dz:z, dy:y, qx:x)
#define FORCE3DPA_TRANSPOSE_4                                                  \
  Real_type u = 0.0;                                                           \
  Real_type v = 0.0;                                                           \
  for (Index_type dx = 0; dx < fpat::D1D; ++dx) {                              \
    const Real_type input = V[dx][dy][dz];                                     \
    u += Gsmem[qx][dx] * input;                                                \
    v += Bsmem[qx][dx] * input;                                                \
  }                                                                            \
  MMQ0[dz][dy][qx] = u;                                                        \
  MMQ1[dz][dy][qx] = v;

// Stage 5 (dz:z, qy:y, qx:x)
#define FORCE3DPA_TRANSPOSE_5                                                  \
  Real_type u = 0.0;                                                           \
  Real_type v = 0.0;                                                           \
  Real_type w = 0.0;                                                           \
  for (Index_type dy = 0; dy < fpat::D1D; ++dy) {                              \
    u += MMQ0[dz][dy][qx] * Bsmem[qy][dy];                                     \
    v += MMQ1[dz][dy][qx] * Gsmem[qy][dy];                                     \
    w += MMQ1[dz][dy][qx] * Bsmem[qy][dy];                                     \
  }                                                                            \
  MQQ0[dz][qy][qx] = u;                                                        \
  MQQ1[dz][qy][qx] = v;                                                        \
  MQQ2[dz][qy][qx] = w;

// Stage 6 (qz:z, qy:y, qx:x)
#define FORCE3DPA_TRANSPOSE_6                                                  \
  Real_type u = 0.0;                                                           \
  Real_type v = 0.0;                                                           \
  Real_type w = 0.0;                                                           \
  for (Index_type dz = 0; dz < fpat::D1D; ++dz) {                              \
    u += MQQ0[dz][qy][qx] * Bsmem[qz][dz];                                     \
    v += MQQ1[dz][qy][qx] * Bsmem[qz][dz];                                     \
    w += MQQ2[dz][qy][qx] * Gsmem[qz][dz];                                     \
  }                                                                            \
  QQQ0[qz][qy][qx] = u;                                                        \
  QQQ1[qz][qy][qx] = v;                                                        \
  QQQ2[qz][qy][qx] = w;

// Stage 7 (qz:z, qy:y, qx:x): contract with stress * J^-T and accumulate
#define FORCE3DPA_TRANSPOSE_7                                                  \
  const Real_type esx = QQQ0[qz][qy][qx] * FPAT_S(qx, qy, qz, e, 0, c);        \
  const Real_type esy = QQQ1[qz][qy][qx] * FPAT_S(qx, qy, qz, e, 1, c);        \
  const Real_type esz = QQQ2[qz][qy][qx] * FPAT_S(qx, qy, qz, e, 2, c);        \
  QQQ[qz][qy][qx] += esx + esy + esz;

// Stage 8 (qz:z, qy:y, lx:x)
#define FORCE3DPA_TRANSPOSE_8                                                  \
  Real_type u = 0.0;                                                           \
  for (Index_type qx = 0; qx < fpat::Q1D; ++qx) {                              \
    u += QQQ[qz][qy][qx] * Btsmem[lx][qx];                                     \
  }                                                                            \
  MQQ0[qz][qy][lx] = u;

// Stage 9 (qz:z, ly:y, lx:x)
#define FORCE3DPA_TRANSPOSE_9                                                  \
  Real_type u = 0.0;                                                           \
  for (Index_type qy = 0; qy < fpat::Q1D; ++qy) {                              \
    u += MQQ0[qz][qy][lx] * Btsmem[ly][qy];                                    \
  }                                                                            \
  MMQ0[qz][ly][lx] = u;

// Stage 10 (lz:z, ly:y, lx:x)
#define FORCE3DPA_TRANSPOSE_10                                                 \
  Real_type u = 0.0;                                                           \
  for (Index_type qz = 0; qz < fpat::Q1D; ++qz) {                              \
    u += MMQ0[qz][ly][lx] * Btsmem[lz][qz];                                    \
  }                                                                            \
  FPAT_Y(lx, ly, lz, e) = u;

namespace rajaperf {
class RunParams;

namespace apps {

// SYCL work-group local memory is allocated by the runtime as one struct.
struct FORCE3DPA_TRANSPOSE_SharedMem {
  Real_type Bt[fpat::L1D][fpat::Q1D];
  Real_type B[fpat::Q1D][fpat::D1D];
  Real_type G[fpat::Q1D][fpat::D1D];
  Real_type sm0[3][fpat::Q1D * fpat::Q1D * fpat::Q1D];
  Real_type sm1[3][fpat::Q1D * fpat::Q1D * fpat::Q1D];
  Real_type QQQ[fpat::Q1D][fpat::Q1D][fpat::Q1D];
};

class FORCE3DPA_TRANSPOSE : public KernelBase {
public:
  FORCE3DPA_TRANSPOSE(const RunParams &params);

  ~FORCE3DPA_TRANSPOSE();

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
  static const size_t default_gpu_block_size = fpat::Q1D * fpat::Q1D * fpat::Q1D;
  using gpu_block_sizes_type = integer::list_type<default_gpu_block_size>;

  Real_ptr m_Bt;
  Real_ptr m_B;
  Real_ptr m_G;
  Real_ptr m_S;
  Real_ptr m_X;
  Real_ptr m_Y;

  Index_type m_NE;
};

} // end namespace apps
} // end namespace rajaperf

#endif // closing endif for header file include guard
