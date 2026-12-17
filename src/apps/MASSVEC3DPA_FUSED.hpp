//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// MASSVEC3DPA_FUSED kernel reference implementation:
///
/// The action of the 3D mass matrix on a block vector with DIM = 3 components
/// (see MASSVEC3DPA.hpp), with the component loop fused into each stage of the
/// sum factorization. MASSVEC3DPA runs the seven stages once per component,
/// one component after the other (7 * DIM = 21 block-wide synchronizations per
/// element); here each stage applies to all components before the next stage
/// begins (7 synchronizations per element), and the quadrature data D and the
/// basis values loaded from shared memory are reused across the components.
/// The arithmetic per component, and its order, is that of MASSVEC3DPA.
///
/// for (Index_type e = 0; e < NE; ++e) {
///
///  constexpr Index_type MQ1 = mvpaf::Q1D;
///  constexpr Index_type MD1 = mvpaf::D1D;
///  constexpr Index_type MDQ = (MQ1 > MD1) ? MQ1 : MD1;
///  constexpr Index_type NC = mvpaf::DIM;
///
///  Real_type smB[MQ1][MD1];
///  Real_type smBt[MD1][MQ1];
///  Real_type sm0[NC * MDQ * MDQ * MDQ];
///  Real_type sm1[NC * MDQ * MDQ * MDQ];
///  Real_type(*smX)[MD1][MD1][MD1] = (Real_type(*)[MD1][MD1][MD1])sm0;
///  Real_type(*DDQ)[MD1][MD1][MQ1] = (Real_type(*)[MD1][MD1][MQ1])sm1;
///  Real_type(*DQQ)[MD1][MQ1][MQ1] = (Real_type(*)[MD1][MQ1][MQ1])sm0;
///  Real_type(*QQQ)[MQ1][MQ1][MQ1] = (Real_type(*)[MQ1][MQ1][MQ1])sm1;
///  Real_type(*QQD)[MQ1][MQ1][MD1] = (Real_type(*)[MQ1][MQ1][MD1])sm0;
///  Real_type(*QDD)[MQ1][MD1][MD1] = (Real_type(*)[MQ1][MD1][MD1])sm1;
///
///  for (Index_type d = 0; d < mvpaf::D1D; ++d) {
///    for (Index_type q = 0; q < mvpaf::Q1D; ++q) {
///      Real_type r_smB = MVPAF_B(q, d);
///      smB[q][d] = r_smB;
///      smBt[d][q] = r_smB;
///    }
///  }
///
///  for (Index_type dz = 0; dz < mvpaf::D1D; ++dz) {
///    for (Index_type dy = 0; dy < mvpaf::D1D; ++dy) {
///      for (Index_type dx = 0; dx < mvpaf::D1D; ++dx) {
///
///        for (Index_type c = 0; c < NC; ++c) {
///          smX[c][dz][dy][dx] = MVPAF_X(dx, dy, dz, c, e);
///        }
///      }
///    }
///  }
///
///  for (Index_type dz = 0; dz < mvpaf::D1D; ++dz) {
///    for (Index_type dy = 0; dy < mvpaf::D1D; ++dy) {
///      for (Index_type qx = 0; qx < mvpaf::Q1D; ++qx) {
///
///        Real_type u[NC];
///        for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }
///        for (Index_type dx = 0; dx < mvpaf::D1D; ++dx) {
///          const Real_type b = smB[qx][dx];
///          for (Index_type c = 0; c < NC; ++c) {
///            u[c] += smX[c][dz][dy][dx] * b;
///          }
///        }
///        for (Index_type c = 0; c < NC; ++c) { DDQ[c][dz][dy][qx] = u[c]; }
///      }
///    }
///  }
///
///  for (Index_type dz = 0; dz < mvpaf::D1D; ++dz) {
///    for (Index_type qy = 0; qy < mvpaf::Q1D; ++qy) {
///      for (Index_type qx = 0; qx < mvpaf::Q1D; ++qx) {
///
///        Real_type u[NC];
///        for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }
///        for (Index_type dy = 0; dy < mvpaf::D1D; ++dy) {
///          const Real_type b = smB[qy][dy];
///          for (Index_type c = 0; c < NC; ++c) {
///            u[c] += DDQ[c][dz][dy][qx] * b;
///          }
///        }
///        for (Index_type c = 0; c < NC; ++c) { DQQ[c][dz][qy][qx] = u[c]; }
///      }
///    }
///  }
///
///  for (Index_type qz = 0; qz < mvpaf::Q1D; ++qz) {
///    for (Index_type qy = 0; qy < mvpaf::Q1D; ++qy) {
///      for (Index_type qx = 0; qx < mvpaf::Q1D; ++qx) {
///
///        Real_type u[NC];
///        for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }
///        for (Index_type dz = 0; dz < mvpaf::D1D; ++dz) {
///          const Real_type b = smB[qz][dz];
///          for (Index_type c = 0; c < NC; ++c) {
///            u[c] += DQQ[c][dz][qy][qx] * b;
///          }
///        }
///        const Real_type r_D = MVPAF_D(qx, qy, qz, e);
///        for (Index_type c = 0; c < NC; ++c) { QQQ[c][qz][qy][qx] = u[c] * r_D; }
///      }
///    }
///  }
///
///  for (Index_type qz = 0; qz < mvpaf::Q1D; ++qz) {
///    for (Index_type qy = 0; qy < mvpaf::Q1D; ++qy) {
///      for (Index_type dx = 0; dx < mvpaf::D1D; ++dx) {
///
///        Real_type u[NC];
///        for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }
///        for (Index_type qx = 0; qx < mvpaf::Q1D; ++qx) {
///          const Real_type b = smBt[dx][qx];
///          for (Index_type c = 0; c < NC; ++c) {
///            u[c] += QQQ[c][qz][qy][qx] * b;
///          }
///        }
///        for (Index_type c = 0; c < NC; ++c) { QQD[c][qz][qy][dx] = u[c]; }
///      }
///    }
///  }
///
///  for (Index_type qz = 0; qz < mvpaf::Q1D; ++qz) {
///    for (Index_type dy = 0; dy < mvpaf::D1D; ++dy) {
///      for (Index_type dx = 0; dx < mvpaf::D1D; ++dx) {
///
///        Real_type u[NC];
///        for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }
///        for (Index_type qy = 0; qy < mvpaf::Q1D; ++qy) {
///          const Real_type b = smBt[dy][qy];
///          for (Index_type c = 0; c < NC; ++c) {
///            u[c] += QQD[c][qz][qy][dx] * b;
///          }
///        }
///        for (Index_type c = 0; c < NC; ++c) { QDD[c][qz][dy][dx] = u[c]; }
///      }
///    }
///  }
///
///  for (Index_type dz = 0; dz < mvpaf::D1D; ++dz) {
///    for (Index_type dy = 0; dy < mvpaf::D1D; ++dy) {
///      for (Index_type dx = 0; dx < mvpaf::D1D; ++dx) {
///
///        Real_type u[NC];
///        for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }
///        for (Index_type qz = 0; qz < mvpaf::Q1D; ++qz) {
///          const Real_type b = smBt[dz][qz];
///          for (Index_type c = 0; c < NC; ++c) {
///            u[c] += QDD[c][qz][dy][dx] * b;
///          }
///        }
///        for (Index_type c = 0; c < NC; ++c) { MVPAF_Y(dx, dy, dz, c, e) = u[c]; }
///      }
///    }
///  }
///
/// } // element loop
///

