//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// Element-wise action of the 3D Lagrangian hydrodynamics force operator
/// (Q2-Q1: scalar L2 energy input with L1D^3 dofs, vector H1 velocity output
/// with 3*D1D^3 dofs) via partial assembly and sum factorization. The
/// quadrature data is the full 3x3 stress * J^-T tensor at Q1D^3 points.
///
/// Based on Laghos's ForceMult3D.
/// Reference implementation - Laghos (LLNL-CODE-734707)
/// https://github.com/CEED/Laghos/blob/master/laghos_assembly.cpp
///
/// for (Index_type e = 0; e < NE; ++e) {
///
///   // interpolate energy to quadrature points: QQQ = B (x) B (x) B . E(e)
///   for (qz, qy, qx)  QQQ[qz][qy][qx] = sum_{lx,ly,lz} B[qx][lx] B[qy][ly]
///                                         B[qz][lz] X(lx,ly,lz,e);
///   for (Index_type c = 0; c < 3; ++c) {
///     // scale by stress*J^-T row c, then apply transposed gradient
///     for (qz, qy, qx)  QQQd[qz][qy][qx] = QQQ[qz][qy][qx] * S(qx,qy,qz,e,d,c);
///     for (hz, hy, hx)
///       Y(hx,hy,hz,c,e) = sum_q  Gt[hx][qx] Bt[hy][qy] Bt[hz][qz] QQQ0[qz][qy][qx]
///                              + Bt[hx][qx] Gt[hy][qy] Bt[hz][qz] QQQ1[qz][qy][qx]
///                              + Bt[hx][qx] Bt[hy][qy] Gt[hz][qz] QQQ2[qz][qy][qx];
///   }
///   // flush values below eps^2 to zero
///   for (c, hz, hy, hx)  if (|Y(hx,hy,hz,c,e)| < eps^2) Y(hx,hy,hz,c,e) = 0;
///
/// } // element loop
///
/// The contractions are factored one dimension at a time through the shared
/// buffers below, exactly as in the Laghos source.
///

#ifndef RAJAPerf_Apps_FORCE3DPA_HPP
#define RAJAPerf_Apps_FORCE3DPA_HPP

#define FORCE3DPA_DATA_SETUP                                                   \
  Real_ptr B = m_B;                                                            \
  Real_ptr Bt = m_Bt;                                                          \
  Real_ptr Gt = m_Gt;                                                          \
  Real_ptr S = m_S;                                                            \
  Real_ptr X = m_X;                                                            \
  Real_ptr Y = m_Y;                                                            \
  Index_type NE = m_NE;

#include "FEM_MACROS.hpp"
#include "common/KernelBase.hpp"

#include "RAJA/RAJA.hpp"

#include <limits>

// Number of Dofs/Qpts in 1D
namespace fpa {
constexpr RAJA::Index_type DIM = 3;
constexpr RAJA::Index_type D1D = 3; // H1 velocity (Q2)
constexpr RAJA::Index_type Q1D = 4; // quadrature points
constexpr RAJA::Index_type L1D = 2; // L2 energy (Q1)
constexpr RAJA::Index_type H1Size = DIM * D1D * D1D * D1D;
constexpr RAJA::Index_type L2Size = L1D * L1D * L1D;
constexpr RAJA::Index_type StressSize = DIM * DIM * Q1D * Q1D * Q1D;
} // namespace fpa

// Global arrays use MFEM's first-index-contiguous layout.
#define FPA_B(q, l) B[(q) + fpa::Q1D * (l)]
#define FPA_Bt(d, q) Bt[(d) + fpa::D1D * (q)]
#define FPA_Gt(d, q) Gt[(d) + fpa::D1D * (q)]
#define FPA_X(lx, ly, lz, e)                                                   \
  X[(lx) + fpa::L1D * ((ly) + fpa::L1D * ((lz) + fpa::L1D * (e)))]
#define FPA_Y(hx, hy, hz, c, e)                                                \
  Y[(hx) + fpa::D1D * ((hy) + fpa::D1D * ((hz) + fpa::D1D * ((c) + fpa::DIM * (e))))]
#define FPA_S(qx, qy, qz, e, d, c)                                             \
  S[(qx) + fpa::Q1D * ((qy) + fpa::Q1D * ((qz) + fpa::Q1D *                    \
        ((e) + NE * ((d) + fpa::DIM * (c)))))]

