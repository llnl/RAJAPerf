//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "QUPDATE3D.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_SYCL)

#include "common/SyclDataUtils.hpp"

#include <iostream>
#include <limits>

namespace rajaperf {
namespace apps {

void QUPDATE3D::runSyclVariant(VariantID vid)
{
  constexpr size_t work_group_size = default_gpu_block_size;
  setBlockSize(work_group_size);

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = getActualProblemSize();

  auto res{getSyclResource()};
  auto qu = res.get_queue();

  QUPDATE3D_DATA_SETUP;

  using sycl::fmin;

  const size_t global_size = work_group_size * RAJA_DIVIDE_CEILING_INT(iend, work_group_size);
  const Real_type min_dt_init = std::numeric_limits<Real_type>::infinity();

  if ( vid == Base_SYCL ) {

    Real_ptr dev_min_dt;
    allocAndInitSyclDeviceData(dev_min_dt, &min_dt_init, 1, qu);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
      qu.submit([&] (sycl::handler& h) {
        h.parallel_for(sycl::nd_range<1>(global_size, work_group_size),
                       [=] (sycl::nd_item<1> item) {

          Index_type i = item.get_global_id(0);
          if (i < iend) {
            QUPDATE3D_BODY;
          }

        });
      });
      RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
      initSyclDeviceData(dev_min_dt, &min_dt_init, 1, qu);

      qu.submit([&] (sycl::handler& h) {

        auto min_reduction = sycl::reduction(dev_min_dt, sycl::minimum<>());

        h.parallel_for(sycl::nd_range<1>(global_size, work_group_size),
                       min_reduction,
                       [=] (sycl::nd_item<1> item, auto& min_dt) {

          Index_type i = item.get_global_id(0);
          if (i < iend) {
            min_dt.combine(dt[i]);
          }

        });
      });

      Real_type lmin_dt;
      Real_ptr plmin_dt = &lmin_dt;
      getSyclDeviceData(plmin_dt, dev_min_dt, 1, qu);
      m_min_dt = lmin_dt;
      RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");

    }
    stopTimer();

    deallocSyclDeviceData(dev_min_dt, qu);

  } else if ( vid == RAJA_SYCL ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_Physics");
      RAJA::forall< RAJA::sycl_exec<work_group_size, true /*async*/> >( res,
        RAJA::RangeSegment(ibegin, iend), [=] (Index_type i) {
        QUPDATE3D_BODY;
      });
      RP_CALI_SUBKERNEL_END("QUPDATE3D_Physics");

      RP_CALI_SUBKERNEL_BEGIN("QUPDATE3D_MinDt");
      Real_type tmin_dt = min_dt_init;

      RAJA::forall< RAJA::sycl_exec<work_group_size, false /*async*/> >( res,
        RAJA::RangeSegment(ibegin, iend),
        RAJA::expt::Reduce<RAJA::operators::minimum>(&tmin_dt),
        [=] (Index_type i,
          RAJA::expt::ValOp<Real_type, RAJA::operators::minimum>& min_dt) {
          QUPDATE3D_MINDT_BODY_RAJA;
        }
      );

      m_min_dt = static_cast<Real_type>(tmin_dt);
      RP_CALI_SUBKERNEL_END("QUPDATE3D_MinDt");

    }
    stopTimer();

  } else {
     getCout() << "\n  QUPDATE3D : Unknown Sycl variant id = " << vid << std::endl;
  }
}

RAJAPERF_DEFAULT_TUNING_DEFINE_BOILERPLATE(QUPDATE3D, Sycl, Base_SYCL, RAJA_SYCL)

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_SYCL
