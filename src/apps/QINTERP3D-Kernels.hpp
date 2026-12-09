// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// Derived from MFEM, LLNL-CODE-806117; see MFEM-Kernels-NOTICE.md.
// SPDX-License-Identifier: BSD-3-Clause
#ifndef RAJAPerf_Apps_QINTERP3D_KERNELS_HPP
#define RAJAPerf_Apps_QINTERP3D_KERNELS_HPP
#include "RAJA/RAJA.hpp"
#include "common/RPTypes.hpp"
#include "QUPDATE3D-Math.hpp"
namespace rajaperf { namespace apps { namespace qinterp {
constexpr int D1D=3, Q1D=4, VDIM=3, ND=27, NQ=64;
enum class Operation { Values, Derivatives, Determinants };
enum class QVectorLayout { byNODES=0, byVDIM=1 };
struct SerialContext { int tx=0,ty=0,tz=0,sx=1,sy=1,sz=1; void sync() const {} };
template <int N, int Dim, typename T, typename... Args>
class TensorInd
{
public:
   RAJA_HOST_DEVICE
   static inline int result(const int* sizes, T first, Args... args)
   {

      return static_cast<int>(first + sizes[N - 1] * TensorInd < N + 1, Dim, Args... >
                              ::result(sizes, args...));
   }
};

// Terminal case
template <int Dim, typename T, typename... Args>
class TensorInd<Dim, Dim, T, Args...>
{
public:
   RAJA_HOST_DEVICE
   static inline int result(const int* sizes, T first, Args... args)
   {

      return static_cast<int>(first);
   }
};


/// A class to initialize the size of a Tensor
template <int N, int Dim, typename T, typename... Args>
class Init
{
public:
   RAJA_HOST_DEVICE
   static inline int result(int* sizes, T first, Args... args)
   {
      sizes[N - 1] = first;
      return first * Init < N + 1, Dim, Args... >::result(sizes, args...);
   }
};

// Terminal case
template <int Dim, typename T, typename... Args>
class Init<Dim, Dim, T, Args...>
{
public:
   RAJA_HOST_DEVICE
   static inline int result(int* sizes, T first, Args... args)
   {
      sizes[Dim - 1] = first;
      return first;
   }
};


/// A basic generic Tensor class, appropriate for use on the GPU
template<int Dim, typename Scalar = Real_type>
class DeviceTensor
{
protected:
   int capacity;
   Scalar *data;
   int sizes[Dim];

public:
   /// Default constructor
   // DeviceTensor() = delete;
   RAJA_HOST_DEVICE
   DeviceTensor() {}

   /// Constructor to initialize a tensor from the Scalar array data_
   template <typename... Args> RAJA_HOST_DEVICE
   DeviceTensor(Scalar* data_, Args... args)
   {
      static_assert(sizeof...(args) == Dim, "Wrong number of arguments");
      // Initialize sizes, and compute the number of values
      const long int nb = Init<1, Dim, Args...>::result(sizes, args...);
      capacity = nb;
      data = (capacity > 0) ? data_ : nullptr;
   }

   /// Copy constructor (default)
   DeviceTensor(const DeviceTensor&) = default;

   /// Copy assignment (default)
   DeviceTensor& operator=(const DeviceTensor&) = default;

   /// Conversion to `Scalar *`.
   RAJA_HOST_DEVICE inline operator Scalar *() const { return data; }

   /// Const accessor for the data
   template <typename... Args> RAJA_HOST_DEVICE inline
   Scalar& operator()(Args... args) const
   {
      static_assert(sizeof...(args) == Dim, "Wrong number of arguments");
      return data[ TensorInd<1, Dim, Args...>::result(sizes, args...) ];
   }

   /// Subscript operator where the tensor is viewed as a 1D array.
   RAJA_HOST_DEVICE inline Scalar& operator[](int i) const
   {
      return data[i];
   }

