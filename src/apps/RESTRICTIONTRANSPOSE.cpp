// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#include "RESTRICTIONTRANSPOSE.hpp"
#include "MFEMKernelData.hpp"
#include "common/DataUtils.hpp"
namespace rajaperf { namespace apps {
RESTRICTIONTRANSPOSE::RESTRICTIONTRANSPOSE(const RunParams &p):KernelBase(Apps_RESTRICTIONTRANSPOSE,p) {
 setDefaultProblemSize(8000*27);setDefaultReps(20);
 setSize(p.getTargetSize(getDefaultProblemSize()),p.getReps(getDefaultReps()));
 setChecksumConsistency(ChecksumConsistency::Consistent);setChecksumTolerance(ChecksumTolerance::normal);
 setComplexity(Complexity::N);setMaxPerfectLoopDimensions(1);setProblemDimensionality(1);setUsesFeature(Forall);addVariantTunings();
}
RESTRICTIONTRANSPOSE::~RESTRICTIONTRANSPOSE(){}
void RESTRICTIONTRANSPOSE::setSize(Index_type target,Index_type reps) {
 m_NE=std::max(Index_type(1),(target+13)/27);mfemdata::CSR csr(m_NE);m_ndofs=csr.ndofs;
 setActualProblemSize(27*m_NE);setRunReps(reps);setItsPerRep(m_ndofs);setKernelsPerRep(1);
 setBytesAllocatedPerRep(sizeof(Real_type)*(81*m_NE+3*m_ndofs)+sizeof(Int_type)*(m_ndofs+1+27*m_NE));
 setBytesReadPerRep(sizeof(Real_type)*81*m_NE+sizeof(Int_type)*(2*m_ndofs+81*m_NE));
 setBytesWrittenPerRep(sizeof(Real_type)*3*m_ndofs);setBytesModifyWrittenPerRep(0);setBytesAtomicModifyWrittenPerRep(0);
 setFLOPsPerRep(81*m_NE);
}
void RESTRICTIONTRANSPOSE::setUp(VariantID vid,size_t tune) {
 mfemdata::CSR csr(m_NE);m_add=tune>=2;m_byvdim=(tune%2)==1;
 {auto off=allocAndInitDataConstForInit(m_offsets,m_ndofs+1,Int_type(0),vid);
  auto ind=allocAndInitDataConstForInit(m_indices,27*m_NE,Int_type(0),vid);
  std::copy(csr.offsets.begin(),csr.offsets.end(),m_offsets);std::copy(csr.indices.begin(),csr.indices.end(),m_indices);}
 {auto x=allocAndInitDataConstForInit(m_X,81*m_NE,Real_type(0),vid);mfemdata::restrictionVector(m_NE,m_X);}
 allocAndInitDataConst(m_Y,3*m_ndofs,Real_type(0),vid);
 setBytesWrittenPerRep(m_add?0:sizeof(Real_type)*3*m_ndofs);
 setBytesModifyWrittenPerRep(m_add?sizeof(Real_type)*3*m_ndofs:0);
 setFLOPsPerRep(81*m_NE+(m_add?3*m_ndofs:0));
}
void RESTRICTIONTRANSPOSE::updateChecksum(VariantID vid,size_t) {
 std::vector<Real_type> actual(3*m_ndofs),canonical(3*m_ndofs);
 copyData(DataSpace::Host,actual.data(),getDataSpace(vid),m_Y,Index_type(3*m_ndofs));
 for(Index_type c=0;c<3;++c) for(Index_type i=0;i<m_ndofs;++i)
  canonical[i+m_ndofs*c]=actual[m_byvdim?c+3*i:i+m_ndofs*c]/(m_add?getRunReps():1);
 addToChecksum(DataSpace::Host,canonical.data(),3*m_ndofs);
}
void RESTRICTIONTRANSPOSE::tearDown(VariantID vid,size_t) {
 deallocData(m_offsets,vid);deallocData(m_indices,vid);deallocData(m_X,vid);deallocData(m_Y,vid);
}
}}
