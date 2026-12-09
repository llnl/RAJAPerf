// Copyright (c) Lawrence Livermore National Security, LLC and RAJA/Kripke contributors.
// Derived from Kripke; see KRIPKE-Kernels.md for attribution and scope.
// SPDX-License-Identifier: BSD-3-Clause
#ifndef RAJAPerf_Apps_KRIPKE_KERNELS_HPP
#define RAJAPerf_Apps_KRIPKE_KERNELS_HPP
#include "RAJA/RAJA.hpp"
#include "common/RPTypes.hpp"
namespace rajaperf { namespace apps { namespace transport {
// ZGD: direction/moment contiguous, then group, then zone. One octant.
struct SweepData {
 Index_type ni,nj,nk,nd,ng; int si=1,sj=1,sk=1;
 const Real_type *xc,*yc,*zc,*dx,*dy,*dz,*sigt,*rhs;
 Real_type *psi,*lf,*fr,*bo;
 RAJA_HOST_DEVICE void operator()(Index_type d,Index_type g,Index_type k,Index_type j,Index_type i) const {
  Real_type ax=2.0*xc[d]/dx[i],ay=2.0*yc[d]/dy[j],az=2.0*zc[d]/dz[k];
  Index_type z=i+ni*(j+nj*k),p=d+nd*(g+ng*z);
  Index_type l=d+nd*(g+ng*(j+nj*k)),f=d+nd*(g+ng*(i+ni*k)),b=d+nd*(g+ng*(i+ni*j));
  Real_type v=(rhs[p]+lf[l]*ax+fr[f]*ay+bo[b]*az)/(ax+ay+az+sigt[g+ng*z]);
  psi[p]=v;lf[l]=2.0*v-lf[l];fr[f]=2.0*v-fr[f];bo[b]=2.0*v-bo[b];
 }
};
inline auto sweepSegments(SweepData a) {
 return RAJA::make_tuple(RAJA::RangeSegment(0,a.nd),RAJA::RangeSegment(0,a.ng),
  RAJA::RangeStrideSegment(a.sk>0?0:a.nk-1,a.sk>0?a.nk:-1,a.sk),
  RAJA::RangeStrideSegment(a.sj>0?0:a.nj-1,a.sj>0?a.nj:-1,a.sj),
  RAJA::RangeStrideSegment(a.si>0?0:a.ni-1,a.si>0?a.ni:-1,a.si));
}
inline void sweepSerial(SweepData a) {
 for(Index_type g=0;g<a.ng;++g) for(Index_type d=0;d<a.nd;++d)
  for(Index_type kk=0;kk<a.nk;++kk) for(Index_type jj=0;jj<a.nj;++jj) for(Index_type ii=0;ii<a.ni;++ii)
   a(d,g,a.sk>0?kk:a.nk-1-kk,a.sj>0?jj:a.nj-1-jj,a.si>0?ii:a.ni-1-ii);
}
using SweepSeqPolicy=RAJA::KernelPolicy<RAJA::statement::For<1,RAJA::seq_exec,
 RAJA::statement::For<0,RAJA::seq_exec,RAJA::statement::For<2,RAJA::seq_exec,
 RAJA::statement::For<3,RAJA::seq_exec,RAJA::statement::For<4,RAJA::seq_exec,RAJA::statement::Lambda<0>>>>>>>;
struct ScatterData {
 Index_type nz,nm,gs,gd,global_groups,nleg;int lower_src=0,lower_dst=0;
 const Int_type *moment_legendre,*mix_start,*mix_count,*material;
 const Real_type *fraction,*sigs,*phi;Real_type *out;
 RAJA_HOST_DEVICE void operator()(Index_type m,Index_type g,Index_type gp,Index_type z) const {
  Int_type n=moment_legendre[m],begin=mix_start[z],end=begin+mix_count[z];
  Real_type sigma=0.0;
  for(Int_type mix=begin;mix<end;++mix) {
   Index_type idx=(gp+lower_src)+global_groups*((g+lower_dst)+global_groups*(n+nleg*material[mix]));
   sigma+=sigs[idx]*fraction[mix];
  }
  out[m+nm*(g+gd*z)]+=sigma*phi[m+nm*(gp+gs*z)];
 }
};
inline auto scatterSegments(ScatterData a) {
 return RAJA::make_tuple(RAJA::RangeSegment(0,a.nm),RAJA::RangeSegment(0,a.gd),RAJA::RangeSegment(0,a.gs),RAJA::RangeSegment(0,a.nz));
}
inline void scatterSerial(ScatterData a) {
 for(Index_type z=0;z<a.nz;++z) for(Index_type g=0;g<a.gd;++g) for(Index_type gp=0;gp<a.gs;++gp) for(Index_type m=0;m<a.nm;++m) a(m,g,gp,z);
}
using ScatterSeqPolicy=RAJA::KernelPolicy<RAJA::statement::For<3,RAJA::seq_exec,
 RAJA::statement::For<1,RAJA::seq_exec,RAJA::statement::For<2,RAJA::seq_exec,
 RAJA::statement::For<0,RAJA::seq_exec,RAJA::statement::Lambda<0>>>>>>;
#if defined(RAJA_ENABLE_HIP)
using SweepHipPolicy=RAJA::KernelPolicy<RAJA::statement::HipKernelAsync<
 RAJA::statement::For<0,RAJA::hip_block_x_loop,RAJA::statement::For<1,RAJA::hip_block_y_loop,
 RAJA::statement::For<3,RAJA::hip_thread_y_syncable_loop,RAJA::statement::For<4,RAJA::hip_thread_x_syncable_loop,
 RAJA::statement::Hyperplane<2,RAJA::seq_exec,RAJA::ArgList<3,4>,RAJA::statement::Lambda<0>,RAJA::statement::HipSyncThreads>>>>>>>;
using ScatterHipPolicy=RAJA::KernelPolicy<RAJA::statement::HipKernel<
 RAJA::statement::For<0,RAJA::hip_block_x_loop,RAJA::statement::For<1,RAJA::hip_block_y_loop,
 RAJA::statement::For<3,RAJA::hip_thread_x_loop,RAJA::statement::For<2,RAJA::seq_exec,RAJA::statement::Lambda<0>>>>>>>;
// Same tile order as the syncable loops; all lanes execute every barrier.
static __global__ void sweepHipBase(SweepData a) {
 Index_type d=blockIdx.x,g=blockIdx.y;
 for(Index_type jt=0;jt<a.nj;jt+=blockDim.y) for(Index_type it=0;it<a.ni;it+=blockDim.x) {
  Index_type jj=jt+threadIdx.y,ii=it+threadIdx.x;
  for(Index_type h=0;h<a.ni+a.nj+a.nk;++h) {
   Index_type kk=h-ii-jj;
   if(ii<a.ni&&jj<a.nj&&kk>=0&&kk<a.nk)
    a(d,g,a.sk>0?kk:a.nk-1-kk,a.sj>0?jj:a.nj-1-jj,a.si>0?ii:a.ni-1-ii);
   __syncthreads();
  }
 }
}
static __global__ void scatterHipBase(ScatterData a) {
 Index_type m=blockIdx.x,g=blockIdx.y;
 for(Index_type z=threadIdx.x;z<a.nz;z+=blockDim.x) for(Index_type gp=0;gp<a.gs;++gp) a(m,g,gp,z);
}
#endif
}}}
#endif
