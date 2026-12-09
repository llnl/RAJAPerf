//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

// Laghos ForceMult3D / ForceMultTranspose3D, laghos_assembly.cpp.
// Q2-Q1: scalar L2 input (2^3), vector H1 output (3*3^3), and
// a full 3x3 stress*J^-T tensor at each of 4^3 quadrature points.
// Global arrays use MFEM's first-index-contiguous layout. Shared arrays,
// contraction order, barriers, and output overwrite follow the Laghos source.
#ifndef RAJAPerf_Apps_FORCE3DPA_KERNELS_HPP
#define RAJAPerf_Apps_FORCE3DPA_KERNELS_HPP
#include "RAJA/RAJA.hpp"
#include "common/RPTypes.hpp"
#include <cmath>
#include <limits>
namespace rajaperf {
namespace apps {
namespace fpa {
constexpr Index_type DIM = 3;
constexpr Index_type D1D = 3;
constexpr Index_type Q1D = 4;
constexpr Index_type L1D = 2;
constexpr Index_type H1Size = DIM * D1D * D1D * D1D;
constexpr Index_type L2Size = L1D * L1D * L1D;
constexpr Index_type StressSize = DIM * DIM * Q1D * Q1D * Q1D;
struct SerialContext {
  Index_type tx = 0, ty = 0, tz = 0, stride = 1;
  void sync() const {}
};
struct ForwardScratch {
  Real_type B[Q1D][L1D];
  Real_type Bt[D1D][Q1D];
  Real_type Gt[D1D][Q1D];
  Real_type E[L1D][L1D][L1D];
  Real_type sm0[3][Q1D * Q1D * Q1D];
  Real_type sm1[3][Q1D * Q1D * Q1D];
  Real_type QQQ[Q1D][Q1D][Q1D];
};
template <typename Context>
RAJA_HOST_DEVICE inline void
applyForward(Context ctx, ForwardScratch &scratch, Index_type e, Index_type NE,
             const Real_type *BL, const Real_type *BHt, const Real_type *GHt,
             const Real_type *S, const Real_type *X, Real_type *Y) {
  const Real_type eps1 = std::numeric_limits<Real_type>::epsilon();
  const Real_type eps2 = eps1 * eps1;
  const int z = ctx.tz;

  auto &B = scratch.B;
  auto &Bt = scratch.Bt;
  auto &Gt = scratch.Gt;

  auto &E = scratch.E;

  auto &sm0 = scratch.sm0;
  auto &sm1 = scratch.sm1;

  Real_type(*MMQ0)[D1D][Q1D] = (Real_type(*)[D1D][Q1D])(sm0 + 0);
  Real_type(*MMQ1)[D1D][Q1D] = (Real_type(*)[D1D][Q1D])(sm0 + 1);
  Real_type(*MMQ2)[D1D][Q1D] = (Real_type(*)[D1D][Q1D])(sm0 + 2);

  Real_type(*MQQ0)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm1 + 0);
  Real_type(*MQQ1)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm1 + 1);
  Real_type(*MQQ2)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm1 + 2);

