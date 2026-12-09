// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// Derived from MFEM, LLNL-CODE-806117; see MFEM-Kernels-NOTICE.md.
// SPDX-License-Identifier: BSD-3-Clause
#ifndef RAJAPerf_Apps_RESTRICTIONTRANSPOSE_KERNELS_HPP
#define RAJAPerf_Apps_RESTRICTIONTRANSPOSE_KERNELS_HPP
#include "QINTERP3D-Kernels.hpp"
namespace rajaperf { namespace apps { namespace restriction {
template<bool ADD,bool byvdim> RAJA_HOST_DEVICE inline void apply(Index_type i,
 Index_type ne,Index_type ndofs,const Int_type *d_offsets,const Int_type *d_indices,
 const Real_type *x,Real_type *y) {
 constexpr int nd=27,vd=3; constexpr bool t=byvdim;
 auto d_x=qinterp::Reshape(x,nd,vd,ne);
 auto d_y=qinterp::Reshape(y,t?vd:ndofs,t?ndofs:vd);

      const int offset = d_offsets[i];
      const int next_offset = d_offsets[i + 1];
      for (int c = 0; c < vd; ++c)
      {
         Real_type dof_value = 0;
         for (int j = offset; j < next_offset; ++j)
         {
            const int idx_j = (d_indices[j] >= 0) ? d_indices[j] : -1 - d_indices[j];
            dof_value += ((d_indices[j] >= 0) ? d_x(idx_j % nd, c, idx_j / nd) :
                          -d_x(idx_j % nd, c, idx_j / nd));
         }
         if (ADD) { d_y(t?c:i,t?i:c) += dof_value; }
         else { d_y(t?c:i,t?i:c) = dof_value; }
      }
}
}}}
#endif
