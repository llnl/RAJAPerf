// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#include "QINTERP3D.hpp"
#if defined(RAJA_ENABLE_HIP)
#include "common/HipDataUtils.hpp"
namespace rajaperf { namespace apps {
struct QInterpHIPContext {
 int tx,ty,tz,sx,sy,sz;
 __device__ void sync() const {__syncthreads();}
};
struct QInterpRAJAContext {
 int tx,ty,tz,sx,sy,sz;RAJA::LaunchContext ctx;
 RAJA_HOST_DEVICE void sync(){ctx.teamSync();}
};
template<qinterp::Operation op,qinterp::QVectorLayout layout>
__launch_bounds__(64) __global__ void QInterp3D(Index_type NE,const Real_type *B,const Real_type *G,const Real_type *X,Real_type *Y) {
 __shared__ typename qinterp::ScratchType<op>::type scratch;
 QInterpHIPContext ctx{int(threadIdx.x),int(threadIdx.y),int(threadIdx.z),int(blockDim.x),int(blockDim.y),int(blockDim.z)};
 qinterp::apply<op,layout>(ctx,scratch,blockIdx.x,NE,B,G,X,Y);
}
template<qinterp::Operation op,qinterp::QVectorLayout layout>
void QINTERP3D::runHip(VariantID vid) {
 m_layout=layout;setBlockSize(64);const Index_type NE=m_NE,reps=getRunReps();
 const Real_type *B=m_B,*G=m_G,*X=m_X;Real_ptr Y=m_Y;auto res=getHipResource();
 using launch=RAJA::LaunchPolicy<RAJA::hip_launch_t<true,64>>;
 using outer=RAJA::LoopPolicy<RAJA::hip_block_x_direct>;
 using innerx=RAJA::LoopPolicy<RAJA::hip_thread_size_x_direct<4>>;
 using innery=RAJA::LoopPolicy<RAJA::hip_thread_size_y_direct<4>>;
 using innerz=RAJA::LoopPolicy<RAJA::hip_thread_size_z_direct<4>>;
 startTimer();
 for(RepIndex_type rep=0;rep<reps;RP_REPCOUNTINC(rep)) {
  RP_CALI_SUBKERNEL_BEGIN("QINTERP3D_1");
  if(vid==Base_HIP) RPlaunchHipKernel((QInterp3D<op,layout>),NE,dim3(4,4,4),0,res.get_stream(),NE,B,G,X,Y);
  else RAJA::launch<launch>(res,RAJA::LaunchParams(RAJA::Teams(NE),RAJA::Threads(4,4,4)),
   [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {
    RAJA::loop<outer>(ctx,RAJA::range(NE),[&](Index_type e){
     __shared__ typename qinterp::ScratchType<op>::type scratch;
     RAJA::loop<innerz>(ctx,RAJA::range(4),[&](Index_type tz){
      RAJA::loop<innery>(ctx,RAJA::range(4),[&](Index_type ty){
       RAJA::loop<innerx>(ctx,RAJA::range(4),[&](Index_type tx){
        QInterpRAJAContext thread{int(tx),int(ty),int(tz),4,4,4,ctx};
        qinterp::apply<op,layout>(thread,scratch,e,NE,B,G,X,Y);
       });
      });
     });
    });
   });
  RP_CALI_SUBKERNEL_END("QINTERP3D_1");
 }
 stopTimer();
}
void QINTERP3D::defineHipVariantTunings() {
 using O=qinterp::Operation;using L=qinterp::QVectorLayout;
 for(VariantID vid:{Base_HIP,RAJA_HIP}) {
  if(m_op==O::Values) {
   addVariantTuning<&QINTERP3D::runHip<O::Values,L::byNODES>>(vid,"byNODES");
   addVariantTuning<&QINTERP3D::runHip<O::Values,L::byVDIM>>(vid,"byVDIM");
  } else if(m_op==O::Derivatives) {
   addVariantTuning<&QINTERP3D::runHip<O::Derivatives,L::byNODES>>(vid,"byNODES");
   addVariantTuning<&QINTERP3D::runHip<O::Derivatives,L::byVDIM>>(vid,"byVDIM");
  } else addVariantTuning<&QINTERP3D::runHip<O::Determinants,L::byNODES>>(vid,"default");
 }
}
}}
#endif
