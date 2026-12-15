//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "RESTRICTIONTRANSPOSE.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_SYCL)

#include "common/SyclDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

template <bool ADD, bool byvdim>
void RESTRICTIONTRANSPOSE::runSyclVariantImpl(VariantID vid)
{
  constexpr size_t work_group_size = default_gpu_block_size;
  setBlockSize(work_group_size);

  const Index_type run_reps = getRunReps();
  const Index_type ibegin = 0;
  const Index_type iend = m_ndofs;

  auto res{getSyclResource()};
  auto qu = res.get_queue();

  RESTRICTIONTRANSPOSE_DATA_SETUP;

  if ( vid == Base_SYCL ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
      const size_t global_size = work_group_size * RAJA_DIVIDE_CEILING_INT(iend, work_group_size);

      qu.submit([&] (sycl::handler& h) {
        h.parallel_for(sycl::nd_range<1>(global_size, work_group_size),
                       [=] (sycl::nd_item<1> item ) {

          Index_type i = item.get_global_id(0);
          if (i < iend) {
            RESTRICTIONTRANSPOSE_BODY;
          }

        });
      });
      RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

    }
    stopTimer();

  } else if ( vid == RAJA_SYCL ) {

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("RESTRICTIONTRANSPOSE_1");
      RAJA::forall< RAJA::sycl_exec<work_group_size, true /*async*/> >( res,
        RAJA::RangeSegment(ibegin, iend), [=] (Index_type i) {
        RESTRICTIONTRANSPOSE_BODY;
      });
      RP_CALI_SUBKERNEL_END("RESTRICTIONTRANSPOSE_1");

    }
    stopTimer();

  } else {
     getCout() << "\n  RESTRICTIONTRANSPOSE : Unknown Sycl variant id = " << vid << std::endl;
  }
}

void RESTRICTIONTRANSPOSE::defineSyclVariantTunings()
{
  for (VariantID vid : {Base_SYCL, RAJA_SYCL}) {
    addVariantTuning<&RESTRICTIONTRANSPOSE::runSyclVariantImpl<false, false>>(vid, "byNODES");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runSyclVariantImpl<false, true>>(vid, "byVDIM");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runSyclVariantImpl<true, false>>(vid, "add_byNODES");
    addVariantTuning<&RESTRICTIONTRANSPOSE::runSyclVariantImpl<true, true>>(vid, "add_byVDIM");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_SYCL