// Shared (team) buffers; sm0/sm1 are re-viewed with different shapes
// between stages, as in Laghos.
#define FORCE3DPA_SMEM_VIEWS                                                   \
  Real_type(*MMQ0)[fpa::D1D][fpa::Q1D] = (Real_type(*)[fpa::D1D][fpa::Q1D])(sm0 + 0); \
  Real_type(*MMQ1)[fpa::D1D][fpa::Q1D] = (Real_type(*)[fpa::D1D][fpa::Q1D])(sm0 + 1); \
  Real_type(*MMQ2)[fpa::D1D][fpa::Q1D] = (Real_type(*)[fpa::D1D][fpa::Q1D])(sm0 + 2); \
  Real_type(*MQQ0)[fpa::Q1D][fpa::Q1D] = (Real_type(*)[fpa::Q1D][fpa::Q1D])(sm1 + 0); \
  Real_type(*MQQ1)[fpa::Q1D][fpa::Q1D] = (Real_type(*)[fpa::Q1D][fpa::Q1D])(sm1 + 1); \
  Real_type(*MQQ2)[fpa::Q1D][fpa::Q1D] = (Real_type(*)[fpa::Q1D][fpa::Q1D])(sm1 + 2); \
  Real_type(*QQQ0)[fpa::Q1D][fpa::Q1D] = (Real_type(*)[fpa::Q1D][fpa::Q1D])(sm0 + 0); \
  Real_type(*QQQ1)[fpa::Q1D][fpa::Q1D] = (Real_type(*)[fpa::Q1D][fpa::Q1D])(sm0 + 1); \
  Real_type(*QQQ2)[fpa::Q1D][fpa::Q1D] = (Real_type(*)[fpa::Q1D][fpa::Q1D])(sm0 + 2); \
  RAJA_UNUSED_VAR(MMQ0); RAJA_UNUSED_VAR(MMQ1); RAJA_UNUSED_VAR(MMQ2);        \
  RAJA_UNUSED_VAR(MQQ0); RAJA_UNUSED_VAR(MQQ1); RAJA_UNUSED_VAR(MQQ2);        \
  RAJA_UNUSED_VAR(QQQ0); RAJA_UNUSED_VAR(QQQ1); RAJA_UNUSED_VAR(QQQ2);

#define FORCE3DPA_SMEM_DECL(SHARED)                                            \
  SHARED Real_type Bsmem[fpa::Q1D][fpa::L1D];                                  \
  SHARED Real_type Btsmem[fpa::D1D][fpa::Q1D];                                 \
  SHARED Real_type Gtsmem[fpa::D1D][fpa::Q1D];                                 \
  SHARED Real_type Esmem[fpa::L1D][fpa::L1D][fpa::L1D];                        \
  SHARED Real_type sm0[3][fpa::Q1D * fpa::Q1D * fpa::Q1D];                     \
  SHARED Real_type sm1[3][fpa::Q1D * fpa::Q1D * fpa::Q1D];                     \
  SHARED Real_type QQQ[fpa::Q1D][fpa::Q1D][fpa::Q1D];                          \
  FORCE3DPA_SMEM_VIEWS

#define FORCE3DPA_0_CPU FORCE3DPA_SMEM_DECL()

#define FORCE3DPA_0_GPU FORCE3DPA_SMEM_DECL(RAJA_TEAM_SHARED)

// SYCL work-group local memory is one FORCE3DPA_SharedMem struct (below).
#define FORCE3DPA_0_SYCL(smem)                                                 \
  auto &Bsmem = (smem).B;                                                      \
  auto &Btsmem = (smem).Bt;                                                    \
  auto &Gtsmem = (smem).Gt;                                                    \
  auto &Esmem = (smem).E;                                                      \
  auto &sm0 = (smem).sm0;                                                      \
  auto &sm1 = (smem).sm1;                                                      \
  auto &QQQ = (smem).QQQ;                                                      \
  FORCE3DPA_SMEM_VIEWS

#define FORCE3DPA_EPS2                                                         \
  const Real_type eps1 = std::numeric_limits<Real_type>::epsilon();            \
  const Real_type eps2 = eps1 * eps1;

// Stage 1 (thread plane z == 0, loops (q:x, l:y) over Q1D x Q1D): load basis
#define FORCE3DPA_1                                                            \
  if (l < fpa::L1D) { Bsmem[q][l] = FPA_B(q, l); }                             \
  if (l < fpa::D1D) { Btsmem[l][q] = FPA_Bt(l, q); }                           \
  if (l < fpa::D1D) { Gtsmem[l][q] = FPA_Gt(l, q); }

// Stage 2 (lx:x, ly:y, lz:z over L1D^3): load element energy
#define FORCE3DPA_2 Esmem[lx][ly][lz] = FPA_X(lx, ly, lz, e);

// Stage 3 (lz:z, ly:y, qx:x)
#define FORCE3DPA_3                                                            \
  Real_type u = 0.0;                                                           \
  for (Index_type lx = 0; lx < fpa::L1D; ++lx) {                               \
    u += Bsmem[qx][lx] * Esmem[lx][ly][lz];                                    \
  }                                                                            \
  MMQ0[lz][ly][qx] = u;

// Stage 4 (lz:z, qy:y, qx:x)
#define FORCE3DPA_4                                                            \
  Real_type u = 0.0;                                                           \
  for (Index_type ly = 0; ly < fpa::L1D; ++ly) {                               \
    u += Bsmem[qy][ly] * MMQ0[lz][ly][qx];                                     \
  }                                                                            \
  MQQ0[lz][qy][qx] = u;

