//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "QINTERP3D_VALUES.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_CUDA)

#include "common/CudaDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

//
// One element per block with Q1D x Q1D x Q1D threads. Thread loops use a
// compile-time stride of Q1D, as in the RAJA variant's
// cuda_thread_size_*_loop<Q1D> policies.
//
template < size_t block_size, bool byvdim >
  __launch_bounds__(block_size)
__global__ void QInterp3DValues(const Real_ptr B, const Real_ptr X, Real_ptr Y,
                                Index_type NE)
{
  const Index_type e = blockIdx.x;

  QINTERP3D_VALUES_0_GPU

  if (threadIdx.z == 0) {
    GPU_FOREACH_THREAD_INC(d, y, qiv::D1D, qiv::Q1D) {
      GPU_FOREACH_THREAD_INC(q, x, qiv::Q1D, qiv::Q1D) {
        QINTERP3D_VALUES_1
      }
    }
  }
  __syncthreads();
  for (Index_type c = 0; c < qiv::VDIM; ++c) {
    GPU_FOREACH_THREAD_INC(dz, z, qiv::D1D, qiv::Q1D) {
      GPU_FOREACH_THREAD_INC(dy, y, qiv::D1D, qiv::Q1D) {
        GPU_FOREACH_THREAD_INC(dx, x, qiv::D1D, qiv::Q1D) {
          QINTERP3D_VALUES_2
        }
      }
    }
    __syncthreads();
    GPU_FOREACH_THREAD_INC(dz, z, qiv::D1D, qiv::Q1D) {
      GPU_FOREACH_THREAD_INC(dy, y, qiv::D1D, qiv::Q1D) {
        GPU_FOREACH_THREAD_INC(qx, x, qiv::Q1D, qiv::Q1D) {
          QINTERP3D_VALUES_3
        }
      }
    }
    __syncthreads();
    GPU_FOREACH_THREAD_INC(dz, z, qiv::D1D, qiv::Q1D) {
      GPU_FOREACH_THREAD_INC(qy, y, qiv::Q1D, qiv::Q1D) {
        GPU_FOREACH_THREAD_INC(qx, x, qiv::Q1D, qiv::Q1D) {
          QINTERP3D_VALUES_4
        }
      }
    }
    __syncthreads();
    GPU_FOREACH_THREAD_INC(qz, z, qiv::Q1D, qiv::Q1D) {
      GPU_FOREACH_THREAD_INC(qy, y, qiv::Q1D, qiv::Q1D) {
        GPU_FOREACH_THREAD_INC(qx, x, qiv::Q1D, qiv::Q1D) {
          QINTERP3D_VALUES_5
        }
      }
    }
    __syncthreads();
    GPU_FOREACH_THREAD_INC(qz, z, qiv::Q1D, qiv::Q1D) {
      GPU_FOREACH_THREAD_INC(qy, y, qiv::Q1D, qiv::Q1D) {
        GPU_FOREACH_THREAD_INC(qx, x, qiv::Q1D, qiv::Q1D) {
          QINTERP3D_VALUES_6
        }
      }
    }
    __syncthreads();
  }
}

template < size_t block_size, bool byvdim >
void QINTERP3D_VALUES::runCudaVariantImpl(VariantID vid)
{
  setBlockSize(block_size);

  const Index_type run_reps = getRunReps();

  auto res{getCudaResource()};

  QINTERP3D_VALUES_DATA_SETUP;

  switch (vid) {

  case Base_CUDA: {

    dim3 nthreads_per_block(qiv::Q1D, qiv::Q1D, qiv::Q1D);
    constexpr size_t shmem = 0;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QINTERP3D_VALUES_1");
      RPlaunchCudaKernel( (QInterp3DValues<block_size, byvdim>),
                         NE, nthreads_per_block,
                         shmem, res.get_stream(),
                         B, X, Y, NE );
      RP_CALI_SUBKERNEL_END("QINTERP3D_VALUES_1");

    }
    stopTimer();

    break;
  }

  case RAJA_CUDA: {

    constexpr bool async = true;

    using launch_policy = RAJA::LaunchPolicy<RAJA::cuda_launch_t<async, block_size>>;
    using outer_x = RAJA::LoopPolicy<RAJA::cuda_block_x_direct>;
    using inner_x = RAJA::LoopPolicy<RAJA::cuda_thread_size_x_loop<qiv::Q1D>>;
    using inner_y = RAJA::LoopPolicy<RAJA::cuda_thread_size_y_loop<qiv::Q1D>>;
    using inner_z = RAJA::LoopPolicy<RAJA::cuda_thread_size_z_loop<qiv::Q1D>>;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("QINTERP3D_VALUES_1");
      //clang-format off
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(RAJA::Teams(NE),
                           RAJA::Threads(qiv::Q1D, qiv::Q1D, qiv::Q1D)),
        [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {
          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {

              QINTERP3D_VALUES_0_GPU

              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, 1),
                [&](Index_type) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qiv::D1D),
                    [&](Index_type d) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qiv::Q1D),
                        [&](Index_type q) {
                          QINTERP3D_VALUES_1
                        });
                    });
                });
              ctx.teamSync();
              for (Index_type c = 0; c < qiv::VDIM; ++c) {
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qiv::D1D),
                  [&](Index_type dz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qiv::D1D),
                      [&](Index_type dy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qiv::D1D),
                          [&](Index_type dx) {
                            QINTERP3D_VALUES_2
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qiv::D1D),
                  [&](Index_type dz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qiv::D1D),
                      [&](Index_type dy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qiv::Q1D),
                          [&](Index_type qx) {
                            QINTERP3D_VALUES_3
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qiv::D1D),
                  [&](Index_type dz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qiv::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qiv::Q1D),
                          [&](Index_type qx) {
                            QINTERP3D_VALUES_4
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qiv::Q1D),
                  [&](Index_type qz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qiv::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qiv::Q1D),
                          [&](Index_type qx) {
                            QINTERP3D_VALUES_5
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, qiv::Q1D),
                  [&](Index_type qz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, qiv::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, qiv::Q1D),
                          [&](Index_type qx) {
                            QINTERP3D_VALUES_6
                          });
                      });
                  });
                ctx.teamSync();
              }

            }  // lambda (e)
          );  // RAJA::loop<outer_x>
        }  // outer lambda (ctx)
      );  // RAJA::launch
      //clang-format on
      RP_CALI_SUBKERNEL_END("QINTERP3D_VALUES_1");

    }
    stopTimer();

    break;
  }

  default: {
    getCout() << "\n QINTERP3D_VALUES : Unknown Cuda variant id = " << vid << std::endl;
    break;
  }
  }
}

void QINTERP3D_VALUES::defineCudaVariantTunings()
{
  for (VariantID vid : {Base_CUDA, RAJA_CUDA}) {
    addVariantTuning<&QINTERP3D_VALUES::runCudaVariantImpl<default_gpu_block_size, false>>(vid, "byNODES");
    addVariantTuning<&QINTERP3D_VALUES::runCudaVariantImpl<default_gpu_block_size, true>>(vid, "byVDIM");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif // RAJA_ENABLE_CUDA
