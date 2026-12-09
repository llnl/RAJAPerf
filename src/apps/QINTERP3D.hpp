// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#ifndef RAJAPerf_Apps_QINTERP3D_HPP
#define RAJAPerf_Apps_QINTERP3D_HPP
#include "QINTERP3D-Kernels.hpp"
#include "common/KernelBase.hpp"
namespace rajaperf { namespace apps {
/** Standalone MFEM Q2 hex -> four-point quadrature interpolation.
 * Values and reference derivatives expose both QVectorLayout output orders;
 * determinant output is scalar. Size counts 27 scalar nodal DOFs per element.
 */
class QINTERP3D : public KernelBase {
public:
 QINTERP3D(KernelID,const RunParams&,qinterp::Operation);
 ~QINTERP3D() override;
 void setSize(Index_type,Index_type) override;
 void setUp(VariantID,size_t) override;
 void updateChecksum(VariantID,size_t) override;
 void tearDown(VariantID,size_t) override;
 void defineSeqVariantTunings() override;
 void defineHipVariantTunings() override;
 template<qinterp::Operation op,qinterp::QVectorLayout layout> void runSeq(VariantID);
 template<qinterp::Operation op,qinterp::QVectorLayout layout> void runHip(VariantID);
private:
 qinterp::Operation m_op;
 qinterp::QVectorLayout m_layout=qinterp::QVectorLayout::byNODES;
 Index_type m_NE,m_output_size;
 Real_ptr m_B=nullptr,m_G=nullptr,m_X=nullptr,m_Y=nullptr;
};
class QINTERP3D_VALUES : public QINTERP3D {
public: explicit QINTERP3D_VALUES(const RunParams &p):QINTERP3D(Apps_QINTERP3D_VALUES,p,qinterp::Operation::Values){}
};
class QINTERP3D_DERIVATIVES : public QINTERP3D {
public: explicit QINTERP3D_DERIVATIVES(const RunParams &p):QINTERP3D(Apps_QINTERP3D_DERIVATIVES,p,qinterp::Operation::Derivatives){}
};
class QINTERP3D_DET : public QINTERP3D {
public: explicit QINTERP3D_DET(const RunParams &p):QINTERP3D(Apps_QINTERP3D_DET,p,qinterp::Operation::Determinants){}
};
}}
#endif
