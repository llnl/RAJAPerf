// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#include "QUPDATE3D.hpp"
#include <iostream>
namespace rajaperf { namespace apps {
void QUPDATE3D::runSeqVariant(VariantID vid) {
  const auto d=data();
  const Index_type n=getActualProblemSize(), reps=getRunReps();
  auto body=[=](Index_type i){d(i);};
  switch (vid) {
  case Base_Seq:
#if defined(RUN_RAJA_SEQ)
  case Lambda_Seq:
  case RAJA_Seq:
#endif
    startTimer();
    for (RepIndex_type rep=0;rep<reps;RP_REPCOUNTINC(rep)) {
      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
#if defined(RUN_RAJA_SEQ)
      if (vid==RAJA_Seq)
        RAJA::forall<RAJA::seq_exec>(getHostResource(),RAJA::RangeSegment(0,n),body);
      else if (vid==Lambda_Seq)
        for (Index_type i=0;i<n;++i) body(i);
      else
#endif
        for (Index_type i=0;i<n;++i) d(i);
      RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");
      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
      m_min_dt=std::numeric_limits<Real_type>::infinity();
#if defined(RUN_RAJA_SEQ)
      if (vid==RAJA_Seq) {
        RAJA::ReduceMin<RAJA::seq_reduce,Real_type> minimum(m_min_dt);
        RAJA::forall<RAJA::seq_exec>(getHostResource(),RAJA::RangeSegment(0,n),
          [=](Index_type i){minimum.min(d.dt[i]);});
        m_min_dt=minimum.get();
      } else
#endif
        for (Index_type i=0;i<n;++i) m_min_dt=fmin(m_min_dt,d.dt[i]);
      RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");
    }
    stopTimer();
    break;
  default: getCout()<<"Unknown QUPDATE3D sequential variant: "<<vid<<std::endl;
  }
}
RAJAPERF_DEFAULT_TUNING_DEFINE_BOILERPLATE(QUPDATE3D, Seq, Base_Seq, Lambda_Seq, RAJA_Seq)
}}
