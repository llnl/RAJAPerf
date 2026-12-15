//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "common/RAJAPerfSuite.hpp"
#include "AppsData.hpp"

#include <iostream>
#include <vector>

namespace rajaperf
{
namespace apps
{


std::ostream& operator<<(std::ostream& stream, const ADomain& domain)
{
   return stream

     << "ADomain"

     << " ndims " << domain.ndims
     << " NPNL " << domain.NPNL
     << " NPNR " << domain.NPNR

     << " imin " << domain.imin
     << " jmin " << domain.jmin
     << " kmin " << domain.kmin
     << " imax " << domain.imax
     << " jmax " << domain.jmax
     << " kmax " << domain.kmax

     << " jp " << domain.jp
     << " kp " << domain.kp
     << " nnalls " << domain.nnalls

     << " fpn " << domain.fpn
     << " lpn " << domain.lpn
     << " frn " << domain.frn
     << " lrn " << domain.lrn

     << " fpz " << domain.fpz
     << " lpz " << domain.lpz

     << " n_real_zones " << domain.n_real_zones
     << " n_real_nodes " << domain.n_real_nodes ;
}

//
// Set zone indices for 2d mesh.
//
void setRealZones_2d(Index_type* real_zones,
                     const ADomain& domain)
{
  if (domain.ndims != 2) {
    getCout() << "\n******* ERROR!!! domain is not 2d *******" << std::endl;
    return;
  }

  Index_type imin = domain.imin;
  Index_type imax = domain.imax;
  Index_type jmin = domain.jmin;
  Index_type jmax = domain.jmax;

  Index_type jp = domain.jp;

  Index_type j_stride = (imax - imin);

  for (Index_type j = jmin; j < jmax; j++) {
     for (Index_type i = imin; i < imax; i++) {
        Index_type iz = i + j*jp ;

        Index_type il = (i-imin) + (j-jmin)*j_stride ;
        real_zones[il] = iz;
     }
  }
}

//
// Set zone indices for 3d mesh.
//
void setRealZones_3d(Index_type* real_zones,
                     const ADomain& domain)
{
  if (domain.ndims != 3) {
    getCout() << "\n******* ERROR!!! domain is not 3d *******" << std::endl;
    return;
  }

  Index_type imin = domain.imin;
  Index_type imax = domain.imax;
  Index_type jmin = domain.jmin;
  Index_type jmax = domain.jmax;
  Index_type kmin = domain.kmin;
  Index_type kmax = domain.kmax;

  Index_type jp = domain.jp;
  Index_type kp = domain.kp;

  Index_type j_stride = (imax - imin);
  Index_type k_stride = j_stride * (jmax - jmin);

  for (Index_type k = kmin; k < kmax; k++) {
     for (Index_type j = jmin; j < jmax; j++) {
        for (Index_type i = imin; i < imax; i++) {
           Index_type iz = i + j*jp + k*kp ;

           Index_type il = (i-imin) + (j-jmin)*j_stride + (k-kmin)*k_stride ;
           real_zones[il] = iz;
        }
     }
  }
}

//
// Set mesh positions for 2d mesh.
//
void setMeshPositions_2d(Real_ptr x, Real_type dx,
                         Real_ptr y, Real_type dy,
                         const ADomain& domain)
{
  if (domain.ndims != 2) {
    getCout() << "\n******* ERROR!!! domain is not 2d *******" << std::endl;
    return;
  }

  Index_type imin = domain.imin;
  Index_type imax = domain.imax;
  Index_type jmin = domain.jmin;
  Index_type jmax = domain.jmax;

  Index_type jp = domain.jp;

  Index_type npnl = domain.NPNL;
  Index_type npnr = domain.NPNR;

  for (Index_type j = jmin - npnl; j < jmax+1 + npnr; j++) {
     for (Index_type i = imin - npnl; i < imax+1 + npnr; i++) {
        Index_type in = i + j*jp ;

        x[in] = i*dx;

        y[in] = j*dy;

     }
  }
}


//
// Set mesh positions for 2d mesh.
//
void setMeshPositions_3d(Real_ptr x, Real_type dx,
                         Real_ptr y, Real_type dy,
                         Real_ptr z, Real_type dz,
                         const ADomain& domain)
{
  if (domain.ndims != 3) {
    getCout() << "\n******* ERROR!!! domain is not 3d *******" << std::endl;
    return;
  }

  Index_type imin = domain.imin;
  Index_type imax = domain.imax;
  Index_type jmin = domain.jmin;
  Index_type jmax = domain.jmax;
  Index_type kmin = domain.kmin;
  Index_type kmax = domain.kmax;

  Index_type jp = domain.jp;
  Index_type kp = domain.kp;

  Index_type npnl = domain.NPNL;
  Index_type npnr = domain.NPNR;

  for (Index_type k = kmin - npnl; k < kmax+1 + npnr; k++) {
     for (Index_type j = jmin - npnl; j < jmax+1 + npnr; j++) {
        for (Index_type i = imin - npnl; i < imax+1 + npnr; i++) {
           Index_type in = i + j*jp + k*kp ;

           x[in] = i*dx;

           y[in] = j*dy;

           z[in] = k*dz;

        }
     }
  }
}

void setQ2Basis1D(Real_ptr B, Real_ptr G)
{
  const Real_type q[4] = {0.0694318442029737, 0.330009478207572,
                          0.669990521792428, 0.930568155797026};
  for (Index_type k = 0; k < 4; ++k) {
    const Real_type u = q[k];
    B[k]     = 2.0 * (u - 0.5) * (u - 1.0);
    B[k + 4] = -4.0 * u * (u - 1.0);
    B[k + 8] = 2.0 * u * (u - 0.5);
    G[k]     = 4.0 * u - 3.0;
    G[k + 4] = 4.0 - 8.0 * u;
    G[k + 8] = 4.0 * u - 1.0;
  }
}

void setQ2ElementVector(Index_type NE, Real_ptr X)
{
  for (Index_type e = 0; e < NE; ++e) {
    for (Index_type z = 0; z < 3; ++z) {
      for (Index_type y = 0; y < 3; ++y) {
        for (Index_type x = 0; x < 3; ++x) {
          const Real_type u = 0.5 * x, v = 0.5 * y, w = 0.5 * z;
          const Real_type scale = 1.0 + 0.001 * (e % 31);
          const Index_type d = x + 3 * (y + 3 * z);
          X[d + 27 * (0 + 3 * e)] = scale * (u + 0.03 * v + 0.02 * w + 0.04 * u * v);
          X[d + 27 * (1 + 3 * e)] = scale * (v - 0.02 * u + 0.01 * w + 0.03 * v * w);
          X[d + 27 * (2 + 3 * e)] = scale * (w + 0.01 * u - 0.03 * v + 0.02 * u * w);
        }
      }
    }
  }
}

namespace {

void getQ2ElementGrid(Index_type NE, Index_type shape[3])
{
  shape[0] = shape[1] = shape[2] = 1;
  auto smallest = [&]() -> Index_type& {
    Index_type m = 0;
    for (Index_type i = 1; i < 3; ++i) { if (shape[i] < shape[m]) { m = i; } }
    return shape[m];
  };
  Index_type rest = NE;
  for (Index_type factor = 2; factor <= rest / factor; ++factor) {
    while (rest % factor == 0) {
      smallest() *= factor;
      rest /= factor;
    }
  }
  if (rest > 1) { smallest() *= rest; }
}

} // end anonymous namespace

Index_type getQ2RestrictionNumDofs(Index_type NE)
{
  Index_type shape[3];
  getQ2ElementGrid(NE, shape);
  return (2 * shape[0] + 1) * (2 * shape[1] + 1) * (2 * shape[2] + 1);
}

void setQ2RestrictionTopology(Index_type NE, Int_ptr offsets, Int_ptr indices)
{
  Index_type shape[3];
  getQ2ElementGrid(NE, shape);
  const Index_type gx = 2 * shape[0] + 1, gy = 2 * shape[1] + 1;
  const Index_type ndofs = getQ2RestrictionNumDofs(NE);

  auto global = [&](Index_type e, Index_type d) {
    const Index_type ex = e % shape[0];
    const Index_type ey = (e / shape[0]) % shape[1];
    const Index_type ez = e / (shape[0] * shape[1]);
    return (2 * ex + d % 3) + gx * ((2 * ey + (d / 3) % 3) + gy * (2 * ez + d / 9));
  };

  for (Index_type i = 0; i <= ndofs; ++i) { offsets[i] = 0; }
  for (Index_type e = 0; e < NE; ++e) {
    for (Index_type d = 0; d < 27; ++d) { ++offsets[global(e, d) + 1]; }
  }
  for (Index_type i = 1; i <= ndofs; ++i) { offsets[i] += offsets[i - 1]; }

  std::vector<Int_type> next(offsets, offsets + ndofs + 1);
  for (Index_type e = 0; e < NE; ++e) {
    for (Index_type d = 0; d < 27; ++d) {
      indices[next[global(e, d)]++] = static_cast<Int_type>(27 * e + d);
    }
  }
}

} // end namespace apps
} // end namespace rajaperf