// Stage 5 (qz:z, qy:y, qx:x)
#define FORCE3DPA_5                                                            \
  Real_type u = 0.0;                                                           \
  for (Index_type lz = 0; lz < fpa::L1D; ++lz) {                               \
    u += Bsmem[qz][lz] * MQQ0[lz][qy][qx];                                     \
  }                                                                            \
  QQQ[qz][qy][qx] = u;

// Stages 6-9 run once per output component c.
// Stage 6 (qz:z, qy:y, qx:x): scale by stress * J^-T
#define FORCE3DPA_6                                                            \
  const Real_type esx = QQQ[qz][qy][qx] * FPA_S(qx, qy, qz, e, 0, c);          \
  const Real_type esy = QQQ[qz][qy][qx] * FPA_S(qx, qy, qz, e, 1, c);          \
  const Real_type esz = QQQ[qz][qy][qx] * FPA_S(qx, qy, qz, e, 2, c);          \
  QQQ0[qz][qy][qx] = esx;                                                      \
  QQQ1[qz][qy][qx] = esy;                                                      \
  QQQ2[qz][qy][qx] = esz;

// Stage 7 (qz:z, qy:y, hx:x)
#define FORCE3DPA_7                                                            \
  Real_type u = 0.0;                                                           \
  Real_type v = 0.0;                                                           \
  Real_type w = 0.0;                                                           \
  for (Index_type qx = 0; qx < fpa::Q1D; ++qx) {                               \
    u += Gtsmem[hx][qx] * QQQ0[qz][qy][qx];                                    \
    v += Btsmem[hx][qx] * QQQ1[qz][qy][qx];                                    \
    w += Btsmem[hx][qx] * QQQ2[qz][qy][qx];                                    \
  }                                                                            \
  MQQ0[hx][qy][qz] = u;                                                        \
  MQQ1[hx][qy][qz] = v;                                                        \
  MQQ2[hx][qy][qz] = w;

// Stage 8 (qz:z, hy:y, hx:x)
#define FORCE3DPA_8                                                            \
  Real_type u = 0.0;                                                           \
  Real_type v = 0.0;                                                           \
  Real_type w = 0.0;                                                           \
  for (Index_type qy = 0; qy < fpa::Q1D; ++qy) {                               \
    u += MQQ0[hx][qy][qz] * Btsmem[hy][qy];                                    \
    v += MQQ1[hx][qy][qz] * Gtsmem[hy][qy];                                    \
    w += MQQ2[hx][qy][qz] * Btsmem[hy][qy];                                    \
  }                                                                            \
  MMQ0[hx][hy][qz] = u;                                                        \
  MMQ1[hx][hy][qz] = v;                                                        \
  MMQ2[hx][hy][qz] = w;

// Stage 9 (hz:z, hy:y, hx:x)
#define FORCE3DPA_9                                                            \
  Real_type u = 0.0;                                                           \
  Real_type v = 0.0;                                                           \
  Real_type w = 0.0;                                                           \
  for (Index_type qz = 0; qz < fpa::Q1D; ++qz) {                               \
    u += MMQ0[hx][hy][qz] * Btsmem[hz][qz];                                    \
    v += MMQ1[hx][hy][qz] * Btsmem[hz][qz];                                    \
    w += MMQ2[hx][hy][qz] * Gtsmem[hz][qz];                                    \
  }                                                                            \
  FPA_Y(hx, hy, hz, c, e) = u + v + w;

// Stage 10 (per c; hz:z, hy:y, hx:x): flush tiny values
#define FORCE3DPA_10                                                           \
  if (fabs(FPA_Y(hx, hy, hz, c, e)) < eps2) {                                  \
    FPA_Y(hx, hy, hz, c, e) = 0.0;                                             \
  }

namespace rajaperf {
class RunParams;

namespace apps {

// SYCL work-group local memory is allocated by the runtime as one struct.
struct FORCE3DPA_SharedMem {
  Real_type B[fpa::Q1D][fpa::L1D];
  Real_type Bt[fpa::D1D][fpa::Q1D];
  Real_type Gt[fpa::D1D][fpa::Q1D];
  Real_type E[fpa::L1D][fpa::L1D][fpa::L1D];
  Real_type sm0[3][fpa::Q1D * fpa::Q1D * fpa::Q1D];
  Real_type sm1[3][fpa::Q1D * fpa::Q1D * fpa::Q1D];
  Real_type QQQ[fpa::Q1D][fpa::Q1D][fpa::Q1D];
};

class FORCE3DPA : public KernelBase {
public:
  FORCE3DPA(const RunParams &params);

  ~FORCE3DPA();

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
  static const size_t default_gpu_block_size = fpa::Q1D * fpa::Q1D * fpa::Q1D;
  using gpu_block_sizes_type = integer::list_type<default_gpu_block_size>;

  Real_ptr m_B;
  Real_ptr m_Bt;
  Real_ptr m_Gt;
  Real_ptr m_S;
  Real_ptr m_X;
  Real_ptr m_Y;

  Index_type m_NE;
};

} // end namespace apps
} // end namespace rajaperf

#endif // closing endif for header file include guard
