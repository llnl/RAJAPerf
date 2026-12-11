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

#include "MASS3DPA_ATOMIC.hpp"

#include "RAJA/RAJA.hpp"

#if defined(RAJA_ENABLE_CUDA)

#include "common/CudaDataUtils.hpp"

#include <iostream>

namespace rajaperf {
namespace apps {

#define MASS3DPA_ATOMIC_GPU_KERNEL_BODY(LOOP)                                  \
                                                                               \
  const Index_type e = blockIdx.x;                                             \
                                                                               \
  MASS3DPA_ATOMIC_0_GPU;                                                       \
                                                                               \
                                                                               \
  LOOP(dz, z, mpa_at::D1D, mpa_at::Q1D) {                                      \
    LOOP(dy, y, mpa_at::D1D, mpa_at::Q1D) {                                    \
      LOOP(dx, x, mpa_at::D1D, mpa_at::Q1D) {                                  \
        MASS3DPA_ATOMIC_1;                                                     \
      }                                                                        \
    }                                                                          \
  }                                                                            \
                                                                               \
  LOOP(dz, z, 1, mpa_at::Q1D) {                                                \
    LOOP(d, y, mpa_at::D1D, mpa_at::Q1D) {                                     \
      LOOP(q, x, mpa_at::Q1D, mpa_at::Q1D) {                                   \
        MASS3DPA_ATOMIC_2;                                                     \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  __syncthreads();                                                             \
                                                                               \
                                                                               \
  LOOP(dz, z, mpa_at::D1D, mpa_at::Q1D) {                                      \
    LOOP(dy, y, mpa_at::D1D, mpa_at::Q1D) {                                    \
      LOOP(qx, x, mpa_at::Q1D, mpa_at::Q1D) {                                  \
        MASS3DPA_ATOMIC_3;                                                     \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  __syncthreads();                                                             \
                                                                               \
                                                                               \
  LOOP(dz, z, mpa_at::D1D, mpa_at::Q1D) {                                      \
    LOOP(qy, y, mpa_at::Q1D, mpa_at::Q1D) {                                    \
      LOOP(qx, x, mpa_at::Q1D, mpa_at::Q1D) {                                  \
      MASS3DPA_ATOMIC_4;                                                       \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  __syncthreads();                                                             \
                                                                               \
  LOOP(qz, z, mpa_at::Q1D, mpa_at::Q1D) {                                      \
    LOOP(qy, y, mpa_at::Q1D, mpa_at::Q1D) {                                    \
      LOOP(qx, x, mpa_at::Q1D, mpa_at::Q1D) {                                  \
        MASS3DPA_ATOMIC_5;                                                     \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  __syncthreads();                                                             \
                                                                               \
  LOOP(qz, z, mpa_at::Q1D, mpa_at::Q1D) {                                      \
    LOOP(qy, y, mpa_at::Q1D, mpa_at::Q1D) {                                    \
      LOOP(dx, x, mpa_at::D1D, mpa_at::Q1D) {                                  \
      MASS3DPA_ATOMIC_6;                                                       \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  __syncthreads();                                                             \
                                                                               \
  LOOP(qz, z, mpa_at::Q1D, mpa_at::Q1D) {                                      \
    LOOP(dy, y, mpa_at::D1D, mpa_at::Q1D) {                                    \
      LOOP(dx, x, mpa_at::D1D, mpa_at::Q1D) {                                  \
        MASS3DPA_ATOMIC_7;                                                     \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  __syncthreads();                                                             \
                                                                               \
  LOOP(dz, z, mpa_at::D1D, mpa_at::Q1D) {                                      \
    LOOP(dy, y, mpa_at::D1D, mpa_at::Q1D) {                                    \
      LOOP(dx, x, mpa_at::D1D, mpa_at::Q1D) {                                  \
      MASS3DPA_ATOMIC_8;                                                       \
      MASS3DPA_ATOMIC_9(RAJAPERF_ATOMIC_ADD_CUDA);                              \
      }                                                                        \
    }                                                                          \
  }                                                                            \
                                                                               \

template < size_t block_size >
  __launch_bounds__(block_size)
__global__ void Mass3DPA_AtomicRuntimeStride(const Real_ptr B,
                                const Real_ptr D, const Real_ptr X, const Index_ptr ElemToDoF, Real_ptr Y) {
  MASS3DPA_ATOMIC_GPU_KERNEL_BODY(GPU_THREAD_LOOP_RUNTIME)
}

template < size_t block_size >
  __launch_bounds__(block_size)
__global__ void Mass3DPA_AtomicCompileTimeStride(const Real_ptr B,
                                const Real_ptr D, const Real_ptr X, const Index_ptr ElemToDoF, Real_ptr Y) {
  MASS3DPA_ATOMIC_GPU_KERNEL_BODY(GPU_THREAD_LOOP_COMPILE_TIME)
}

template < size_t block_size >
  __launch_bounds__(block_size)
__global__ void Mass3DPA_AtomicDirect(const Real_ptr B,
                                const Real_ptr D, const Real_ptr X, const Index_ptr ElemToDoF, Real_ptr Y) {
  MASS3DPA_ATOMIC_GPU_KERNEL_BODY(GPU_THREAD_LOOP_DIRECT)
}


template < size_t block_size, size_t tune_idx >
void MASS3DPA_ATOMIC::runCudaVariantImpl(VariantID vid) {
  setBlockSize(block_size);

  const Index_type run_reps = getRunReps();

  auto res{getCudaResource()};

  MASS3DPA_ATOMIC_DATA_SETUP;

  switch (vid) {

  case Base_CUDA: {

    // Base_CUDA defines tunings 0-2 only; 3 (cached_block_stride_loop) is RAJA-only
    if constexpr (tune_idx <= 2) {

      auto base_kernel = [] {
        if constexpr (tune_idx == 0) { return Mass3DPA_AtomicRuntimeStride<block_size>; }
        else if constexpr (tune_idx == 1) { return Mass3DPA_AtomicCompileTimeStride<block_size>; }
        else { return Mass3DPA_AtomicDirect<block_size>; }
      }();

      startTimer();
      // Loop counter increment uses macro to quiet C++20 compiler warning
      for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

        RP_CALI_SUBKERNEL_BEGIN("MASS3DPA_ATOMIC_1");
        dim3 nthreads_per_block(mpa_at::Q1D, mpa_at::Q1D, mpa_at::Q1D);
        constexpr size_t shmem = 0;

        RPlaunchCudaKernel( (base_kernel),
                           NE, nthreads_per_block,
                           shmem, res.get_stream(),
                           B, D, X, ElemToDoF, Y );
        RP_CALI_SUBKERNEL_END("MASS3DPA_ATOMIC_1");

      }
      stopTimer();


    }

    break;
  }

  case RAJA_CUDA: {

    constexpr bool async = true;

    using launch_policy = RAJA::LaunchPolicy<RAJA::cuda_launch_t<async, mpa_at::Q1D*mpa_at::Q1D*mpa_at::Q1D>>;

    using outer_x = RAJA::LoopPolicy<RAJA::cuda_block_x_direct>;

    // tune_idx: 0 runtime_block_stride_loop, 1 compile_time_block_stride_loop,
    //           2 direct, 3 cached_block_stride_loop
    using inner_x = RAJA::LoopPolicy<
        camp::at_v<camp::list<RAJA::cuda_thread_x_loop,
                              RAJA::cuda_thread_size_x_loop<mpa_at::Q1D>,
                              RAJA::cuda_thread_size_x_direct<mpa_at::Q1D>,
                              RAJA::cuda_thread_x_loop>, tune_idx>>;
    using inner_y = RAJA::LoopPolicy<
        camp::at_v<camp::list<RAJA::cuda_thread_y_loop,
                              RAJA::cuda_thread_size_y_loop<mpa_at::Q1D>,
                              RAJA::cuda_thread_size_y_direct<mpa_at::Q1D>,
                              RAJA::cuda_thread_y_loop>, tune_idx>>;
    using inner_z = RAJA::LoopPolicy<
        camp::at_v<camp::list<RAJA::cuda_thread_z_loop,
                              RAJA::cuda_thread_size_z_loop<mpa_at::Q1D>,
                              RAJA::cuda_thread_size_z_direct<mpa_at::Q1D>,
                              RAJA::cuda_thread_z_loop>, tune_idx>>;

    // threadIdx, blockDim, blockIdx, gridDim cached (blockDim only)
    using launch_context = std::conditional_t<(tune_idx == 3),
        RAJA::LaunchContextT<RAJA::CudaLaunchContextIndicesAndDimsPolicy<
            RAJA::CudaIndicesAndDims<false, false, true, false>>>,
        RAJA::LaunchContext>;

    startTimer();
    // Loop counter increment uses macro to quiet C++20 compiler warning
    for (RepIndex_type irep = 0; irep < run_reps; RP_REPCOUNTINC(irep)) {

      RP_CALI_SUBKERNEL_BEGIN("MASS3DPA_ATOMIC_1");
      //clang-format off
      RAJA::launch<launch_policy>( res,
        RAJA::LaunchParams(RAJA::Teams(NE),
                         RAJA::Threads(mpa_at::Q1D, mpa_at::Q1D, mpa_at::Q1D)),
        [=] RAJA_HOST_DEVICE(launch_context ctx) {
          RAJA::loop<outer_x>(ctx, RAJA::RangeSegment(0, NE),
            [&](Index_type e) {


            MASS3DPA_ATOMIC_0_GPU;

            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
              [&](Index_type dz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
                  [&](Index_type dy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
                      [&](Index_type dx) {
                      MASS3DPA_ATOMIC_1;
                      } // lambda (dx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (dy)
                ); // RAJA::loop<inner_y>
              } // lambda (dz)
            ); // RAJA::loop<inner_z>


            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, 1),
              [&](Index_type ) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
                  [&](Index_type d) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mpa_at::Q1D),
                      [&](Index_type q) {
                      MASS3DPA_ATOMIC_2;
                      } // lambda (q)
                    ); // RAJA::loop<inner_x>
                  } // lambda (d)
                ); // RAJA::loop<inner_y>
              } // lambda ()
            ); // RAJA::loop<inner_z>
            ctx.teamSync();


            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
              [&](Index_type dz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
                  [&](Index_type dy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mpa_at::Q1D),
                      [&](Index_type qx) {
                      MASS3DPA_ATOMIC_3;
                      } // lambda (qx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (dy)
                ); // RAJA::loop<inner_y>
              } // lambda (dz)
            ); // RAJA::loop<inner_z>
            ctx.teamSync();

            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
              [&](Index_type dz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mpa_at::Q1D),
                  [&](Index_type qy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mpa_at::Q1D),
                      [&](Index_type qx) {
                      MASS3DPA_ATOMIC_4;
                      } // lambda (qx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (qy)
                ); // RAJA::loop<inner_y>
              } // lambda (dz)
            ); // RAJA::loop<inner_z>
            ctx.teamSync();

            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mpa_at::Q1D),
              [&](Index_type qz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mpa_at::Q1D),
                  [&](Index_type qy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mpa_at::Q1D),
                      [&](Index_type qx) {
                      MASS3DPA_ATOMIC_5;
                      } // lambda (qx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (qy)
                ); // RAJA::loop<inner_y>
              } // lambda (qz)
            ); // RAJA::loop<inner_z>
            ctx.teamSync();

            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mpa_at::Q1D),
              [&](Index_type qz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mpa_at::Q1D),
                  [&](Index_type qy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
                      [&](Index_type dx) {
                      MASS3DPA_ATOMIC_6;
                      } // lambda (qx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (qy)
                ); // RAJA::loop<inner_y>
              } // lambda (dz)
            ); // RAJA::loop<inner_z>
            ctx.teamSync();

            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mpa_at::Q1D),
              [&](Index_type qz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
                  [&](Index_type dy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
                      [&](Index_type dx) {
                      MASS3DPA_ATOMIC_7;
                      } // lambda (qx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (dy)
                ); // RAJA::loop<inner_y>
              } // lambda (dz)
            ); // RAJA::loop<inner_z>
            ctx.teamSync();


            RAJA::loop<inner_z>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
              [&](Index_type dz) {
                RAJA::loop<inner_y>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
                  [&](Index_type dy) {
                    RAJA::loop<inner_x>(ctx, RAJA::RangeSegment(0, mpa_at::D1D),
                      [&](Index_type dx) {
                      MASS3DPA_ATOMIC_8;
                      MASS3DPA_ATOMIC_9(RAJAPERF_ATOMIC_ADD_RAJA_CUDA);
                      } // lambda (dx)
                    ); // RAJA::loop<inner_x>
                  } // lambda (dy)
                ); // RAJA::loop<inner_y>
              } // lambda (dz)
            ); // RAJA::loop<inner_z>

            }  // lambda (e)
          );  // RAJA::loop<outer_x>

        }  // outer lambda (ctx)
      );  // RAJA::launch
      //clang-format on
      RP_CALI_SUBKERNEL_END("MASS3DPA_ATOMIC_1");

    }  // loop over kernel reps
    stopTimer();

    break;
  }

  default: {

    getCout() << "\n MASS3DPA_ATOMIC : Unknown Cuda variant id = " << vid << std::endl;
    break;
  }
  }
}

void MASS3DPA_ATOMIC::defineCudaVariantTunings()
{
  for (VariantID vid : {Base_CUDA, RAJA_CUDA}) {
    seq_for(gpu_block_sizes_type{}, [&](auto block_size) {
      if (run_params.numValidGPUBlockSize() == 0u ||
          run_params.validGPUBlockSize(block_size)) {
        addVariantTuning<&MASS3DPA_ATOMIC::runCudaVariantImpl<block_size, 0>>(
            vid, "runtime_block_stride_loop_" + std::to_string(block_size));
        addVariantTuning<&MASS3DPA_ATOMIC::runCudaVariantImpl<block_size, 1>>(
            vid, "compile_time_block_stride_loop_" + std::to_string(block_size));
        addVariantTuning<&MASS3DPA_ATOMIC::runCudaVariantImpl<block_size, 2>>(
            vid, "direct_" + std::to_string(block_size));
        if (vid == RAJA_CUDA) {
          addVariantTuning<&MASS3DPA_ATOMIC::runCudaVariantImpl<block_size, 3>>(
              vid, "cached_block_stride_loop_" + std::to_string(block_size));
        }
      }
    });
  }
}

} // end namespace apps
} // end namespace rajaperf

#endif // RAJA_ENABLE_CUDA
