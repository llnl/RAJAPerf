// Copyright (c) Lawrence Livermore National Security, LLC and RAJA/Kripke contributors.
// Derived from Kripke; see KRIPKE-Kernels.md for attribution and scope.
// SPDX-License-Identifier: BSD-3-Clause
#include "SWEEPSUBDOMAIN.hpp"
#include "common/DataUtils.hpp"
#include <cmath>
namespace rajaperf { namespace apps {
SWEEPSUBDOMAIN::SWEEPSUBDOMAIN(const RunParams&p):KernelBase(Apps_SWEEPSUBDOMAIN,p) {
 m_a.nd=p.getLtimesNumD();m_a.ng=p.getLtimesNumG();
 setDefaultProblemSize(57344);setDefaultReps(20);setSize(p.getTargetSize(getDefaultProblemSize()),p.getReps(getDefaultReps()));
 setChecksumConsistency(ChecksumConsistency::Consistent);setChecksumTolerance(ChecksumTolerance::normal);
 setComplexity(Complexity::N);setProblemDimensionality(3);setMaxPerfectLoopDimensions(2);setUsesFeature(Kernel);addVariantTunings();
}
void SWEEPSUBDOMAIN::setSize(Index_type target,Index_type reps) {
 Index_type side=std::max(Index_type(1),Index_type(std::llround(std::cbrt(double(target)/112))));
 auto &a=m_a;a.ni=7*side;a.nj=4*side;a.nk=4*side;
 Index_type nz=a.ni*a.nj*a.nk,nflux=a.nd*a.ng*nz,nface=a.nd*a.ng*(a.ni*a.nj+a.ni*a.nk+a.nj*a.nk);
 m_input_len=3*a.nd+a.ni+a.nj+a.nk+a.ng*nz+nflux;m_output_len=nflux+nface;
 setActualProblemSize(nz);setRunReps(reps);setItsPerRep(nflux);setKernelsPerRep(1);
 setBytesAllocatedPerRep(sizeof(Real_type)*(m_input_len+m_output_len));
 setBytesReadPerRep(sizeof(Real_type)*8*nflux);setBytesWrittenPerRep(sizeof(Real_type)*nflux);
 setBytesModifyWrittenPerRep(sizeof(Real_type)*3*nflux);setBytesAtomicModifyWrittenPerRep(0);setFLOPsPerRep(22*nflux);
}
void SWEEPSUBDOMAIN::setUp(VariantID vid,size_t) {
 auto &a=m_a;Index_type nz=a.ni*a.nj*a.nk;
 {auto in=allocAndInitDataConstForInit(m_input,m_input_len,Real_type(0),vid);
  Index_type o=0;
  for(int c=0;c<3;++c)for(Index_type d=0;d<a.nd;++d)m_input[o++]=.2+.6*double((d*7+c*11)%29)/29;
  for(int c=0;c<3;++c)for(Index_type i=0;i<(c==0?a.ni:c==1?a.nj:a.nk);++i)m_input[o++]=.8+.01*(i%17);
  for(Index_type i=0;i<a.ng*nz;++i)m_input[o++]=.1+.001*(i%31);
  for(Index_type i=0;i<a.nd*a.ng*nz;++i)m_input[o++]=.3+.001*(i%127);
 }
 {auto out=allocAndInitDataConstForInit(m_output,m_output_len,Real_type(0),vid);
  for(Index_type i=a.nd*a.ng*nz;i<m_output_len;++i)m_output[i]=.05+.0001*(i%43);
 }
 Index_type o=0;a.xc=m_input+o;o+=a.nd;a.yc=m_input+o;o+=a.nd;a.zc=m_input+o;o+=a.nd;
 a.dx=m_input+o;o+=a.ni;a.dy=m_input+o;o+=a.nj;a.dz=m_input+o;o+=a.nk;a.sigt=m_input+o;o+=a.ng*nz;a.rhs=m_input+o;
 o=0;a.psi=m_output;o+=a.nd*a.ng*nz;a.lf=m_output+o;o+=a.nd*a.ng*a.nj*a.nk;a.fr=m_output+o;o+=a.nd*a.ng*a.ni*a.nk;a.bo=m_output+o;
}
void SWEEPSUBDOMAIN::updateChecksum(VariantID vid,size_t) {addToChecksum(m_output,m_output_len,vid);}
void SWEEPSUBDOMAIN::tearDown(VariantID vid,size_t) {deallocData(m_input,vid);deallocData(m_output,vid);}
}}
