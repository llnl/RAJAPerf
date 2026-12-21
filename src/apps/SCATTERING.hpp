//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//
// Copyright (c) Lawrence Livermore National Security, LLC and other
// RAJA Project Developers. See top-level LICENSE and COPYRIGHT
// files for dates and other details. No copyright assignment is required
// to contribute to RAJA Performance Suite.
//
// SPDX-License-Identifier: (BSD-3-Clause)
//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~//

///
/// Scattering source accumulation from a discrete ordinates (Sn) transport
/// solver: phi_out(m, g, z) += sigma_s(mat(z), n(m), g, g') * phi(m, g', z),
/// with the cross section mixed over the materials present in zone z.
///
/// Based on Kripke's Kernel::scattering (ZGD layout).
/// Reference implementation - Kripke
/// https://github.com/LLNL/Kripke/blob/develop/src/Kripke/Kernel/Scattering.cpp
///
/// for (Index_type z = 0; z < num_z; ++z) {
///   for (Index_type g = 0; g < num_gd; ++g) {
///     for (Index_type gp = 0; gp < num_gs; ++gp) {
///       for (Index_type m = 0; m < num_m; ++m) {
///         Int_type n = moment_legendre[m];
///         Real_type sigma = 0.0;
///         for (Int_type mix = mix_start[z]; mix < mix_start[z] + mix_count[z]; ++mix) {
///           sigma += sigs(material[mix], n, g, gp) * fraction[mix];
///         }
///         phi_out(z, g, m) += sigma * phi(z, gp, m);
///       }
///     }
///   }
/// }
///

#ifndef RAJAPerf_Apps_SCATTERING_HPP
#define RAJAPerf_Apps_SCATTERING_HPP

#define SCATTERING_DATA_SETUP                                                  \
  const Index_type num_z = m_num_z;                                            \
  const Index_type num_m = m_num_m;                                            \
  const Index_type num_gs = m_num_gs;                                          \
  const Index_type num_gd = m_num_gd;                                          \
  const Index_type num_groups = m_num_groups;                                  \
  const Index_type num_legendre = m_num_legendre;                              \
  const Int_type lower_src = 0;                                                \
  const Int_type lower_dst = 0;                                                \
  Int_ptr moment_legendre = m_moment_legendre;                                 \
  Int_ptr mix_start = m_mix_start;                                             \
  Int_ptr mix_count = m_mix_count;                                             \
  Int_ptr material = m_material;                                               \
  Real_ptr sigs = m_sigs;                                                      \
  Real_ptr fraction = m_fraction;                                              \
  Real_ptr phi = m_phi;                                                        \
  Real_ptr phi_out = m_phi_out;                                                \
  RAJA_UNUSED_VAR(num_gs);                                                     \
  RAJA_UNUSED_VAR(num_gd);

#define SCATTERING_BODY                                                        \
  const Int_type n = moment_legendre[m];                                       \
  const Int_type mix_begin = mix_start[z];                                     \
  const Int_type mix_end = mix_begin + mix_count[z];                           \
  Real_type sigma = 0.0;                                                       \
  for (Int_type mix = mix_begin; mix < mix_end; ++mix) {                       \
    const Index_type idx = (gp + lower_src) +                                  \
        num_groups * ((g + lower_dst) +                                        \
                      num_groups * (n + num_legendre * material[mix]));        \
    sigma += sigs[idx] * fraction[mix];                                        \
  }                                                                            \
  phi_out[m + num_m * (g + num_gd * z)] +=                                     \
      sigma * phi[m + num_m * (gp + num_gs * z)];

#include "common/KernelBase.hpp"

#include "RAJA/RAJA.hpp"

namespace rajaperf {
class RunParams;

namespace apps {

class SCATTERING : public KernelBase {
public:
  SCATTERING(const RunParams &params);

  ~SCATTERING();

  void setSize(Index_type target_size, Index_type target_reps);
  void setUp(VariantID vid, size_t tune_idx);
  void updateChecksum(VariantID vid, size_t tune_idx);
  void tearDown(VariantID vid, size_t tune_idx);

  void defineSeqVariantTunings();
  void defineOpenMPVariantTunings();
  void defineOpenMPTargetVariantTunings();
  void defineCudaVariantTunings();
  void defineHipVariantTunings();
  void defineSyclVariantTunings();

  void runSeqVariant(VariantID vid);
  void runOpenMPVariant(VariantID vid);
  void runOpenMPTargetVariant(VariantID vid);
  void runCudaVariant(VariantID vid);
  void runHipVariant(VariantID vid);
  void runSyclVariant(VariantID vid);

private:
  // One block per (moment, destination group); threads stride over zones.
  static const size_t default_gpu_block_size = 1024;

  Index_type m_num_z;
  Index_type m_num_m;
  Index_type m_num_gs;
  Index_type m_num_gd;
  Index_type m_num_groups;
  Index_type m_num_legendre;
  Index_type m_num_mix;

  Index_type m_sigs_len;
  Index_type m_phi_len;
  Index_type m_phi_out_len;

  Int_ptr m_moment_legendre;
  Int_ptr m_mix_start;
  Int_ptr m_mix_count;
  Int_ptr m_material;
  Real_ptr m_sigs;
  Real_ptr m_fraction;
  Real_ptr m_phi;
  Real_ptr m_phi_out;
};

} // end namespace apps
} // end namespace rajaperf

#endif // closing endif for header file include guard
