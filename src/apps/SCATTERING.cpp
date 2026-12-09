// Copyright (c) Lawrence Livermore National Security, LLC and RAJA/Kripke contributors.
// Derived from Kripke; see KRIPKE-Kernels.md for attribution and scope.
// SPDX-License-Identifier: BSD-3-Clause
#include "SCATTERING.hpp"
#include "common/DataUtils.hpp"
#include <cmath>
namespace rajaperf { namespace apps {
SCATTERING::SCATTERING(const RunParams&p):KernelBase(Apps_SCATTERING,p) {
 m_a.nm=p.getLtimesNumM();m_a.gs=m_a.gd=m_a.global_groups=p.getLtimesNumG();m_a.nleg=Index_type(std::ceil(std::sqrt(double(m_a.nm))));
 setDefaultProblemSize(57344);setDefaultReps(20);setSize(p.getTargetSize(getDefaultProblemSize()),p.getReps(getDefaultReps()));
 setChecksumConsistency(ChecksumConsistency::Consistent);setChecksumTolerance(ChecksumTolerance::normal);
 setComplexity(Complexity::N);setProblemDimensionality(4);setMaxPerfectLoopDimensions(3);setUsesFeature(Kernel);addVariantTunings();
}
void SCATTERING::setSize(Index_type target,Index_type reps) {
 auto &a=m_a;a.nz=std::max(Index_type(1),target);m_nmix=0;
 for(Index_type z=0;z<a.nz;++z)m_nmix+=1+z%3;
 m_input_len=3*a.nleg*a.global_groups*a.global_groups+m_nmix+a.nm*a.gs*a.nz;
 m_index_len=a.nm+2*a.nz+m_nmix;m_output_len=a.nm*a.gd*a.nz;
 Index_type it=a.nm*a.gd*a.gs*a.nz,mi=a.nm*a.gd*a.gs*m_nmix;
 setActualProblemSize(a.nz);setRunReps(reps);setItsPerRep(it);setKernelsPerRep(1);
 setBytesAllocatedPerRep(sizeof(Real_type)*(m_input_len+m_output_len)+sizeof(Int_type)*m_index_len);
 setBytesReadPerRep(sizeof(Real_type)*(it+2*mi)+sizeof(Int_type)*(3*it+mi));setBytesWrittenPerRep(0);
 setBytesModifyWrittenPerRep(sizeof(Real_type)*it);setBytesAtomicModifyWrittenPerRep(0);setFLOPsPerRep(2*(it+mi));
}
void SCATTERING::setUp(VariantID vid,size_t) {
 auto &a=m_a;Index_type ns=3*a.nleg*a.global_groups*a.global_groups;
 {auto ix=allocAndInitDataConstForInit(m_indices,m_index_len,Int_type(0),vid);
  for(Index_type m=0;m<a.nm;++m)m_indices[m]=Int_type(std::sqrt(double(m)));
  Index_type pos=0;
  for(Index_type z=0;z<a.nz;++z){m_indices[a.nm+z]=pos;int n=1+z%3;m_indices[a.nm+a.nz+z]=n;
   for(int j=0;j<n;++j)m_indices[a.nm+2*a.nz+pos++]=(z+j)%3;}
 }
 {auto in=allocAndInitDataConstForInit(m_input,m_input_len,Real_type(0),vid);
  for(Index_type i=0;i<ns;++i)m_input[i]=.01+.0001*(i%97);
  Index_type pos=0;for(Index_type z=0;z<a.nz;++z)for(int j=0;j<1+z%3;++j)m_input[ns+pos++]=1.0/(1+z%3);
  for(Index_type i=0;i<a.nm*a.gs*a.nz;++i)m_input[ns+m_nmix+i]=.2+.001*(i%101);
 }
 allocAndInitDataConst(m_output,m_output_len,Real_type(.1),vid);
 a.moment_legendre=m_indices;a.mix_start=m_indices+a.nm;a.mix_count=m_indices+a.nm+a.nz;a.material=m_indices+a.nm+2*a.nz;
 a.sigs=m_input;a.fraction=m_input+ns;a.phi=m_input+ns+m_nmix;a.out=m_output;
}
void SCATTERING::updateChecksum(VariantID vid,size_t) {addToChecksum(m_output,m_output_len,vid);}
void SCATTERING::tearDown(VariantID vid,size_t) {deallocData(m_indices,vid);deallocData(m_input,vid);deallocData(m_output,vid);}
}}
