//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// Element assembly of the 3D finite element mass matrix of MASS3DEA, computed
/// by sum factorization: the three quadrature directions are contracted one at
/// a time instead of all at once. Same B, D and M layouts as MASS3DEA and the
/// same matrix in exact arithmetic, with about 62 times fewer floating point
/// operations at the default orders.
///
/// for (Index_type e = 0; e < NE; ++e) {
///   BB(k,i,j)              = B(k,i) * B(k,j)
///   T1(i1,j1,k2,k3)        = sum_k1 BB(k1,i1,j1) * D(k1,k2,k3,e)
///   T2(i1,j1,i2,j2,k3)     = sum_k2 BB(k2,i2,j2) * T1(i1,j1,k2,k3)
///   M(i1,i2,i3,j1,j2,j3,e) = sum_k3 BB(k3,i3,j3) * T2(i1,j1,i2,j2,k3)
/// }
///
/// Every variant runs the same five stages per element (MASS3DEA_SUMFACT_1 to
/// _5 below), so every entry is the same sum in the same order on every back
/// end. CPU variants loop over the stage indices with the fastest index
/// innermost. GPU variants give each thread a flat index of the work array.
/// The work arrays keep i1 fastest and M is written in memory order.
///

#ifndef RAJAPerf_Apps_MASS3DEA_SUMFACT_HPP
#define RAJAPerf_Apps_MASS3DEA_SUMFACT_HPP

#define MASS3DEA_SUMFACT_DATA_SETUP                                            \
  Real_ptr B = m_B;                                                            \
  Real_ptr D = m_D;                                                            \
  Real_ptr M = m_M;                                                            \
  Index_type NE = m_NE;

#include "MASS3DEA.hpp"  // mea::D1D, mea::Q1D and the MEA_B, MEA_D, MEA_M layouts
#include "FEM_MACROS.hpp"

#include "common/KernelBase.hpp"

#include "RAJA/RAJA.hpp"

// Sizes of the work arrays of one element
namespace mea_sf {
constexpr RAJA::Index_type DD = mea::D1D;
constexpr RAJA::Index_type QQ = mea::Q1D;
constexpr RAJA::Index_type NBB = QQ * DD * DD;            // BB[k][i][j]
constexpr RAJA::Index_type NDQ = QQ * QQ * QQ;            // D of one element, MEA_D order
constexpr RAJA::Index_type NT1 = DD * DD * QQ * QQ;       // T1 stored [k3][k2][j1][i1]
constexpr RAJA::Index_type NT2 = DD * DD * DD * DD * QQ;  // T2 stored [k3][j2][j1][i2][i1]
constexpr RAJA::Index_type NM = DD * DD * DD * DD * DD * DD;
} // namespace mea_sf

#define MASS3DEA_SUMFACT_0                                                     \
  RAJA_TEAM_SHARED Real_type s_BB[mea_sf::NBB];                                \
  RAJA_TEAM_SHARED Real_type s_D[mea_sf::NDQ];                                 \
  RAJA_TEAM_SHARED Real_type s_T1[mea_sf::NT1];                                \
  RAJA_TEAM_SHARED Real_type s_T2[mea_sf::NT2];

#define MASS3DEA_SUMFACT_0_CPU                                                 \
  Real_type s_BB[mea_sf::NBB];                                                 \
  Real_type s_D[mea_sf::NDQ];                                                  \
  Real_type s_T1[mea_sf::NT1];                                                 \
  Real_type s_T2[mea_sf::NT2];

// The stages, each for one entry of its work array; the indices are named loop
// variables (CPU variants: nested loops with i1 or j fastest; GPU variants: one
// thread per flat index t, decomposed by MASS3DEA_SUMFACT_IDX_n)

// Stage 1, (k, i, j): BB[k][i][j] = B(k, i) * B(k, j)
#define MASS3DEA_SUMFACT_1                                                     \
  s_BB[(k * mea_sf::DD + i) * mea_sf::DD + j] = MEA_B(k, i) * MEA_B(k, j);

// Stage 2, flat t < NDQ: this element's D, in MEA_D order
#define MASS3DEA_SUMFACT_2 s_D[t] = D[t + mea_sf::NDQ * e];

