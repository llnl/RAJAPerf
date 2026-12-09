// Copyright (c) Lawrence Livermore National Security, LLC and RAJA/Kripke contributors.
// Derived from Kripke; see KRIPKE-Kernels.md for attribution and scope.
// SPDX-License-Identifier: BSD-3-Clause
#ifndef RAJAPerf_Apps_SCATTERING_HPP
#define RAJAPerf_Apps_SCATTERING_HPP
#include "KRIPKE-Kernels.hpp"
#include "common/KernelBase.hpp"
namespace rajaperf { namespace apps {
class SCATTERING : public KernelBase {
public:
 explicit SCATTERING(const RunParams&);
 ~SCATTERING() override = default;
 void setSize(Index_type,Index_type) override;
 void setUp(VariantID,size_t) override;
 void updateChecksum(VariantID,size_t) override;
 void tearDown(VariantID,size_t) override;
 void defineSeqVariantTunings() override;
 void defineHipVariantTunings() override;
 void runSeq(VariantID);
 void runHip(VariantID);
private:
 transport::ScatterData m_a{};
 Real_ptr m_input=nullptr,m_output=nullptr;
 Int_ptr m_indices=nullptr;
 Index_type m_input_len=0,m_output_len=0,m_index_len=0,m_nmix=0;
};
}}
#endif