#ifndef RAJAPerf_Apps_MASSVEC3DPA_FUSED_HPP
#define RAJAPerf_Apps_MASSVEC3DPA_FUSED_HPP

#define MASSVEC3DPA_FUSED_DATA_SETUP                                           \
  Real_ptr B = m_B;                                                            \
  Real_ptr D = m_D;                                                            \
  Real_ptr X = m_X;                                                            \
  Real_ptr Y = m_Y;                                                            \
  Index_type NE = m_NE;

#include "FEM_MACROS.hpp"
#include "common/KernelBase.hpp"

#include "RAJA/RAJA.hpp"

// Number of Dofs/Qpts in 1D (same problem as MASSVEC3DPA)
namespace mvpaf {
constexpr RAJA::Index_type D1D = 3;
constexpr RAJA::Index_type Q1D = 4;
constexpr RAJA::Index_type DIM = 3;
} // namespace mvpaf
#define MVPAF_B(x, y) B[x + mvpaf::Q1D * y]
#define MVPAF_X(dx, dy, dz, c, e)                                              \
  X[dx + mvpaf::D1D * dy + mvpaf::D1D * mvpaf::D1D * dz +                      \
    mvpaf::D1D * mvpaf::D1D * mvpaf::D1D * c +                                 \
    mvpaf::D1D * mvpaf::D1D * mvpaf::D1D * mvpaf::DIM * e]
