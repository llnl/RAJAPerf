// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#ifndef RAJAPerf_Apps_RESTRICTIONTRANSPOSE_HPP
#define RAJAPerf_Apps_RESTRICTIONTRANSPOSE_HPP
#include "RESTRICTIONTRANSPOSE-Kernels.hpp"
#include "common/KernelBase.hpp"
namespace rajaperf { namespace apps {
/** Deterministic signed CSR gather from element vectors to global DOFs.
 * Q2 structured hex topology; four output-layout/overwrite/add tunings.
 * Size counts 27 scalar element-local DOFs per element.
 */
class RESTRICTIONTRANSPOSE : public KernelBase {
public:
 explicit RESTRICTIONTRANSPOSE(const RunParams&);
 ~RESTRICTIONTRANSPOSE() override;
 void setSize(Index_type,Index_type) override;
 void setUp(VariantID,size_t) override;
 void updateChecksum(VariantID,size_t) override;
 void tearDown(VariantID,size_t) override;
 void defineSeqVariantTunings() override;
 void defineHipVariantTunings() override;
 template<bool ADD,bool byvdim> void runSeq(VariantID);
 template<bool ADD,bool byvdim> void runHip(VariantID);
private:
 Index_type m_NE,m_ndofs;
 Int_ptr m_offsets=nullptr,m_indices=nullptr;
 Real_ptr m_X=nullptr,m_Y=nullptr;
 bool m_add=false,m_byvdim=false;
};
}}
#endif
