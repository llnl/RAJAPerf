//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//


#include "FORCE3DPA.hpp"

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
template < size_t block_size >
  __launch_bounds__(block_size)
__global__ void Force3DPA(const Real_ptr B, const Real_ptr Bt, const Real_ptr Gt,
                          const Real_ptr S, const Real_ptr X, Real_ptr Y,
                          Index_type NE)
{
  const Index_type e = blockIdx.x;

  FORCE3DPA_0_GPU

  if (threadIdx.z == 0) {
    GPU_FOREACH_THREAD_INC(q, x, fpa::Q1D, fpa::Q1D) {
      GPU_FOREACH_THREAD_INC(l, y, fpa::Q1D, fpa::Q1D) {
        FORCE3DPA_1
      }
    }
  }
  __syncthreads();
  GPU_FOREACH_THREAD_INC(lx, x, fpa::L1D, fpa::Q1D) {
    GPU_FOREACH_THREAD_INC(ly, y, fpa::L1D, fpa::Q1D) {
      GPU_FOREACH_THREAD_INC(lz, z, fpa::L1D, fpa::Q1D) {
        FORCE3DPA_2
      }
    }
  }
  __syncthreads();
  GPU_FOREACH_THREAD_INC(lz, z, fpa::L1D, fpa::Q1D) {
    GPU_FOREACH_THREAD_INC(ly, y, fpa::L1D, fpa::Q1D) {
      GPU_FOREACH_THREAD_INC(qx, x, fpa::Q1D, fpa::Q1D) {
        FORCE3DPA_3
      }
    }
  }
  __syncthreads();
  GPU_FOREACH_THREAD_INC(lz, z, fpa::L1D, fpa::Q1D) {
    GPU_FOREACH_THREAD_INC(qy, y, fpa::Q1D, fpa::Q1D) {
      GPU_FOREACH_THREAD_INC(qx, x, fpa::Q1D, fpa::Q1D) {
        FORCE3DPA_4
      }
    }
  }
  __syncthreads();
  GPU_FOREACH_THREAD_INC(qz, z, fpa::Q1D, fpa::Q1D) {
    GPU_FOREACH_THREAD_INC(qy, y, fpa::Q1D, fpa::Q1D) {
      GPU_FOREACH_THREAD_INC(qx, x, fpa::Q1D, fpa::Q1D) {
        FORCE3DPA_5
      }
    }
  }
  __syncthreads();
  for (Index_type c = 0; c < 3; ++c) {
    GPU_FOREACH_THREAD_INC(qz, z, fpa::Q1D, fpa::Q1D) {
      GPU_FOREACH_THREAD_INC(qy, y, fpa::Q1D, fpa::Q1D) {
        GPU_FOREACH_THREAD_INC(qx, x, fpa::Q1D, fpa::Q1D) {
          FORCE3DPA_6
        }
      }
    }
    __syncthreads();
    GPU_FOREACH_THREAD_INC(qz, z, fpa::Q1D, fpa::Q1D) {
      GPU_FOREACH_THREAD_INC(qy, y, fpa::Q1D, fpa::Q1D) {
        GPU_FOREACH_THREAD_INC(hx, x, fpa::D1D, fpa::Q1D) {
          FORCE3DPA_7
        }
      }
    }
    __syncthreads();
    GPU_FOREACH_THREAD_INC(qz, z, fpa::Q1D, fpa::Q1D) {
      GPU_FOREACH_THREAD_INC(hy, y, fpa::D1D, fpa::Q1D) {
        GPU_FOREACH_THREAD_INC(hx, x, fpa::D1D, fpa::Q1D) {
          FORCE3DPA_8
        }
      }
    }
    __syncthreads();
    GPU_FOREACH_THREAD_INC(hz, z, fpa::D1D, fpa::Q1D) {
      GPU_FOREACH_THREAD_INC(hy, y, fpa::D1D, fpa::Q1D) {
        GPU_FOREACH_THREAD_INC(hx, x, fpa::D1D, fpa::Q1D) {
          FORCE3DPA_9
        }
      }
    }
    __syncthreads();
  }
  FORCE3DPA_EPS2
  for (Index_type c = 0; c < 3; ++c) {
    GPU_FOREACH_THREAD_INC(hz, z, fpa::D1D, fpa::Q1D) {
      GPU_FOREACH_THREAD_INC(hy, y, fpa::D1D, fpa::Q1D) {
        GPU_FOREACH_THREAD_INC(hx, x, fpa::D1D, fpa::Q1D) {
          FORCE3DPA_10
        }
      }
    }
    __syncthreads();
  }
}