#define MVPAF_Y(dx, dy, dz, c, e)                                              \
  Y[dx + mvpaf::D1D * dy + mvpaf::D1D * mvpaf::D1D * dz +                      \
    mvpaf::D1D * mvpaf::D1D * mvpaf::D1D * c +                                 \
    mvpaf::D1D * mvpaf::D1D * mvpaf::D1D * mvpaf::DIM * e]
#define MVPAF_D(qx, qy, qz, e)                                                 \
  D[qx + mvpaf::Q1D * qy + mvpaf::Q1D * mvpaf::Q1D * qz +                      \
    mvpaf::Q1D * mvpaf::Q1D * mvpaf::Q1D * e]

#define MASSVEC3DPA_FUSED_0_SHARED_VIEWS                                       \
  Real_type(*smX)[MD1][MD1][MD1] = (Real_type(*)[MD1][MD1][MD1])sm0;           \
  Real_type(*DDQ)[MD1][MD1][MQ1] = (Real_type(*)[MD1][MD1][MQ1])sm1;           \
  Real_type(*DQQ)[MD1][MQ1][MQ1] = (Real_type(*)[MD1][MQ1][MQ1])sm0;           \
  Real_type(*QQQ)[MQ1][MQ1][MQ1] = (Real_type(*)[MQ1][MQ1][MQ1])sm1;           \
  Real_type(*QQD)[MQ1][MQ1][MD1] = (Real_type(*)[MQ1][MQ1][MD1])sm0;           \
  Real_type(*QDD)[MQ1][MD1][MD1] = (Real_type(*)[MQ1][MD1][MD1])sm1;

#define MASSVEC3DPA_FUSED_0_CPU                                                \
  constexpr Index_type MQ1 = mvpaf::Q1D;                                       \
  constexpr Index_type MD1 = mvpaf::D1D;                                       \
  constexpr Index_type MDQ = (MQ1 > MD1) ? MQ1 : MD1;                          \
  constexpr Index_type NC = mvpaf::DIM;                                        \
  /*RAJA_TEAM_SHARED*/ Real_type smB[MQ1][MD1];                                \
  /*RAJA_TEAM_SHARED*/ Real_type smBt[MD1][MQ1];                               \
  /*RAJA_TEAM_SHARED*/ Real_type sm0[NC * MDQ * MDQ * MDQ];                    \
  /*RAJA_TEAM_SHARED*/ Real_type sm1[NC * MDQ * MDQ * MDQ];                    \
  MASSVEC3DPA_FUSED_0_SHARED_VIEWS

#define MASSVEC3DPA_FUSED_0_GPU                                                \
  constexpr Index_type MQ1 = mvpaf::Q1D;                                       \
  constexpr Index_type MD1 = mvpaf::D1D;                                       \
  constexpr Index_type MDQ = (MQ1 > MD1) ? MQ1 : MD1;                          \
  constexpr Index_type NC = mvpaf::DIM;                                        \
  RAJA_TEAM_SHARED Real_type smB[MQ1][MD1];                                    \
  RAJA_TEAM_SHARED Real_type smBt[MD1][MQ1];                                   \
  RAJA_TEAM_SHARED Real_type sm0[NC * MDQ * MDQ * MDQ];                        \
  RAJA_TEAM_SHARED Real_type sm1[NC * MDQ * MDQ * MDQ];                        \
  MASSVEC3DPA_FUSED_0_SHARED_VIEWS

#define MASSVEC3DPA_FUSED_1                                                    \
  Real_type r_smB = MVPAF_B(q, d);                                             \
  smB[q][d] = r_smB;                                                           \
  smBt[d][q] = r_smB;

#define MASSVEC3DPA_FUSED_2                                                    \
  for (Index_type c = 0; c < NC; ++c) {                                        \
    smX[c][dz][dy][dx] = MVPAF_X(dx, dy, dz, c, e);                            \
  }

// NC * 2 * mvpaf::D1D * mvpaf::Q1D * mvpaf::D1D * mvpaf::D1D
#define MASSVEC3DPA_FUSED_3                                                    \
  Real_type u[NC];                                                             \
  for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }                          \
  for (Index_type dx = 0; dx < mvpaf::D1D; ++dx) {                             \
    const Real_type b = smB[qx][dx];                                           \
    for (Index_type c = 0; c < NC; ++c) {                                      \
      u[c] += smX[c][dz][dy][dx] * b;                                          \
    }                                                                          \
  }                                                                            \
  for (Index_type c = 0; c < NC; ++c) { DDQ[c][dz][dy][qx] = u[c]; }