// Stage 3, (i1, j1, k2, k3): T1 = sum over k1 of BB[k1][i1][j1] * D(k1, k2, k3)
#define MASS3DEA_SUMFACT_3                                                     \
  {                                                                            \
    Real_type s = 0.0;                                                         \
    for (Index_type k1 = 0; k1 < mea_sf::QQ; ++k1) {                           \
      s += s_BB[(k1 * mea_sf::DD + i1) * mea_sf::DD + j1] *                    \
           s_D[k1 + mea_sf::QQ * (k2 + mea_sf::QQ * k3)];                      \
    }                                                                          \
    s_T1[i1 + mea_sf::DD * (j1 + mea_sf::DD * (k2 + mea_sf::QQ * k3))] = s;    \
  }

// Stage 4, (i1, i2, j1, j2, k3): T2 = sum over k2 of BB[k2][i2][j2] * T1[i1][j1][k2][k3]
#define MASS3DEA_SUMFACT_4                                                     \
  {                                                                            \
    Real_type s = 0.0;                                                         \
    for (Index_type k2 = 0; k2 < mea_sf::QQ; ++k2) {                           \
      s += s_BB[(k2 * mea_sf::DD + i2) * mea_sf::DD + j2] *                    \
           s_T1[i1 + mea_sf::DD * (j1 + mea_sf::DD * (k2 + mea_sf::QQ * k3))]; \
    }                                                                          \
    s_T2[i1 + mea_sf::DD * (i2 + mea_sf::DD * (j1 + mea_sf::DD *               \
                            (j2 + mea_sf::DD * k3)))] = s;                     \
  }

// Stage 5, (i1, i2, i3, j1, j2, j3):
// M(i1, i2, i3, j1, j2, j3) = sum over k3 of BB[k3][i3][j3] * T2[i1][j1][i2][j2][k3]
#define MASS3DEA_SUMFACT_5                                                     \
  {                                                                            \
    Real_type s = 0.0;                                                         \
    for (Index_type k3 = 0; k3 < mea_sf::QQ; ++k3) {                           \
      s += s_BB[(k3 * mea_sf::DD + i3) * mea_sf::DD + j3] *                    \
           s_T2[i1 + mea_sf::DD * (i2 + mea_sf::DD * (j1 + mea_sf::DD *        \
                                   (j2 + mea_sf::DD * k3)))];                  \
    }                                                                          \
    MEA_M(i1, i2, i3, j1, j2, j3, e) = s;                                      \
  }

// CPU variants: one element's five stages as nested loops, fastest index
// innermost. Base variants use plain loops. RAJA variants use RAJA::loop with
// their inner_x policy inside a RAJA::launch team (ctx).
#define MASS3DEA_SUMFACT_CPU_STAGES                                            \
  CPU_FOREACH(k, x, mea_sf::QQ)                                                \
    CPU_FOREACH(i, y, mea_sf::DD)                                              \
      CPU_FOREACH(j, z, mea_sf::DD) { MASS3DEA_SUMFACT_1 }                     \
  CPU_FOREACH(t, x, mea_sf::NDQ) { MASS3DEA_SUMFACT_2 }                        \
  CPU_FOREACH(k3, x, mea_sf::QQ)                                               \
    CPU_FOREACH(k2, y, mea_sf::QQ)                                             \
      CPU_FOREACH(j1, z, mea_sf::DD)                                           \
        CPU_FOREACH(i1, w, mea_sf::DD) { MASS3DEA_SUMFACT_3 }                  \
  CPU_FOREACH(k3, x, mea_sf::QQ)                                               \
    CPU_FOREACH(j2, y, mea_sf::DD)                                             \
      CPU_FOREACH(j1, z, mea_sf::DD)                                           \
        CPU_FOREACH(i2, w, mea_sf::DD)                                         \
          CPU_FOREACH(i1, v, mea_sf::DD) { MASS3DEA_SUMFACT_4 }                \
  CPU_FOREACH(j3, x, mea_sf::DD)                                               \
    CPU_FOREACH(j2, y, mea_sf::DD)                                             \
      CPU_FOREACH(j1, z, mea_sf::DD)                                           \
        CPU_FOREACH(i3, w, mea_sf::DD)                                         \
          CPU_FOREACH(i2, v, mea_sf::DD)                                       \
            CPU_FOREACH(i1, u, mea_sf::DD) { MASS3DEA_SUMFACT_5 }

