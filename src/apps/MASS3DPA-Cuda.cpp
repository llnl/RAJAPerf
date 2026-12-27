//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other 
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

// Uncomment to add compiler directives loop unrolling
//#define USE_RAJAPERF_UNROLL

#include "MASS3DPA.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_CUDA)

#include "common/CudaDataUtils.hpp"

#include <iostream>


namespace rajaperf {
namespace apps {

#define MASS3DPA_GPU_KERNEL_BODY(LOOP)                                         \
  constexpr Index_type MD1 = mpa::D1D;                                         \
  constexpr Index_type MQ1 = mpa::Q1D;                                         \
  static_assert(block_size % (MQ1 * MQ1) == 0u,                                \
                "MASS3DPA block_size must be divisible by Q1D*Q1D");           \
  constexpr Index_type TBATCH =                                                \
      static_cast<Index_type>(block_size / (MQ1 * MQ1));                       \
                                                                               \
  const Index_type zbatch = threadIdx.z;                                       \
  const Index_type e = blockIdx.x * blockDim.z + zbatch;                       \
  const bool valid_e = e < NE;                                                 \
                                                                               \
  MASS3DPA_GPU_SMEM_DECL(TBATCH)                                               \
  MASS3DPA_GPU_SMEM_SLICE(zbatch)                                              \
                                                                               \
  if (valid_e) {                                                               \
    LOOP(dy, y, MD1, MQ1) {                                                    \
      LOOP(dx, x, MD1, MQ1){                                                   \
        MASS3DPA_1                                                             \
      }                                                                        \
      LOOP(dx, x, MQ1, MQ1) {                                                  \
        MASS3DPA_2                                                             \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  if (threadIdx.z == 0) {                                                      \
    LOOP(dy, y, MD1, MQ1) {                                                    \
      LOOP(dx, x, MQ1, MQ1) {                                                  \
        MASS3DPA_2                                                             \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  __syncthreads();                                                             \
  if (valid_e) {                                                               \
    LOOP(dy, y, MD1, MQ1) {                                                    \
      LOOP(qx, x, MQ1, MQ1) {                                                  \
        MASS3DPA_3                                                             \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  __syncthreads();                                                             \
  if (valid_e) {                                                               \
    LOOP(qy, y, MQ1, MQ1) {                                                    \
      LOOP(qx, x, MQ1, MQ1) {                                                  \
        MASS3DPA_4                                                             \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  __syncthreads();                                                             \
  if (valid_e) {                                                               \
    LOOP(qy, y, MQ1, MQ1) {                                                    \
      LOOP(qx, x, MQ1, MQ1) {                                                  \
        MASS3DPA_5                                                             \
      }                                                                        \
    }                                                                          \
  }                                                                            \
                                                                               \
  __syncthreads();                                                             \
  if (threadIdx.z == 0) {                                                      \
    LOOP(d, y, MD1, MQ1) {                                                     \
      LOOP(q, x, MQ1, MQ1) {                                                   \
        MASS3DPA_6                                                             \
      }                                                                        \
    }                                                                          \
  }                                                                            \
                                                                               \
  __syncthreads();                                                             \
  if (valid_e) {                                                               \
    LOOP(qy, y, MQ1, MQ1) {                                                    \
      LOOP(dx, x, MD1, MQ1) {                                                  \
        MASS3DPA_7                                                             \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  __syncthreads();                                                             \
                                                                               \
  if (valid_e) {                                                               \
    LOOP(dy, y, MD1, MQ1) {                                                    \
      LOOP(dx, x, MD1, MQ1) {                                                  \
        MASS3DPA_8                                                             \
      }                                                                        \
    }                                                                          \
  }                                                                            \
                                                                               \
  __syncthreads();                                                             \
  if (valid_e) {                                                               \
    LOOP(dy, y, MD1, MQ1) {                                                    \
      LOOP(dx, x, MD1, MQ1) {                                                  \
        MASS3DPA_9                                                             \
      }                                                                        \
    }                                                                          \
  }                                                                            \

template < size_t block_size >
  __launch_bounds__(block_size)
__global__ void Mass3DPARuntimeStride(const Real_ptr B, const Real_ptr Bt,
                         const Real_ptr D, const Real_ptr X, Real_ptr Y,
                         Index_type NE) {
  MASS3DPA_GPU_KERNEL_BODY(GPU_THREAD_LOOP_RUNTIME)
}

template < size_t block_size >
  __launch_bounds__(block_size)
__global__ void Mass3DPACompileTimeStride(const Real_ptr B, const Real_ptr Bt,
                         const Real_ptr D, const Real_ptr X, Real_ptr Y,
                         Index_type NE) {
  MASS3DPA_GPU_KERNEL_BODY(GPU_THREAD_LOOP_COMPILE_TIME)
}

template < size_t block_size >
  __launch_bounds__(block_size)
__global__ void Mass3DPADirect(const Real_ptr B, const Real_ptr Bt,
                         const Real_ptr D, const Real_ptr X, Real_ptr Y,
                         Index_type NE) {
  MASS3DPA_GPU_KERNEL_BODY(GPU_THREAD_LOOP_DIRECT)
}


template < size_t block_size, size_t tune_idx >
void MASS3DPA::runCudaVariantImpl(VariantID vid) {
  constexpr Index_type MD1 = mpa::D1D;
  constexpr Index_type MQ1 = mpa::Q1D;
  static_assert(block_size % (MQ1 * MQ1) == 0u,
                "MASS3DPA block_size must be divisible by Q1D*Q1D");
  constexpr Index_type TBATCH =
      static_cast<Index_type>(block_size / (MQ1 * MQ1));
  setBlockSize(block_size);

  const Index_type run_reps = getRunReps();

  auto res{getCudaResource()};

  MASS3DPA_DATA_SETUP;
  const Index_type num_elem_blocks =
      RAJA_DIVIDE_CEILING_INT(NE, static_cast<Index_type>(TBATCH));

  switch (vid) {

  case Base_CUDA: {

    // Base_CUDA defines tunings 0-2 only; 3 (cached_block_stride_loop) is RAJA-only
    if constexpr (tune_idx <= 2) {

      auto base_kernel = [] {
        if constexpr (tune_idx == 0) { return Mass3DPARuntimeStride<block_size>; }
        else if constexpr (tune_idx == 1) { return Mass3DPACompileTimeStride<block_size>; }
        else { return Mass3DPADirect<block_size>; }
      }();

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("MASS3DPA_1");
        dim3 nthreads_per_block(MQ1, MQ1, TBATCH);
        constexpr size_t shmem = 0;

        RPlaunchCudaKernel( (base_kernel),
                           num_elem_blocks, nthreads_per_block,
                           shmem, res.get_stream(),
                           B, Bt, D, X, Y, NE );
        RP_CALI_SUBKERNEL_END("MASS3DPA_1");

      }
      stopTimer();


    }

    break;
  }

  case RAJA_CUDA: {

    constexpr bool async = true;

    using launch_policy = RAJA::LaunchPolicy<RAJA::cuda_launch_t<async, block_size>>;

    using outer_x = RAJA::LoopPolicy<RAJA::cuda_block_x_direct>;

    // tune_idx: 0 runtime_block_stride_loop, 1 compile_time_block_stride_loop,
    //           2 direct, 3 cached_block_stride_loop
    using inner_x = RAJA::LoopPolicy<
        camp::at_v<camp::list<RAJA::cuda_thread_x_loop,
                              RAJA::cuda_thread_size_x_loop<MQ1>,
                              RAJA::cuda_thread_size_x_direct<MQ1>,
                              RAJA::cuda_thread_x_loop>, tune_idx>>;
    using inner_y = RAJA::LoopPolicy<
        camp::at_v<camp::list<RAJA::cuda_thread_y_loop,
                              RAJA::cuda_thread_size_y_loop<MQ1>,
                              RAJA::cuda_thread_size_y_direct<MQ1>,
                              RAJA::cuda_thread_y_loop>, tune_idx>>;
    using inner_z = RAJA::LoopPolicy<RAJA::cuda_thread_size_z_direct<TBATCH>>;

    // threadIdx, blockDim, blockIdx, gridDim cached (blockDim only)
    using launch_context = std::conditional_t<(tune_idx == 3),
        RAJA::LaunchContextT<RAJA::CudaLaunchContextIndicesAndDimsPolicy<
            RAJA::CudaIndicesAndDims<false, false, true, false>>>,
        RAJA::LaunchContext>;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("MASS3DPA_1");
      //clang-format off
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(RAJA::Teams(num_elem_blocks),
                         RAJA::Threads(MQ1, MQ1, TBATCH)),
        [=] RAJA_HOST_DEVICE(launch_context ctx) {
          RAJA::loop<outer_x>(ctx, RAJA::range(num_elem_blocks),
            [&](Index_type elem_block) {

              MASS3DPA_GPU_SMEM_DECL(TBATCH)

              RAJA::loop<inner_z>(ctx, RAJA::range(TBATCH),
                [&](Index_type zbatch) {
                  const Index_type e = elem_block * TBATCH + zbatch;
                  const bool valid_e = e < NE;
                  if (valid_e) {
                    MASS3DPA_GPU_SMEM_SLICE(zbatch)

                    RAJA::loop<inner_y>(ctx, RAJA::range(MD1),
                      [&](Index_type dy) {
                        RAJA::loop<inner_x>(ctx, RAJA::range(MD1),
                          [&](Index_type dx) {
                            MASS3DPA_1
                          }
                        );  // RAJA::loop<inner_x>

                        RAJA::loop<inner_x>(ctx, RAJA::range(MQ1),
                          [&](Index_type dx) {
                            MASS3DPA_2
                          }
                        );  // RAJA::loop<inner_x>
                      } // lambda (dy)
                    );  // RAJA::loop<inner_y>
                  }
                }
              );  // RAJA::loop<inner_z>

              RAJA::mask<inner_z>(ctx,
                [&] {
                  RAJA::loop<inner_y>(ctx, RAJA::range(MD1),
                    [&](Index_type dy) {
                      RAJA::loop<inner_x>(ctx, RAJA::range(MQ1),
                        [&](Index_type dx) {
                          MASS3DPA_2
                        }
                      );  // RAJA::loop<inner_x>
                    }
                  );  // RAJA::loop<inner_y>
                }
              );  // RAJA::mask<inner_z>

              ctx.teamSync();

              RAJA::loop<inner_z>(ctx, RAJA::range(TBATCH),
                [&](Index_type zbatch) {
                  const Index_type e = elem_block * TBATCH + zbatch;
                  const bool valid_e = e < NE;
                  if (valid_e) {
                    MASS3DPA_GPU_SMEM_SLICE(zbatch)

                    RAJA::loop<inner_y>(ctx, RAJA::range(MD1),
                      [&](Index_type dy) {
                        RAJA::loop<inner_x>(ctx, RAJA::range(MQ1),
                          [&](Index_type qx) {
                            MASS3DPA_3
                          }
                        );  // RAJA::loop<inner_x>
                      }
                    );  // RAJA::loop<inner_y>
                  }
                }
              );  // RAJA::loop<inner_z>

              ctx.teamSync();

              RAJA::loop<inner_z>(ctx, RAJA::range(TBATCH),
                [&](Index_type zbatch) {
                  const Index_type e = elem_block * TBATCH + zbatch;
                  const bool valid_e = e < NE;
                  if (valid_e) {
                    MASS3DPA_GPU_SMEM_SLICE(zbatch)

                    RAJA::loop<inner_y>(ctx, RAJA::range(MQ1),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::range(MQ1),
                          [&](Index_type qx) {
                            MASS3DPA_4
                          }
                        );  // RAJA::loop<inner_x>
                      }
                    );  // RAJA::loop<inner_y>
                  }
                }
              );  // RAJA::loop<inner_z>

              ctx.teamSync();

              RAJA::loop<inner_z>(ctx, RAJA::range(TBATCH),
                [&](Index_type zbatch) {
                  const Index_type e = elem_block * TBATCH + zbatch;
                  const bool valid_e = e < NE;
                  if (valid_e) {
                    MASS3DPA_GPU_SMEM_SLICE(zbatch)

                    RAJA::loop<inner_y>(ctx, RAJA::range(MQ1),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::range(MQ1),
                          [&](Index_type qx) {
                            MASS3DPA_5
                          }
                        );  // RAJA::loop<inner_x>
                      }
                    );  // RAJA::loop<inner_y>
                  }
                }
              );  // RAJA::loop<inner_z>

              ctx.teamSync();

              RAJA::mask<inner_z>(ctx,
                [&] {
                  RAJA::loop<inner_y>(ctx, RAJA::range(MD1),
                    [&](Index_type d) {
                      RAJA::loop<inner_x>(ctx, RAJA::range(MQ1),
                        [&](Index_type q) {
                          MASS3DPA_6
                        }
                      );  // RAJA::loop<inner_x>
                    }
                  );  // RAJA::loop<inner_y>
                }
              );  // RAJA::mask<inner_z>

              ctx.teamSync();

              RAJA::loop<inner_z>(ctx, RAJA::range(TBATCH),
                [&](Index_type zbatch) {
                  const Index_type e = elem_block * TBATCH + zbatch;
                  const bool valid_e = e < NE;
                  if (valid_e) {
                    MASS3DPA_GPU_SMEM_SLICE(zbatch)

                    RAJA::loop<inner_y>(ctx, RAJA::range(MQ1),
                      [&](Index_type qy) {
                        RAJA::loop<inner_x>(ctx, RAJA::range(MD1),
                          [&](Index_type dx) {
                            MASS3DPA_7
                          }
                        );  // RAJA::loop<inner_x>
                      }
                    );  // RAJA::loop<inner_y>
                  }
                }
              );  // RAJA::loop<inner_z>

              ctx.teamSync();

              RAJA::loop<inner_z>(ctx, RAJA::range(TBATCH),
                [&](Index_type zbatch) {
                  const Index_type e = elem_block * TBATCH + zbatch;
                  const bool valid_e = e < NE;
                  if (valid_e) {
                    MASS3DPA_GPU_SMEM_SLICE(zbatch)

                    RAJA::loop<inner_y>(ctx, RAJA::range(MD1),
                      [&](Index_type dy) {
                        RAJA::loop<inner_x>(ctx, RAJA::range(MD1),
                          [&](Index_type dx) {
                            MASS3DPA_8
                          }
                        );  // RAJA::loop<inner_x>
                      }
                    );  // RAJA::loop<inner_y>
                  }
                }
              );  // RAJA::loop<inner_z>

              ctx.teamSync();

              RAJA::loop<inner_z>(ctx, RAJA::range(TBATCH),
                [&](Index_type zbatch) {
                  const Index_type e = elem_block * TBATCH + zbatch;
                  const bool valid_e = e < NE;
                  if (valid_e) {
                    MASS3DPA_GPU_SMEM_SLICE(zbatch)

                    RAJA::loop<inner_y>(ctx, RAJA::range(MD1),
                      [&](Index_type dy) {
                        RAJA::loop<inner_x>(ctx, RAJA::range(MD1),
                          [&](Index_type dx) {
                            MASS3DPA_9
                          }
                        );  // RAJA::loop<inner_x>
                      }
                    );  // RAJA::loop<inner_y>
                  }
                }
              );  // RAJA::loop<inner_z>

            }  // lambda (elem_block)
          );  // RAJA::loop<outer_x>

        }  // outer lambda (ctx)
      );  // RAJA::launch
      //clang-format on
      RP_CALI_SUBKERNEL_END("MASS3DPA_1");

    }  // loop over kernel reps
    stopTimer();

    break;
  }

  default: {

    getCout() << "\n MASS3DPA : Unknown Cuda variant id = " << vid << std::endl;
    break;
  }
  }
}

void MASS3DPA::defineCudaVariantTunings()
{
  for (VariantID vid : {Base_CUDA, RAJA_CUDA}) {
    seq_for(gpu_block_sizes_type{}, [&](auto block_size) {
      if (run_params.numValidGPUBlockSize() == 0u ||
          run_params.validGPUBlockSize(block_size)) {
        addVariantTuning<&MASS3DPA::runCudaVariantImpl<block_size, 0>>(
            vid, "runtime_block_stride_loop_" + std::to_string(block_size));
        addVariantTuning<&MASS3DPA::runCudaVariantImpl<block_size, 1>>(
            vid, "compile_time_block_stride_loop_" + std::to_string(block_size));
        addVariantTuning<&MASS3DPA::runCudaVariantImpl<block_size, 2>>(
            vid, "direct_" + std::to_string(block_size));
        if (vid == RAJA_CUDA) {
          addVariantTuning<&MASS3DPA::runCudaVariantImpl<block_size, 3>>(
              vid, "cached_block_stride_loop_" + std::to_string(block_size));
        }
      }
    });
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif // RAJA_ENABLE_CUDA