// NC * 2 * mvpaf::D1D * mvpaf::Q1D * mvpaf::Q1D * mvpaf::D1D
#define MASSVEC3DPA_FUSED_4                                                    \
  Real_type u[NC];                                                             \
  for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }                          \
  for (Index_type dy = 0; dy < mvpaf::D1D; ++dy) {                             \
    const Real_type b = smB[qy][dy];                                           \
    for (Index_type c = 0; c < NC; ++c) {                                      \
      u[c] += DDQ[c][dz][dy][qx] * b;                                          \
    }                                                                          \
  }                                                                            \
  for (Index_type c = 0; c < NC; ++c) { DQQ[c][dz][qy][qx] = u[c]; }

// NC * (2 * mvpaf::D1D * mvpaf::Q1D * mvpaf::Q1D * mvpaf::Q1D +
//       mvpaf::Q1D * mvpaf::Q1D * mvpaf::Q1D)
#define MASSVEC3DPA_FUSED_5                                                    \
  Real_type u[NC];                                                             \
  for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }                          \
  for (Index_type dz = 0; dz < mvpaf::D1D; ++dz) {                             \
    const Real_type b = smB[qz][dz];                                           \
    for (Index_type c = 0; c < NC; ++c) {                                      \
      u[c] += DQQ[c][dz][qy][qx] * b;                                          \
    }                                                                          \
  }                                                                            \
  const Real_type r_D = MVPAF_D(qx, qy, qz, e);                                \
  for (Index_type c = 0; c < NC; ++c) { QQQ[c][qz][qy][qx] = u[c] * r_D; }

// NC * 2 * mvpaf::Q1D * mvpaf::D1D * mvpaf::Q1D * mvpaf::Q1D
#define MASSVEC3DPA_FUSED_6                                                    \
  Real_type u[NC];                                                             \
  for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }                          \
  for (Index_type qx = 0; qx < mvpaf::Q1D; ++qx) {                             \
    const Real_type b = smBt[dx][qx];                                          \
    for (Index_type c = 0; c < NC; ++c) {                                      \
      u[c] += QQQ[c][qz][qy][qx] * b;                                          \
    }                                                                          \
  }                                                                            \
  for (Index_type c = 0; c < NC; ++c) { QQD[c][qz][qy][dx] = u[c]; }

// NC * 2 * mvpaf::Q1D * mvpaf::D1D * mvpaf::D1D * mvpaf::Q1D
#define MASSVEC3DPA_FUSED_7                                                    \
  Real_type u[NC];                                                             \
  for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }                          \
  for (Index_type qy = 0; qy < mvpaf::Q1D; ++qy) {                             \
    const Real_type b = smBt[dy][qy];                                          \
    for (Index_type c = 0; c < NC; ++c) {                                      \
      u[c] += QQD[c][qz][qy][dx] * b;                                          \
    }                                                                          \
  }                                                                            \
  for (Index_type c = 0; c < NC; ++c) { QDD[c][qz][dy][dx] = u[c]; }

// NC * 2 * mvpaf::Q1D * mvpaf::D1D * mvpaf::D1D * mvpaf::D1D
#define MASSVEC3DPA_FUSED_8                                                    \
  Real_type u[NC];                                                             \
  for (Index_type c = 0; c < NC; ++c) { u[c] = 0.0; }                          \
  for (Index_type qz = 0; qz < mvpaf::Q1D; ++qz) {                             \
    const Real_type b = smBt[dz][qz];                                          \
    for (Index_type c = 0; c < NC; ++c) {                                      \
      u[c] += QDD[c][qz][dy][dx] * b;                                          \
    }                                                                          \
  }                                                                            \
  for (Index_type c = 0; c < NC; ++c) { MVPAF_Y(dx, dy, dz, c, e) = u[c]; }

namespace rajaperf {
class RunParams;

namespace apps {

class MASSVEC3DPA_FUSED : public KernelBase {
public:
  MASSVEC3DPA_FUSED(const RunParams &params);

  ~MASSVEC3DPA_FUSED();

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

  template <size_t block_size, size_t tune_idx>
  void runCudaVariantImpl(VariantID vid);
  template <size_t block_size, size_t tune_idx>
  void runHipVariantImpl(VariantID vid);

private:
  static const size_t default_gpu_block_size =
      mvpaf::Q1D * mvpaf::Q1D * mvpaf::Q1D;
  using gpu_block_sizes_type = integer::list_type<default_gpu_block_size>;

  Real_ptr m_B;
  Real_ptr m_D;
  Real_ptr m_X;
  Real_ptr m_Y;

  Index_type m_NE;
};

} // end namespace apps
} // end namespace rajaperf

#endif // closing endif for header file include guard
