// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#ifndef RAJAPerf_Apps_MFEM_KERNEL_DATA_HPP
#define RAJAPerf_Apps_MFEM_KERNEL_DATA_HPP
#include "common/RPTypes.hpp"
#include <algorithm>
#include <array>
#include <vector>
namespace rajaperf { namespace apps { namespace mfemdata {
inline void basis(Real_type *B,Real_type *G) {
 const Real_type q[4]={.0694318442029737,.330009478207572,.669990521792428,.930568155797026};
 for(int k=0;k<4;++k) {
  const Real_type u=q[k];
  B[k]=2*(u-.5)*(u-1); B[k+4]=-4*u*(u-1); B[k+8]=2*u*(u-.5);
  G[k]=4*u-3; G[k+4]=4-8*u; G[k+8]=4*u-1;
 }
}
inline void elementVector(Index_type ne,Real_type *X) {
 for(Index_type e=0;e<ne;++e) for(int z=0;z<3;++z) for(int y=0;y<3;++y) for(int x=0;x<3;++x) {
  Real_type u=.5*x,v=.5*y,w=.5*z, scale=1+.001*(e%31);
  Index_type d=x+3*(y+3*z);
  X[d+27*(0+3*e)]=scale*(u+.03*v+.02*w+.04*u*v);
  X[d+27*(1+3*e)]=scale*(v-.02*u+.01*w+.03*v*w);
  X[d+27*(2+3*e)]=scale*(w+.01*u-.03*v+.02*u*w);
 }
}
struct CSR {
 std::array<Index_type,3> shape;
 Index_type ndofs;
 std::vector<Int_type> offsets,indices;
 explicit CSR(Index_type ne) {
  shape={1,1,1}; Index_type rest=ne;
  for(Index_type factor=2;factor<=rest/factor;++factor) while(rest%factor==0) {
   *std::min_element(shape.begin(),shape.end())*=factor;rest/=factor;
  }
  if(rest>1) *std::min_element(shape.begin(),shape.end())*=rest;
  Index_type gx=2*shape[0]+1,gy=2*shape[1]+1,gz=2*shape[2]+1;
  ndofs=gx*gy*gz;
  offsets.assign(ndofs+1,0); indices.resize(27*ne);
  auto global=[&](Index_type e,int d) {
   Index_type ex=e%shape[0],ey=(e/shape[0])%shape[1],ez=e/(shape[0]*shape[1]);
   return (2*ex+d%3)+gx*((2*ey+(d/3)%3)+gy*(2*ez+d/9));
  };
  for(Index_type e=0;e<ne;++e) for(int d=0;d<27;++d) ++offsets[global(e,d)+1];
  for(Index_type i=1;i<=ndofs;++i) offsets[i]+=offsets[i-1];
  auto next=offsets;
  for(Index_type e=0;e<ne;++e) for(int d=0;d<27;++d) indices[next[global(e,d)]++]=27*e+d;
 }
};
inline void restrictionVector(Index_type ne,Real_type *X) {
 for(Index_type i=0;i<81*ne;++i) X[i]=.125*((i%29)-14)+.003*(i%7);
}
}}}
#endif
