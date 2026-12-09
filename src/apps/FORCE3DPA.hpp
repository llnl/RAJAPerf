//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

#ifndef RAJAPerf_Apps_FORCE3DPA_HPP
#define RAJAPerf_Apps_FORCE3DPA_HPP
#include "FORCE3DPA-Kernels.hpp"
#include "common/KernelBase.hpp"
namespace rajaperf {
namespace apps {
class FORCE3DPA : public KernelBase {
public:
  explicit FORCE3DPA(const RunParams &params);
  ~FORCE3DPA();
  void setSize(Index_type target_size, Index_type target_reps);
  void setUp(VariantID vid, size_t tune_idx);
  void updateChecksum(VariantID vid, size_t tune_idx);
  void tearDown(VariantID vid, size_t tune_idx);
  void defineSeqVariantTunings();
  void defineHipVariantTunings();
  void runSeqVariant(VariantID vid);
  void runHipVariant(VariantID vid);

protected:
  FORCE3DPA(const RunParams &params, bool transpose);

private:
  bool m_transpose;
  Index_type m_NE, m_input_size, m_output_size;
  Real_ptr m_BL = nullptr, m_BH = nullptr, m_GH = nullptr;
  Real_ptr m_S = nullptr, m_X = nullptr, m_Y = nullptr;
};
class FORCE3DPA_TRANSPOSE : public FORCE3DPA {
public:
  explicit FORCE3DPA_TRANSPOSE(const RunParams &params)
      : FORCE3DPA(params, true) {}
};
} // namespace apps
} // namespace rajaperf
#endif