#define MASS3DEA_SUMFACT_RAJA_CPU_STAGES                                       \
  RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::QQ),                  \
    [&](Index_type k) {                                                        \
    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),                \
      [&](Index_type i) {                                                      \
      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),              \
        [&](Index_type j) { MASS3DEA_SUMFACT_1 });                             \
      });                                                                      \
    });                                                                        \
  RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::NDQ),                 \
    [&](Index_type t) { MASS3DEA_SUMFACT_2 });                                 \
  ctx.teamSync();                                                              \
  RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::QQ),                  \
    [&](Index_type k3) {                                                       \
    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::QQ),                \
      [&](Index_type k2) {                                                     \
      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),              \
        [&](Index_type j1) {                                                   \
        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),            \
          [&](Index_type i1) { MASS3DEA_SUMFACT_3 });                          \
        });                                                                    \
      });                                                                      \
    });                                                                        \
  ctx.teamSync();                                                              \
  RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::QQ),                  \
    [&](Index_type k3) {                                                       \
    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),                \
      [&](Index_type j2) {                                                     \
      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),              \
        [&](Index_type j1) {                                                   \
        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),            \
          [&](Index_type i2) {                                                 \
          RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),          \
            [&](Index_type i1) { MASS3DEA_SUMFACT_4 });                        \
          });                                                                  \
        });                                                                    \
      });                                                                      \
    });                                                                        \
  ctx.teamSync();                                                              \
  RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),                  \
    [&](Index_type j3) {                                                       \
    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),                \
      [&](Index_type j2) {                                                     \
      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),              \
        [&](Index_type j1) {                                                   \
        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),            \
          [&](Index_type i3) {                                                 \
          RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),          \
            [&](Index_type i2) {                                               \
            RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mea_sf::DD),        \
              [&](Index_type i1) { MASS3DEA_SUMFACT_5 });                      \
            });                                                                \
          });                                                                  \
        });                                                                    \
      });                                                                      \
    });

// GPU variants: the stage indices of flat index t, in each work array's memory
// order (consecutive threads write consecutive words)
#define MASS3DEA_SUMFACT_IDX_1                                                 \
  const Index_type k = t / (mea_sf::DD * mea_sf::DD);                          \
  const Index_type i = (t / mea_sf::DD) % mea_sf::DD;                          \
  const Index_type j = t % mea_sf::DD;

#define MASS3DEA_SUMFACT_IDX_3                                                 \
  const Index_type i1 = t % mea_sf::DD;                                        \
  const Index_type j1 = (t / mea_sf::DD) % mea_sf::DD;                         \
  const Index_type k2 = (t / (mea_sf::DD * mea_sf::DD)) % mea_sf::QQ;          \
  const Index_type k3 = t / (mea_sf::DD * mea_sf::DD * mea_sf::QQ);

#define MASS3DEA_SUMFACT_IDX_4                                                 \
  const Index_type i1 = t % mea_sf::DD;                                        \
  const Index_type i2 = (t / mea_sf::DD) % mea_sf::DD;                         \
  const Index_type j1 = (t / (mea_sf::DD * mea_sf::DD)) % mea_sf::DD;          \
  const Index_type j2 = (t / (mea_sf::DD * mea_sf::DD * mea_sf::DD)) % mea_sf::DD; \
  const Index_type k3 = t / (mea_sf::DD * mea_sf::DD * mea_sf::DD * mea_sf::DD);

#define MASS3DEA_SUMFACT_IDX_5                                                 \
  const Index_type i1 = t % mea_sf::DD;                                        \
  const Index_type i2 = (t / mea_sf::DD) % mea_sf::DD;                         \
  const Index_type i3 = (t / (mea_sf::DD * mea_sf::DD)) % mea_sf::DD;          \
  const Index_type j1 = (t / (mea_sf::DD * mea_sf::DD * mea_sf::DD)) % mea_sf::DD; \
  const Index_type j2 =                                                        \
      (t / (mea_sf::DD * mea_sf::DD * mea_sf::DD * mea_sf::DD)) % mea_sf::DD;  \
  const Index_type j3 =                                                        \
      t / (mea_sf::DD * mea_sf::DD * mea_sf::DD * mea_sf::DD * mea_sf::DD);

namespace rajaperf {
class RunParams;

namespace apps {

class MASS3DEA_SUMFACT : public KernelBase {
public:
  MASS3DEA_SUMFACT(const RunParams &params);

  ~MASS3DEA_SUMFACT();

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

  template <size_t block_size>
  void runCudaVariantImpl(VariantID vid);
  template <size_t block_size>
  void runHipVariantImpl(VariantID vid);

private:
  static const size_t default_gpu_block_size = 256;
  using gpu_block_sizes_type =
      integer::make_gpu_block_size_list_type<default_gpu_block_size>;

  Real_ptr m_B;
  Real_ptr m_D;
  Real_ptr m_M;

  Index_type m_NE;
};

} // end namespace apps
} // end namespace rajaperf

#endif // closing endif for header file include guard
