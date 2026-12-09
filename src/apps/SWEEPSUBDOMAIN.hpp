// Copyright (c) Lawrence Livermore National Security, LLC and RAJA/Kripke contributors.
// Derived from Kripke; see KRIPKE-Kernels.md for attribution and scope.
// SPDX-License-Identifier: BSD-3-Clause
#ifndef RAJAPerf_Apps_SWEEPSUBDOMAIN_HPP
#define RAJAPerf_Apps_SWEEPSUBDOMAIN_HPP
#include "KRIPKE-Kernels.hpp"
#include "common/KernelBase.hpp"
namespace rajaperf { namespace apps {
class SWEEPSUBDOMAIN : public KernelBase {
public:
 explicit SWEEPSUBDOMAIN(const RunParams&);
 ~SWEEPSUBDOMAIN() override = default;
 void setSize(Index_type,Index_type) override;
 void setUp(VariantID,size_t) override;
 void updateChecksum(VariantID,size_t) override;
 void tearDown(VariantID,size_t) override;
 void defineSeqVariantTunings() override;
 void defineHipVariantTunings() override;
 void runSeq(VariantID);
 void runHip(VariantID);
private:
 transport::SweepData m_a{};
 Real_ptr m_input=nullptr,m_output=nullptr;
 Int_ptr m_indices=nullptr;
 Index_type m_input_len=0,m_output_len=0,m_index_len=0,m_nmix=0;
};
}}
#endif
