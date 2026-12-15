//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#include "SCATTERING.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_SYCL)

#include "common/SyclDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

void SCATTERING::runSyclVariant(VariantID vid)
{
  constexpr size_t work_group_size = default_gpu_block_size;
  setBlockSize(work_group_size);

  const Index_type run_reps = getRunReps();

  auto res{getSyclResource()};
  auto qu = res.get_queue();

  SCATTERING_DATA_SETUP;

  if ( vid == Base_SYCL ) {

    // One work-group per (moment, destination group); work-items stride
    // over zones and loop sequentially over source groups.
    const ::sycl::range<3> global_size(num_m, num_gd, work_group_size);
    const ::sycl::range<3> wg_size(1, 1, work_group_size);

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
      qu.submit([&] (::sycl::handler& h) {
        h.parallel_for(::sycl::nd_range<3>(global_size, wg_size),
                       [=] (::sycl::nd_item<3> item) {
          const Index_type m = item.get_group(0);
          const Index_type g = item.get_group(1);
          for (Index_type z = item.get_local_id(2); z < num_z;
               z += work_group_size) {
            for (Index_type gp = 0; gp < num_gs; ++gp) {
              SCATTERING_BODY;
            }
          }
        });
      });
      RP_CALI_SUBKERNEL_END("SCATTERING_1");

    }
    stopTimer();

  } else if ( vid == RAJA_SYCL ) {

    auto segs = RAJA::make_tuple(RAJA::RangeSegment(0, num_m),
                                 RAJA::RangeSegment(0, num_gd),
                                 RAJA::RangeSegment(0, num_gs),
                                 RAJA::RangeSegment(0, num_z));

    using EXEC_POL =
      RAJA::KernelPolicy<
        RAJA::statement::SyclKernelAsync<
          RAJA::statement::For<0, RAJA::sycl_group_0_direct,        // m
            RAJA::statement::For<1, RAJA::sycl_group_1_direct,      // g
              RAJA::statement::For<3, RAJA::sycl_local_2_loop,      // z
                RAJA::statement::For<2, RAJA::seq_exec,            // gp
                  RAJA::statement::Lambda<0>
                >
              >
            >
          >
        >
      >;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("SCATTERING_1");
      RAJA::kernel_resource<EXEC_POL>(segs, res,
        [=] (Index_type m, Index_type g, Index_type gp, Index_type z) {
        SCATTERING_BODY;
      });
      RP_CALI_SUBKERNEL_END("SCATTERING_1");

    }
    stopTimer();

  } else {
     getCout() << "\n  SCATTERING : Unknown Sycl variant id = " << vid << std::endl;
  }
}

void SCATTERING::defineSyclVariantTunings()
{
  for (VariantID vid : {Base_SYCL, RAJA_SYCL}) {
    addVariantTuning<&SCATTERING::runSyclVariant>(vid, "ZGD");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif  // RAJA_ENABLE_SYCL