  auto &QQQ = scratch.QQQ;
  Real_type(*QQQ0)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm0 + 0);
  Real_type(*QQQ1)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm0 + 1);
  Real_type(*QQQ2)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm0 + 2);

  if (z == 0) {
    for (Index_type q = ctx.tx; q < Q1D; q += ctx.stride) {
      for (Index_type l = ctx.ty; l < Q1D; l += ctx.stride) {
        if (l < L1D) {
          B[q][l] = BL[q + Q1D * l];
        }
        if (l < D1D) {
          Bt[l][q] = BHt[l + D1D * q];
        }
        if (l < D1D) {
          Gt[l][q] = GHt[l + D1D * q];
        }
      }
    }
  }
  ctx.sync();
  for (Index_type lx = ctx.tx; lx < L1D; lx += ctx.stride) {
    for (Index_type ly = ctx.ty; ly < L1D; ly += ctx.stride) {
      for (Index_type lz = ctx.tz; lz < L1D; lz += ctx.stride) {
        E[lx][ly][lz] = X[lx + L1D * (ly + L1D * (lz + L1D * e))];
      }
    }
  }
  ctx.sync();
  for (Index_type lz = ctx.tz; lz < L1D; lz += ctx.stride) {
    for (Index_type ly = ctx.ty; ly < L1D; ly += ctx.stride) {
      for (Index_type qx = ctx.tx; qx < Q1D; qx += ctx.stride) {
        Real_type u = 0.0;
        for (int lx = 0; lx < L1D; ++lx) {
          u += B[qx][lx] * E[lx][ly][lz];
        }
        MMQ0[lz][ly][qx] = u;
      }
    }
  }
  ctx.sync();
  for (Index_type lz = ctx.tz; lz < L1D; lz += ctx.stride) {
    for (Index_type qy = ctx.ty; qy < Q1D; qy += ctx.stride) {
      for (Index_type qx = ctx.tx; qx < Q1D; qx += ctx.stride) {
        Real_type u = 0.0;
        for (int ly = 0; ly < L1D; ++ly) {
          u += B[qy][ly] * MMQ0[lz][ly][qx];
        }
        MQQ0[lz][qy][qx] = u;
      }
    }
  }
  ctx.sync();
  for (Index_type qz = ctx.tz; qz < Q1D; qz += ctx.stride) {
    for (Index_type qy = ctx.ty; qy < Q1D; qy += ctx.stride) {
      for (Index_type qx = ctx.tx; qx < Q1D; qx += ctx.stride) {
        Real_type u = 0.0;
        for (int lz = 0; lz < L1D; ++lz) {
          u += B[qz][lz] * MQQ0[lz][qy][qx];
        }
        QQQ[qz][qy][qx] = u;
      }
    }
  }
  ctx.sync();
  for (int c = 0; c < 3; ++c) {
    for (Index_type qz = ctx.tz; qz < Q1D; qz += ctx.stride) {
      for (Index_type qy = ctx.ty; qy < Q1D; qy += ctx.stride) {
        for (Index_type qx = ctx.tx; qx < Q1D; qx += ctx.stride) {
          const Real_type esx =
              QQQ[qz][qy][qx] *
              S[qx + Q1D * (qy + Q1D * (qz + Q1D * (e + NE * (0 + DIM * c))))];
          const Real_type esy =
              QQQ[qz][qy][qx] *
              S[qx + Q1D * (qy + Q1D * (qz + Q1D * (e + NE * (1 + DIM * c))))];
          const Real_type esz =
              QQQ[qz][qy][qx] *
              S[qx + Q1D * (qy + Q1D * (qz + Q1D * (e + NE * (2 + DIM * c))))];
          QQQ0[qz][qy][qx] = esx;
          QQQ1[qz][qy][qx] = esy;
          QQQ2[qz][qy][qx] = esz;
        }
      }
    }
    ctx.sync();
    for (Index_type qz = ctx.tz; qz < Q1D; qz += ctx.stride) {
      for (Index_type qy = ctx.ty; qy < Q1D; qy += ctx.stride) {
        for (Index_type hx = ctx.tx; hx < D1D; hx += ctx.stride) {
          Real_type u = 0.0;
          Real_type v = 0.0;
          Real_type w = 0.0;
          for (int qx = 0; qx < Q1D; ++qx) {
            u += Gt[hx][qx] * QQQ0[qz][qy][qx];
            v += Bt[hx][qx] * QQQ1[qz][qy][qx];
            w += Bt[hx][qx] * QQQ2[qz][qy][qx];
          }
          MQQ0[hx][qy][qz] = u;
          MQQ1[hx][qy][qz] = v;
          MQQ2[hx][qy][qz] = w;
        }
      }
    }
    ctx.sync();
    for (Index_type qz = ctx.tz; qz < Q1D; qz += ctx.stride) {
      for (Index_type hy = ctx.ty; hy < D1D; hy += ctx.stride) {
        for (Index_type hx = ctx.tx; hx < D1D; hx += ctx.stride) {
          Real_type u = 0.0;
          Real_type v = 0.0;
          Real_type w = 0.0;
          for (int qy = 0; qy < Q1D; ++qy) {
            u += MQQ0[hx][qy][qz] * Bt[hy][qy];
            v += MQQ1[hx][qy][qz] * Gt[hy][qy];
            w += MQQ2[hx][qy][qz] * Bt[hy][qy];
          }
          MMQ0[hx][hy][qz] = u;
          MMQ1[hx][hy][qz] = v;
          MMQ2[hx][hy][qz] = w;
        }
      }
    }
    ctx.sync();
    for (Index_type hz = ctx.tz; hz < D1D; hz += ctx.stride) {
      for (Index_type hy = ctx.ty; hy < D1D; hy += ctx.stride) {
        for (Index_type hx = ctx.tx; hx < D1D; hx += ctx.stride) {
          Real_type u = 0.0;
          Real_type v = 0.0;
          Real_type w = 0.0;
          for (int qz = 0; qz < Q1D; ++qz) {
            u += MMQ0[hx][hy][qz] * Bt[hz][qz];
            v += MMQ1[hx][hy][qz] * Bt[hz][qz];
            w += MMQ2[hx][hy][qz] * Gt[hz][qz];
          }
          Y[hx + D1D * (hy + D1D * (hz + D1D * (c + DIM * e)))] = u + v + w;
        }
      }
    }
    ctx.sync();
  }
  for (int c = 0; c < 3; ++c) {
    for (Index_type hz = ctx.tz; hz < D1D; hz += ctx.stride) {
      for (Index_type hy = ctx.ty; hy < D1D; hy += ctx.stride) {
        for (Index_type hx = ctx.tx; hx < D1D; hx += ctx.stride) {
          const Real_type v =
              Y[hx + D1D * (hy + D1D * (hz + D1D * (c + DIM * e)))];
          if (fabs(v) < eps2) {
            Y[hx + D1D * (hy + D1D * (hz + D1D * (c + DIM * e)))] = 0.0;
          }
        }
      }
    }
    ctx.sync();
  }
}
struct TransposeScratch {
  Real_type Bt[L1D][Q1D];
  Real_type B[Q1D][D1D];
  Real_type G[Q1D][D1D];
  Real_type sm0[3][Q1D * Q1D * Q1D];
  Real_type sm1[3][Q1D * Q1D * Q1D];
  Real_type QQQ[Q1D][Q1D][Q1D];
};
template <typename Context>
RAJA_HOST_DEVICE inline void
applyTranspose(Context ctx, TransposeScratch &scratch, Index_type e,
               Index_type NE, const Real_type *BLt, const Real_type *BH,
               const Real_type *GH, const Real_type *S, const Real_type *X,
               Real_type *Y) {
  const int z = ctx.tz;

  auto &Bt = scratch.Bt;
  auto &B = scratch.B;
  auto &G = scratch.G;

  auto &sm0 = scratch.sm0;
  auto &sm1 = scratch.sm1;
  Real_type(*V)[D1D][D1D] = (Real_type(*)[D1D][D1D])(sm0 + 0);
  Real_type(*MMQ0)[D1D][Q1D] = (Real_type(*)[D1D][Q1D])(sm0 + 1);
  Real_type(*MMQ1)[D1D][Q1D] = (Real_type(*)[D1D][Q1D])(sm0 + 2);

  Real_type(*MQQ0)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm1 + 0);
  Real_type(*MQQ1)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm1 + 1);
  Real_type(*MQQ2)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm1 + 2);

  Real_type(*QQQ0)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm0 + 0);
  Real_type(*QQQ1)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm0 + 1);
  Real_type(*QQQ2)[Q1D][Q1D] = (Real_type(*)[Q1D][Q1D])(sm0 + 2);

  auto &QQQ = scratch.QQQ;

  if (z == 0) {
    for (Index_type q = ctx.tx; q < Q1D; q += ctx.stride) {
      for (Index_type h = ctx.ty; h < Q1D; h += ctx.stride) {
        if (h < D1D) {
          B[q][h] = BH[q + Q1D * h];
        }
        if (h < D1D) {
          G[q][h] = GH[q + Q1D * h];
        }
        const int l = h;
        if (l < L1D) {
          Bt[l][q] = BLt[l + L1D * q];
        }
      }
    }
  }
  ctx.sync();
  for (Index_type qz = ctx.tz; qz < Q1D; qz += ctx.stride) {
    for (Index_type qy = ctx.ty; qy < Q1D; qy += ctx.stride) {
      for (Index_type qx = ctx.tx; qx < Q1D; qx += ctx.stride) {
        QQQ[qz][qy][qx] = 0.0;
      }
    }
  }
  ctx.sync();

  for (int c = 0; c < DIM; ++c) {
    for (Index_type dx = ctx.tx; dx < D1D; dx += ctx.stride) {
      for (Index_type dy = ctx.ty; dy < D1D; dy += ctx.stride) {
        for (Index_type dz = ctx.tz; dz < D1D; dz += ctx.stride) {
          V[dx][dy][dz] = X[dx + D1D * (dy + D1D * (dz + D1D * (c + DIM * e)))];
        }
      }
    }
    ctx.sync();
    for (Index_type dz = ctx.tz; dz < D1D; dz += ctx.stride) {
      for (Index_type dy = ctx.ty; dy < D1D; dy += ctx.stride) {
        for (Index_type qx = ctx.tx; qx < Q1D; qx += ctx.stride) {
          Real_type u = 0.0;
          Real_type v = 0.0;
          for (int dx = 0; dx < D1D; ++dx) {
            const Real_type input = V[dx][dy][dz];
            u += G[qx][dx] * input;
            v += B[qx][dx] * input;
          }
          MMQ0[dz][dy][qx] = u;
          MMQ1[dz][dy][qx] = v;
        }
      }
    }
    ctx.sync();
    for (Index_type dz = ctx.tz; dz < D1D; dz += ctx.stride) {
      for (Index_type qy = ctx.ty; qy < Q1D; qy += ctx.stride) {
        for (Index_type qx = ctx.tx; qx < Q1D; qx += ctx.stride) {
          Real_type u = 0.0;
          Real_type v = 0.0;
          Real_type w = 0.0;
          for (int dy = 0; dy < D1D; ++dy) {
            u += MMQ0[dz][dy][qx] * B[qy][dy];
            v += MMQ1[dz][dy][qx] * G[qy][dy];
            w += MMQ1[dz][dy][qx] * B[qy][dy];
          }
          MQQ0[dz][qy][qx] = u;
          MQQ1[dz][qy][qx] = v;
          MQQ2[dz][qy][qx] = w;
        }
      }
    }
    ctx.sync();
    for (Index_type qz = ctx.tz; qz < Q1D; qz += ctx.stride) {
      for (Index_type qy = ctx.ty; qy < Q1D; qy += ctx.stride) {
        for (Index_type qx = ctx.tx; qx < Q1D; qx += ctx.stride) {
          Real_type u = 0.0;
          Real_type v = 0.0;
          Real_type w = 0.0;
          for (int dz = 0; dz < D1D; ++dz) {
            u += MQQ0[dz][qy][qx] * B[qz][dz];
            v += MQQ1[dz][qy][qx] * B[qz][dz];
            w += MQQ2[dz][qy][qx] * G[qz][dz];
          }
          QQQ0[qz][qy][qx] = u;
          QQQ1[qz][qy][qx] = v;
          QQQ2[qz][qy][qx] = w;
        }
      }
    }
    ctx.sync();
    for (Index_type qz = ctx.tz; qz < Q1D; qz += ctx.stride) {
      for (Index_type qy = ctx.ty; qy < Q1D; qy += ctx.stride) {
        for (Index_type qx = ctx.tx; qx < Q1D; qx += ctx.stride) {
          const Real_type esx =
              QQQ0[qz][qy][qx] *
              S[qx + Q1D * (qy + Q1D * (qz + Q1D * (e + NE * (0 + DIM * c))))];
          const Real_type esy =
              QQQ1[qz][qy][qx] *
              S[qx + Q1D * (qy + Q1D * (qz + Q1D * (e + NE * (1 + DIM * c))))];
          const Real_type esz =
              QQQ2[qz][qy][qx] *
              S[qx + Q1D * (qy + Q1D * (qz + Q1D * (e + NE * (2 + DIM * c))))];
          QQQ[qz][qy][qx] += esx + esy + esz;
        }
      }
    }
    ctx.sync();
  }
  ctx.sync();
  for (Index_type qz = ctx.tz; qz < Q1D; qz += ctx.stride) {
    for (Index_type qy = ctx.ty; qy < Q1D; qy += ctx.stride) {
      for (Index_type lx = ctx.tx; lx < L1D; lx += ctx.stride) {
        Real_type u = 0.0;
        for (int qx = 0; qx < Q1D; ++qx) {
          u += QQQ[qz][qy][qx] * Bt[lx][qx];
        }
        MQQ0[qz][qy][lx] = u;
      }
    }
  }
  ctx.sync();
  for (Index_type qz = ctx.tz; qz < Q1D; qz += ctx.stride) {
    for (Index_type ly = ctx.ty; ly < L1D; ly += ctx.stride) {
      for (Index_type lx = ctx.tx; lx < L1D; lx += ctx.stride) {
        Real_type u = 0.0;
        for (int qy = 0; qy < Q1D; ++qy) {
          u += MQQ0[qz][qy][lx] * Bt[ly][qy];
        }
        MMQ0[qz][ly][lx] = u;
      }
    }
  }
  ctx.sync();
  for (Index_type lz = ctx.tz; lz < L1D; lz += ctx.stride) {
    for (Index_type ly = ctx.ty; ly < L1D; ly += ctx.stride) {
      for (Index_type lx = ctx.tx; lx < L1D; lx += ctx.stride) {
        Real_type u = 0.0;
        for (int qz = 0; qz < Q1D; ++qz) {
          u += MMQ0[qz][ly][lx] * Bt[lz][qz];
        }
        Y[lx + L1D * (ly + L1D * (lz + L1D * e))] = u;
      }
    }
  }
  ctx.sync();
}
} // namespace fpa
} // namespace apps
} // namespace rajaperf
#endif