template < size_t block_size >
void FORCE3DPA::runCudaVariantImpl(VariantID vid)
{
  setBlockSize(block_size);

  const Index_type run_reps = getRunReps();

  auto res{getCudaResource()};

  FORCE3DPA_DATA_SETUP;

  switch (vid) {

  case Base_CUDA: {

    dim3 nthreads_per_block(fpa::Q1D, fpa::Q1D, fpa::Q1D);
    constexpr size_t shmem = 0;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_1");
      RPlaunchCudaKernel( (Force3DPA<block_size>),
                         NE, nthreads_per_block,
                         shmem, res.get_stream(),
                         B, Bt, Gt, S, X, Y, NE );
      RP_CALI_SUBKERNEL_END("FORCE3DPA_1");

    }
    stopTimer();

    break;
  }

  case RAJA_CUDA: {

    constexpr bool async = true;

    using launch_policy = RAJA::LaunchPolicy<RAJA::cuda_launch_t<async, block_size>>;
    using outer_x = RAJA::LoopPolicy<RAJA::cuda_block_x_direct>;
    using inner_x = RAJA::LoopPolicy<RAJA::cuda_thread_size_x_loop<fpa::Q1D>>;
    using inner_y = RAJA::LoopPolicy<RAJA::cuda_thread_size_y_loop<fpa::Q1D>>;
    using inner_z = RAJA::LoopPolicy<RAJA::cuda_thread_size_z_loop<fpa::Q1D>>;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("FORCE3DPA_1");
      //clang-format off
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(RAJA::Teams(NE),
                           RAJA::Threads(fpa::Q1D, fpa::Q1D, fpa::Q1D)),
        [=] RAJA_HOST_DEVICE(RAJA::LaunchContext ctx) {
          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {

              FORCE3DPA_0_GPU

              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, 1),
                [&](Index_type) {
                  RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                    [&](Index_type q) {
                      RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                        [&](Index_type l) {
                          FORCE3DPA_1
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                [&](Index_type lx) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                    [&](Index_type ly) {
                      RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                        [&](Index_type lz) {
                          FORCE3DPA_2
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                [&](Index_type lz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                    [&](Index_type ly) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                        [&](Index_type qx) {
                          FORCE3DPA_3
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::L1D),
                [&](Index_type lz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                    [&](Index_type qy) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                        [&](Index_type qx) {
                          FORCE3DPA_4
                        });
                    });
                });
              ctx.teamSync();
              RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                [&](Index_type qz) {
                  RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                    [&](Index_type qy) {
                      RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                        [&](Index_type qx) {
                          FORCE3DPA_5
                        });
                    });
                });
              ctx.teamSync();
              for (Index_type c = 0; c < 3; ++c) {
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                  [&](Index_type qz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                          [&](Index_type qx) {
                            FORCE3DPA_6
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                  [&](Index_type qz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                          [&](Index_type hx) {
                            FORCE3DPA_7
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::Q1D),
                  [&](Index_type qz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                      [&](Index_type hy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                          [&](Index_type hx) {
                            FORCE3DPA_8
                          });
                      });
                  });
                ctx.teamSync();
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                  [&](Index_type hz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                      [&](Index_type hy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                          [&](Index_type hx) {
                            FORCE3DPA_9
                          });
                      });
                  });
                ctx.teamSync();
              }
              FORCE3DPA_EPS2
              for (Index_type c = 0; c < 3; ++c) {
                RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                  [&](Index_type hz) {
                    RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                      [&](Index_type hy) {
                        RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, fpa::D1D),
                          [&](Index_type hx) {
                            FORCE3DPA_10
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
      RP_CALI_SUBKERNEL_END("FORCE3DPA_1");

    }
    stopTimer();

    break;
  }

  default: {
    getCout() << "\n FORCE3DPA : Unknown Cuda variant id = " << vid << std::endl;
    break;
  }
  }
}

void FORCE3DPA::defineCudaVariantTunings()
{
  for (VariantID vid : {Base_CUDA, RAJA_CUDA}) {
    addVariantTuning<&FORCE3DPA::runCudaVariantImpl<default_gpu_block_size>>(vid, "default");
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif // RAJA_ENABLE_CUDA