   /// Returns the shape of the tensor.
   RAJA_HOST_DEVICE inline auto &GetShape() const { return sizes; }
};


/** @brief Wrap a pointer as a DeviceTensor with automatically deduced template
    parameters */
template <typename T, typename... Dims> RAJA_HOST_DEVICE
inline DeviceTensor<sizeof...(Dims),T> Reshape(T *ptr, Dims... dims)
{
   return DeviceTensor<sizeof...(Dims),T>(ptr, dims...);
}


using DeviceArray = DeviceTensor<1,int>;
using ConstDeviceArray = DeviceTensor<1,const int>;

using DeviceVector = DeviceTensor<1,Real_type>;
using ConstDeviceVector = DeviceTensor<1,const Real_type>;

using DeviceMatrix = DeviceTensor<2,Real_type>;
using ConstDeviceMatrix = DeviceTensor<2,const Real_type>;

using DeviceCube = DeviceTensor<3,Real_type>;
using ConstDeviceCube = DeviceTensor<3,const Real_type>;


namespace kernels=qupdate::kernels;
struct DofQuadLimits { static constexpr int MAX_INTERP_1D=4,MAX_DET_1D=4,MAX_Q1D=4,MAX_D1D=3; };
struct ValuesScratch { Real_type sB[12],sm0[64],sm1[64]; };
struct DerivativesScratch { Real_type BG[2][12],sm0[3][36],sm1[3][48]; };
struct DeterminantsScratch { Real_type BG[2][12],SM0[576],SM1[576]; };
template<Operation> struct ScratchType;
template<> struct ScratchType<Operation::Values> { using type=ValuesScratch; };
template<> struct ScratchType<Operation::Derivatives> { using type=DerivativesScratch; };
template<> struct ScratchType<Operation::Determinants> { using type=DeterminantsScratch; };
namespace internal {
template<int MD1, int MQ1, typename Context>
RAJA_HOST_DEVICE inline void LoadB(Context &ctx,const int D1D, const int Q1D,
                                   const ConstDeviceMatrix &b,
                                   Real_type (&sB)[MQ1*MD1])
{
   const int tidz = ctx.tz;
   DeviceMatrix B(sB, D1D, Q1D);

   if (tidz == 0)
   {
      for (int d=ctx.ty; d<D1D; d+=ctx.sy)
      {
         for (int q=ctx.tx; q<Q1D; q+=ctx.sx)
         {
            B(d,q) = b(q,d);
         }
      }
   }
   ctx.sync();
}

template<int MD1, int MQ1, typename Context>
RAJA_HOST_DEVICE inline void LoadBG(Context &ctx,const int D1D, const int Q1D,
                                    const ConstDeviceMatrix &b,
                                    const ConstDeviceMatrix &g,
                                    Real_type (&sBG)[2][MQ1*MD1])
{
   const int tidz = ctx.tz;
   DeviceMatrix B(sBG[0], D1D, Q1D);
   DeviceMatrix G(sBG[1], D1D, Q1D);

   if (tidz == 0)
   {
      for (int d=ctx.ty; d<D1D; d+=ctx.sy)
      {
         for (int q=ctx.tx; q<Q1D; q+=ctx.sx)
         {
            B(d,q) = b(q,d);
            G(d,q) = g(q,d);
         }
      }
   }
   ctx.sync();
}

template<typename Context>
RAJA_HOST_DEVICE inline void LoadX(Context &ctx,const int e, const int D1D, const int c,
                                   const DeviceTensor<5, const Real_type> &x,
                                   DeviceTensor<3> &X)
{
   for (int dz=ctx.tz; dz<D1D; dz+=ctx.sz)
   {
      for (int dy=ctx.ty; dy<D1D; dy+=ctx.sy)
      {
         for (int dx=ctx.tx; dx<D1D; dx+=ctx.sx)
         {
            X(dx,dy,dz) = x(dx,dy,dz,c,e);
         }
      }
   }
   ctx.sync();
}

template<typename Context>
RAJA_HOST_DEVICE inline void EvalX(Context &ctx,const int D1D, const int Q1D,
                                   ConstDeviceMatrix &B,
                                   const DeviceCube &DDD,
                                   DeviceCube &DDQ)
{
   for (int dz=ctx.tz; dz<D1D; dz+=ctx.sz)
   {
      for (int dy=ctx.ty; dy<D1D; dy+=ctx.sy)
      {
         for (int qx=ctx.tx; qx<Q1D; qx+=ctx.sx)
         {
            Real_type u = 0.0;
            for (int dx = 0; dx < D1D; ++dx)
            {
               const Real_type Bx = B(dx,qx);
               u += Bx * DDD(dx,dy,dz);
            }
            DDQ(dz,dy,qx) = u;
         }
      }
   }
   ctx.sync();
}

template<typename Context>
RAJA_HOST_DEVICE inline void EvalY(Context &ctx,const int D1D, const int Q1D,
                                   ConstDeviceMatrix &B,
                                   const DeviceCube &DDQ,
                                   DeviceCube &DQQ)
{
   for (int dz=ctx.tz; dz<D1D; dz+=ctx.sz)
   {
      for (int qy=ctx.ty; qy<Q1D; qy+=ctx.sy)
      {
         for (int qx=ctx.tx; qx<Q1D; qx+=ctx.sx)
         {
            Real_type u = 0.0;
            for (int dy = 0; dy < D1D; ++dy)
            {
               const Real_type By = B(dy,qy);
               u += DDQ(dz,dy,qx) * By;
            }
            DQQ(dz,qy,qx) = u;
         }
      }
   }
   ctx.sync();
}

template<typename Context>
RAJA_HOST_DEVICE inline void EvalZ(Context &ctx,const int D1D, const int Q1D,
                                   ConstDeviceMatrix &B,
                                   const DeviceCube &DQQ,
                                   DeviceCube &QQQ)
{
   for (int qz=ctx.tz; qz<Q1D; qz+=ctx.sz)
   {
      for (int qy=ctx.ty; qy<Q1D; qy+=ctx.sy)
      {
         for (int qx=ctx.tx; qx<Q1D; qx+=ctx.sx)
         {
            Real_type u = 0.0;
            for (int dz = 0; dz < D1D; ++dz)
            {
               const Real_type Bz = B(dz,qz);
               u += DQQ(dz,qy,qx) * Bz;
            }
            QQQ(qz,qy,qx) = u;
         }
      }
   }
   ctx.sync();
}

template<int MD1, typename Context>
RAJA_HOST_DEVICE inline void LoadX(Context &ctx,const int e, const int D1D,
                                   const DeviceTensor<5, const Real_type> &X,
                                   Real_type (*sm)[MD1*MD1*MD1])
{
   DeviceCube Xx(sm[0], D1D, D1D, D1D);
   DeviceCube Xy(sm[1], D1D, D1D, D1D);
   DeviceCube Xz(sm[2], D1D, D1D, D1D);

   for (int dz=ctx.tz; dz<D1D; dz+=ctx.sz)
   {
      for (int dy=ctx.ty; dy<D1D; dy+=ctx.sy)
      {
         for (int dx=ctx.tx; dx<D1D; dx+=ctx.sx)
         {
            Xx(dx,dy,dz) = X(dx,dy,dz,0,e);
            Xy(dx,dy,dz) = X(dx,dy,dz,1,e);
            Xz(dx,dy,dz) = X(dx,dy,dz,2,e);
         }
      }
   }
   ctx.sync();
}

template<int MD1, int MQ1, typename Context>
RAJA_HOST_DEVICE inline void GradX(Context &ctx,const int D1D, const int Q1D,
                                   const Real_type (*sBG)[MQ1*MD1],
                                   const Real_type (*sDDD)[MD1*MD1*MD1],
                                   Real_type (*sDDQ)[MD1*MD1*MQ1])
{
   ConstDeviceMatrix B(sBG[0], D1D, Q1D);
   ConstDeviceMatrix G(sBG[1], D1D, Q1D);
   ConstDeviceCube Xx(sDDD[0], D1D, D1D, D1D);
   ConstDeviceCube Xy(sDDD[1], D1D, D1D, D1D);
   ConstDeviceCube Xz(sDDD[2], D1D, D1D, D1D);
   DeviceCube XxB(sDDQ[0], Q1D, D1D, D1D);
   DeviceCube XxG(sDDQ[1], Q1D, D1D, D1D);
   DeviceCube XyB(sDDQ[2], Q1D, D1D, D1D);
   DeviceCube XyG(sDDQ[3], Q1D, D1D, D1D);
   DeviceCube XzB(sDDQ[4], Q1D, D1D, D1D);
   DeviceCube XzG(sDDQ[5], Q1D, D1D, D1D);

   for (int dz=ctx.tz; dz<D1D; dz+=ctx.sz)
   {
      for (int dy=ctx.ty; dy<D1D; dy+=ctx.sy)
      {
         for (int qx=ctx.tx; qx<Q1D; qx+=ctx.sx)
         {
            Real_type u[3] = {0.0, 0.0, 0.0};
            Real_type v[3] = {0.0, 0.0, 0.0};
            for (int dx = 0; dx < D1D; ++dx)
            {
               const Real_type xx = Xx(dx,dy,dz);
               const Real_type xy = Xy(dx,dy,dz);
               const Real_type xz = Xz(dx,dy,dz);
               const Real_type Bx = B(dx,qx);
               const Real_type Gx = G(dx,qx);
               u[0] += Bx * xx;
               u[1] += Bx * xy;
               u[2] += Bx * xz;

               v[0] += Gx * xx;
               v[1] += Gx * xy;
               v[2] += Gx * xz;
            }
            XxB(qx,dy,dz) = u[0];
            XyB(qx,dy,dz) = u[1];
            XzB(qx,dy,dz) = u[2];

            XxG(qx,dy,dz) = v[0];
            XyG(qx,dy,dz) = v[1];
            XzG(qx,dy,dz) = v[2];
         }
      }
   }
   ctx.sync();
}

template<int MD1, int MQ1, typename Context>
RAJA_HOST_DEVICE inline void GradY(Context &ctx,const int D1D, const int Q1D,
                                   const Real_type (*sBG)[MQ1*MD1],
                                   const Real_type (*sDDQ)[MD1*MD1*MQ1],
                                   Real_type (*sDQQ)[MD1*MQ1*MQ1])
{
   ConstDeviceMatrix B(sBG[0], D1D, Q1D);
   ConstDeviceMatrix G(sBG[1], D1D, Q1D);
   ConstDeviceCube XxB(sDDQ[0], Q1D, D1D, D1D);
   ConstDeviceCube XxG(sDDQ[1], Q1D, D1D, D1D);
   ConstDeviceCube XyB(sDDQ[2], Q1D, D1D, D1D);
   ConstDeviceCube XyG(sDDQ[3], Q1D, D1D, D1D);
   ConstDeviceCube XzB(sDDQ[4], Q1D, D1D, D1D);
   ConstDeviceCube XzG(sDDQ[5], Q1D, D1D, D1D);
   DeviceCube XxBB(sDQQ[0], Q1D, Q1D, D1D);
   DeviceCube XxBG(sDQQ[1], Q1D, Q1D, D1D);
   DeviceCube XxGB(sDQQ[2], Q1D, Q1D, D1D);
   DeviceCube XyBB(sDQQ[3], Q1D, Q1D, D1D);
   DeviceCube XyBG(sDQQ[4], Q1D, Q1D, D1D);
   DeviceCube XyGB(sDQQ[5], Q1D, Q1D, D1D);
   DeviceCube XzBB(sDQQ[6], Q1D, Q1D, D1D);
   DeviceCube XzBG(sDQQ[7], Q1D, Q1D, D1D);
   DeviceCube XzGB(sDQQ[8], Q1D, Q1D, D1D);

   for (int dz=ctx.tz; dz<D1D; dz+=ctx.sz)
   {
      for (int qy=ctx.ty; qy<Q1D; qy+=ctx.sy)
      {
         for (int qx=ctx.tx; qx<Q1D; qx+=ctx.sx)
         {
            Real_type u[3] = {0.0, 0.0, 0.0};
            Real_type v[3] = {0.0, 0.0, 0.0};
            Real_type w[3] = {0.0, 0.0, 0.0};
            for (int dy = 0; dy < D1D; ++dy)
            {
               const Real_type By = B(dy,qy);
               const Real_type Gy = G(dy,qy);

               u[0] += XxB(qx,dy,dz) * By;
               u[1] += XyB(qx,dy,dz) * By;
               u[2] += XzB(qx,dy,dz) * By;

               v[0] += XxG(qx,dy,dz) * By;
               v[1] += XyG(qx,dy,dz) * By;
               v[2] += XzG(qx,dy,dz) * By;

               w[0] += XxB(qx,dy,dz) * Gy;
               w[1] += XyB(qx,dy,dz) * Gy;
               w[2] += XzB(qx,dy,dz) * Gy;
            }
            XxBB(qx,qy,dz) = u[0];
            XyBB(qx,qy,dz) = u[1];
            XzBB(qx,qy,dz) = u[2];

            XxBG(qx,qy,dz) = v[0];
            XyBG(qx,qy,dz) = v[1];
            XzBG(qx,qy,dz) = v[2];

            XxGB(qx,qy,dz) = w[0];
            XyGB(qx,qy,dz) = w[1];
            XzGB(qx,qy,dz) = w[2];
         }
      }
   }
   ctx.sync();
}

template<int MD1, int MQ1, typename Context>
RAJA_HOST_DEVICE inline void GradZ(Context &ctx,const int D1D, const int Q1D,
                                   const Real_type (*sBG)[MQ1*MD1],
                                   const Real_type (*sDQQ)[MD1*MQ1*MQ1],
                                   Real_type (*sQQQ)[MQ1*MQ1*MQ1])
{
   ConstDeviceMatrix B(sBG[0], D1D, Q1D);
   ConstDeviceMatrix G(sBG[1], D1D, Q1D);
   ConstDeviceCube XxBB(sDQQ[0], Q1D, Q1D, D1D);
   ConstDeviceCube XxBG(sDQQ[1], Q1D, Q1D, D1D);
   ConstDeviceCube XxGB(sDQQ[2], Q1D, Q1D, D1D);
   ConstDeviceCube XyBB(sDQQ[3], Q1D, Q1D, D1D);
   ConstDeviceCube XyBG(sDQQ[4], Q1D, Q1D, D1D);
   ConstDeviceCube XyGB(sDQQ[5], Q1D, Q1D, D1D);
   ConstDeviceCube XzBB(sDQQ[6], Q1D, Q1D, D1D);
   ConstDeviceCube XzBG(sDQQ[7], Q1D, Q1D, D1D);
   ConstDeviceCube XzGB(sDQQ[8], Q1D, Q1D, D1D);
   DeviceCube XxBBG(sQQQ[0], Q1D, Q1D, Q1D);
   DeviceCube XxBGB(sQQQ[1], Q1D, Q1D, Q1D);
   DeviceCube XxGBB(sQQQ[2], Q1D, Q1D, Q1D);
   DeviceCube XyBBG(sQQQ[3], Q1D, Q1D, Q1D);
   DeviceCube XyBGB(sQQQ[4], Q1D, Q1D, Q1D);
   DeviceCube XyGBB(sQQQ[5], Q1D, Q1D, Q1D);
   DeviceCube XzBBG(sQQQ[6], Q1D, Q1D, Q1D);
   DeviceCube XzBGB(sQQQ[7], Q1D, Q1D, Q1D);
   DeviceCube XzGBB(sQQQ[8], Q1D, Q1D, Q1D);

   for (int qz=ctx.tz; qz<Q1D; qz+=ctx.sz)
   {
      for (int qy=ctx.ty; qy<Q1D; qy+=ctx.sy)
      {
         for (int qx=ctx.tx; qx<Q1D; qx+=ctx.sx)
         {
            Real_type u[3] = {0.0, 0.0, 0.0};
            Real_type v[3] = {0.0, 0.0, 0.0};
            Real_type w[3] = {0.0, 0.0, 0.0};
            for (int dz = 0; dz < D1D; ++dz)
            {
               const Real_type Bz = B(dz,qz);
               const Real_type Gz = G(dz,qz);

               u[0] += XxBG(qx,qy,dz) * Bz;
               u[1] += XyBG(qx,qy,dz) * Bz;
               u[2] += XzBG(qx,qy,dz) * Bz;

               v[0] += XxGB(qx,qy,dz) * Bz;
               v[1] += XyGB(qx,qy,dz) * Bz;
               v[2] += XzGB(qx,qy,dz) * Bz;

               w[0] += XxBB(qx,qy,dz) * Gz;
               w[1] += XyBB(qx,qy,dz) * Gz;
               w[2] += XzBB(qx,qy,dz) * Gz;
            }
            XxBBG(qx,qy,qz) = u[0];
            XyBBG(qx,qy,qz) = u[1];
            XzBBG(qx,qy,qz) = u[2];

            XxBGB(qx,qy,qz) = v[0];
            XyBGB(qx,qy,qz) = v[1];
            XzBGB(qx,qy,qz) = v[2];

            XxGBB(qx,qy,qz)= w[0];
            XyGBB(qx,qy,qz) = w[1];
            XzGBB(qx,qy,qz) = w[2];
         }
      }
   }
   ctx.sync();
}

template<int MQ1, typename Context>
RAJA_HOST_DEVICE inline void PullGrad(Context &ctx,const int Q1D,
                                      const int x, const int y, const int z,
                                      const Real_type (*sQQQ)[MQ1*MQ1*MQ1],
                                      Real_type *Jpr)
{
   ConstDeviceCube XxBBG(sQQQ[0], Q1D, Q1D, Q1D);
   ConstDeviceCube XxBGB(sQQQ[1], Q1D, Q1D, Q1D);
   ConstDeviceCube XxGBB(sQQQ[2], Q1D, Q1D, Q1D);
   ConstDeviceCube XyBBG(sQQQ[3], Q1D, Q1D, Q1D);
   ConstDeviceCube XyBGB(sQQQ[4], Q1D, Q1D, Q1D);
   ConstDeviceCube XyGBB(sQQQ[5], Q1D, Q1D, Q1D);
   ConstDeviceCube XzBBG(sQQQ[6], Q1D, Q1D, Q1D);
   ConstDeviceCube XzBGB(sQQQ[7], Q1D, Q1D, Q1D);
   ConstDeviceCube XzGBB(sQQQ[8], Q1D, Q1D, Q1D);

   Jpr[0] = XxBBG(x,y,z);
   Jpr[3] = XxBGB(x,y,z);
   Jpr[6] = XxGBB(x,y,z);
   Jpr[1] = XyBBG(x,y,z);
   Jpr[4] = XyBGB(x,y,z);
   Jpr[7] = XyGBB(x,y,z);
   Jpr[2] = XzBBG(x,y,z);
   Jpr[5] = XzBGB(x,y,z);
   Jpr[8] = XzGBB(x,y,z);
}

} // internal
template<QVectorLayout Q_LAYOUT, typename Context>
RAJA_HOST_DEVICE inline void applyValues(Context ctx, ValuesScratch &scratch,
 int e,int NE,const Real_type *b_,const Real_type *g_,const Real_type *x_,Real_type *y_) {
 constexpr int T_D1D=3,T_Q1D=4,T_VDIM=3; constexpr bool Integral=false,GRAD_PHYS=false,SMEM=true;
 const Real_type *j_=nullptr,*detJ_=nullptr; Real_type *GM=nullptr;

   
   
   

   const auto b = Reshape(b_, Q1D, D1D);

   
      const auto x = Reshape(x_, D1D, D1D, D1D, VDIM, NE);
      const auto detJ = Reshape(detJ_, Q1D, Q1D, Q1D, NE);
      auto y = Q_LAYOUT == QVectorLayout::byNODES
               ? Reshape(y_, Q1D, Q1D, Q1D, VDIM, NE)
               : Reshape(y_, VDIM, Q1D, Q1D, Q1D, NE);
      
      
      
      constexpr int MQ1 = T_Q1D ? T_Q1D : DofQuadLimits::MAX_INTERP_1D;
      constexpr int MD1 = T_D1D ? T_D1D : DofQuadLimits::MAX_INTERP_1D;
      constexpr int MDQ = (MQ1 > MD1) ? MQ1 : MD1;

      auto &sB=scratch.sB;
      auto &sm0=scratch.sm0;
      auto &sm1=scratch.sm1;

      internal::LoadB<MD1,MQ1>(ctx,D1D,Q1D,b,sB);

      ConstDeviceMatrix B(sB, D1D,Q1D);
      DeviceCube DDD(sm0, MD1,MD1,MD1);
      DeviceCube DDQ(sm1, MD1,MD1,MQ1);
      DeviceCube DQQ(sm0, MD1,MQ1,MQ1);
      DeviceCube QQQ(sm1, MQ1,MQ1,MQ1);

      for (int c = 0; c < VDIM; c++)
      {
         for (int dz=ctx.tz; dz<D1D; dz+=ctx.sz)
         {
            for (int dy=ctx.ty; dy<D1D; dy+=ctx.sy)
            {
               for (int dx=ctx.tx; dx<D1D; dx+=ctx.sx)
               {
                  DDD(dx, dy, dz) = x(dx, dy, dz, c, e);
               }
            }
         }
         ctx.sync();
         internal::EvalX(ctx,D1D,Q1D,B,DDD,DDQ);
         internal::EvalY(ctx,D1D,Q1D,B,DDQ,DQQ);
         internal::EvalZ(ctx,D1D,Q1D,B,DQQ,QQQ);
         for (int qz=ctx.tz; qz<Q1D; qz+=ctx.sz)
         {
            for (int qy=ctx.ty; qy<Q1D; qy+=ctx.sy)
            {
               for (int qx=ctx.tx; qx<Q1D; qx+=ctx.sx)
               {
                  Real_type u = QQQ(qz,qy,qx);
                  if constexpr (Integral)
                  {
                     u /= detJ(qx, qy, qz, e);
                  }
                  if constexpr (Q_LAYOUT == QVectorLayout::byVDIM)
                  {
                     y(c, qx, qy, qz, e) = u;
                  }
                  if constexpr (Q_LAYOUT == QVectorLayout::byNODES)
                  {
                     y(qx, qy, qz, c, e) = u;
                  }
               }
            }
         }
         ctx.sync();
      }
   }
template<QVectorLayout Q_LAYOUT, typename Context>
RAJA_HOST_DEVICE inline void applyDerivatives(Context ctx, DerivativesScratch &scratch,
 int e,int NE,const Real_type *b_,const Real_type *g_,const Real_type *x_,Real_type *y_) {
 constexpr int T_D1D=3,T_Q1D=4,T_VDIM=3; constexpr bool Integral=false,GRAD_PHYS=false,SMEM=true;
 const Real_type *j_=nullptr,*detJ_=nullptr; Real_type *GM=nullptr;

   
   
   

   const auto b = Reshape(b_, Q1D, D1D);
   const auto g = Reshape(g_, Q1D, D1D);
   const auto j = Reshape(j_, Q1D, Q1D, Q1D, 3, 3, NE);
   const auto x = Reshape(x_, D1D, D1D, D1D, VDIM, NE);
   auto y = Q_LAYOUT == QVectorLayout:: byNODES ?
            Reshape(y_, Q1D, Q1D, Q1D, VDIM, 3, NE):
            Reshape(y_, VDIM, 3, Q1D, Q1D, Q1D, NE);

   
      
      
      
      constexpr int MQ1 = T_Q1D ? T_Q1D : DofQuadLimits::MAX_INTERP_1D;
      constexpr int MD1 = T_D1D ? T_D1D : DofQuadLimits::MAX_INTERP_1D;

      auto &BG=scratch.BG;
      internal::LoadBG<MD1,MQ1>(ctx,D1D,Q1D,b,g,BG);
      DeviceMatrix B(BG[0], D1D, Q1D);
      DeviceMatrix G(BG[1], D1D, Q1D);

      constexpr int MDQ = MD1 > MQ1 ? MD1 : MQ1;
      auto &sm0=scratch.sm0;
      auto &sm1=scratch.sm1;
      DeviceTensor<3> X(sm0[2], D1D, D1D, D1D);
      DeviceTensor<3> DDQ0(sm0[0], D1D, D1D, Q1D);
      DeviceTensor<3> DDQ1(sm0[1], D1D, D1D, Q1D);
      DeviceTensor<3> DQQ0(sm1[0], D1D, Q1D, Q1D);
      DeviceTensor<3> DQQ1(sm1[1], D1D, Q1D, Q1D);
      DeviceTensor<3> DQQ2(sm1[2], D1D, Q1D, Q1D);

      for (int c = 0; c < VDIM; ++c)
      {
         internal::LoadX(ctx,e,D1D,c,x,X);
         for (int dz=ctx.tz; dz<D1D; dz+=ctx.sz)
         {
            for (int dy=ctx.ty; dy<D1D; dy+=ctx.sy)
            {
               for (int qx=ctx.tx; qx<Q1D; qx+=ctx.sx)
               {
                  Real_type u = 0.0;
                  Real_type v = 0.0;
                  for (int dx = 0; dx < D1D; ++dx)
                  {
                     const Real_type input = X(dx,dy,dz);
                     u += input * B(dx,qx);
                     v += input * G(dx,qx);
                  }
                  DDQ0(dz,dy,qx) = u;
                  DDQ1(dz,dy,qx) = v;
               }
            }
         }
         ctx.sync();
         for (int dz=ctx.tz; dz<D1D; dz+=ctx.sz)
         {
            for (int qy=ctx.ty; qy<Q1D; qy+=ctx.sy)
            {
               for (int qx=ctx.tx; qx<Q1D; qx+=ctx.sx)
               {
                  Real_type u = 0.0;
                  Real_type v = 0.0;
                  Real_type w = 0.0;
                  for (int dy = 0; dy < D1D; ++dy)
                  {
                     u += DDQ1(dz,dy,qx) * B(dy,qy);
                     v += DDQ0(dz,dy,qx) * G(dy,qy);
                     w += DDQ0(dz,dy,qx) * B(dy,qy);
                  }
                  DQQ0(dz,qy,qx) = u;
                  DQQ1(dz,qy,qx) = v;
                  DQQ2(dz,qy,qx) = w;
               }
            }
         }
         ctx.sync();
         for (int qz=ctx.tz; qz<Q1D; qz+=ctx.sz)
         {
            for (int qy=ctx.ty; qy<Q1D; qy+=ctx.sy)
            {
               for (int qx=ctx.tx; qx<Q1D; qx+=ctx.sx)
               {
                  Real_type u = 0.0;
                  Real_type v = 0.0;
                  Real_type w = 0.0;
                  for (int dz = 0; dz < D1D; ++dz)
                  {
                     u += DQQ0(dz,qy,qx) * B(dz,qz);
                     v += DQQ1(dz,qy,qx) * B(dz,qz);
                     w += DQQ2(dz,qy,qx) * G(dz,qz);
                  }
                  if (GRAD_PHYS)
                  {
                     Real_type Jloc[9], Jinv[9];
                     for (int col = 0; col < 3; col++)
                     {
                        for (int row = 0; row < 3; row++)
                        {
                           Jloc[row+3*col] = j(qx,qy,qz,row,col,e);
                        }
                     }
                     kernels::CalcInverse<3>(Jloc, Jinv);
                     const Real_type U = Jinv[0]*u + Jinv[1]*v + Jinv[2]*w;
                     const Real_type V = Jinv[3]*u + Jinv[4]*v + Jinv[5]*w;
                     const Real_type W = Jinv[6]*u + Jinv[7]*v + Jinv[8]*w;
                     u = U; v = V; w = W;
                  }
                  if (Q_LAYOUT == QVectorLayout::byVDIM)
                  {
                     y(c,0,qx,qy,qz,e) = u;
                     y(c,1,qx,qy,qz,e) = v;
                     y(c,2,qx,qy,qz,e) = w;
                  }
                  if (Q_LAYOUT == QVectorLayout::byNODES)
                  {
                     y(qx,qy,qz,c,0,e) = u;
                     y(qx,qy,qz,c,1,e) = v;
                     y(qx,qy,qz,c,2,e) = w;
                  }
               }
            }
         }
         ctx.sync();
      }
   }
template<QVectorLayout Q_LAYOUT, typename Context>
RAJA_HOST_DEVICE inline void applyDeterminants(Context ctx, DeterminantsScratch &scratch,
 int e,int NE,const Real_type *b_,const Real_type *g_,const Real_type *x_,Real_type *y_) {
 constexpr int T_D1D=3,T_Q1D=4,T_VDIM=3; constexpr bool Integral=false,GRAD_PHYS=false,SMEM=true;
 const Real_type *j_=nullptr,*detJ_=nullptr; Real_type *GM=nullptr;

   constexpr int DIM = 3;
   static constexpr int GRID = SMEM ? 0 : 128;

   
   

   const auto B = Reshape(b_, Q1D, D1D);
   const auto G = Reshape(g_, Q1D, D1D);
   const auto X = Reshape(x_, D1D, D1D, D1D, DIM, NE);
   auto Y = Reshape(y_, Q1D, Q1D, Q1D, NE);

   
      static constexpr int MQ1 = T_Q1D ? T_Q1D :
                                 (SMEM ? DofQuadLimits::MAX_DET_1D : DofQuadLimits::MAX_Q1D);
      static constexpr int MD1 = T_D1D ? T_D1D :
                                 (SMEM ? DofQuadLimits::MAX_DET_1D : DofQuadLimits::MAX_D1D);
      static constexpr int MDQ = MQ1 > MD1 ? MQ1 : MD1;
      static constexpr int MSZ = MDQ * MDQ * MDQ * 9;

      const int bid = e;
      auto &BG=scratch.BG;
      auto &SM0=scratch.SM0;
      auto &SM1=scratch.SM1;
      Real_type *lm0 = SMEM ? SM0 : GM + MSZ*bid;
      Real_type *lm1 = SMEM ? SM1 : GM + MSZ*(GRID+bid);
      Real_type (*DDD)[MD1*MD1*MD1] = (Real_type (*)[MD1*MD1*MD1]) (lm0);
      Real_type (*DDQ)[MD1*MD1*MQ1] = (Real_type (*)[MD1*MD1*MQ1]) (lm1);
      Real_type (*DQQ)[MD1*MQ1*MQ1] = (Real_type (*)[MD1*MQ1*MQ1]) (lm0);
      Real_type (*QQQ)[MQ1*MQ1*MQ1] = (Real_type (*)[MQ1*MQ1*MQ1]) (lm1);

      internal::LoadX<MD1>(ctx,e,D1D,X,DDD);
      internal::LoadBG<MD1,MQ1>(ctx,D1D,Q1D,B,G,BG);

      internal::GradX<MD1,MQ1>(ctx,D1D,Q1D,BG,DDD,DDQ);
      internal::GradY<MD1,MQ1>(ctx,D1D,Q1D,BG,DDQ,DQQ);
      internal::GradZ<MD1,MQ1>(ctx,D1D,Q1D,BG,DQQ,QQQ);

      for (int qz=ctx.tz; qz<Q1D; qz+=ctx.sz)
      {
         for (int qy=ctx.ty; qy<Q1D; qy+=ctx.sy)
         {
            for (int qx=ctx.tx; qx<Q1D; qx+=ctx.sx)
            {
               Real_type J[9];
               internal::PullGrad<MQ1>(ctx,Q1D, qx,qy,qz, QQQ, J);
               Y(qx,qy,qz,e) = kernels::Det<3>(J);
            }
         }
      }
   }
template<Operation op, QVectorLayout layout, typename Context>
RAJA_HOST_DEVICE inline void apply(Context ctx,typename ScratchType<op>::type &scratch,
 int e,int NE,const Real_type *B,const Real_type *G,const Real_type *X,Real_type *Y) {
 if constexpr(op==Operation::Values) applyValues<layout>(ctx,scratch,e,NE,B,G,X,Y);
 else if constexpr(op==Operation::Derivatives) applyDerivatives<layout>(ctx,scratch,e,NE,B,G,X,Y);
 else applyDeterminants<layout>(ctx,scratch,e,NE,B,G,X,Y);
}
RAJA_HOST_DEVICE constexpr Index_type outputIndex(QVectorLayout layout,Index_type e,
 Index_type q,Index_type c,Index_type d,Index_type derivatives) {
 return layout==QVectorLayout::byNODES ? q+NQ*(c+VDIM*(d+derivatives*e))
 : c+VDIM*(d+derivatives*(q+NQ*e));
}
}}}
#endif
