// Copyright (c) Lawrence Livermore National Security, LLC and RAJA Developers.
// SPDX-License-Identifier: BSD-3-Clause
#include "QINTERP3D.hpp"
#include "MFEMKernelData.hpp"
#include "common/DataUtils.hpp"
namespace rajaperf { namespace apps {
QINTERP3D::QINTERP3D(KernelID id,const RunParams &p,qinterp::Operation op):KernelBase(id,p),m_op(op) {
 setDefaultProblemSize(8000*27);setDefaultReps(20);
 setSize(p.getTargetSize(getDefaultProblemSize()),p.getReps(getDefaultReps()));
 setChecksumConsistency(ChecksumConsistency::Consistent);setChecksumTolerance(ChecksumTolerance::normal);
 setComplexity(Complexity::N);setMaxPerfectLoopDimensions(1);setProblemDimensionality(3);setUsesFeature(Launch);
 addVariantTunings();
}
QINTERP3D::~QINTERP3D(){}
void QINTERP3D::setSize(Index_type target,Index_type reps) {
 m_NE=std::max(Index_type(1),(target+13)/27);
 m_output_size=64*m_NE*(m_op==qinterp::Operation::Determinants?1:m_op==qinterp::Operation::Values?3:9);
 setActualProblemSize(27*m_NE);setRunReps(reps);setItsPerRep(m_NE);setKernelsPerRep(1);
 setBytesAllocatedPerRep(sizeof(Real_type)*(24+81*m_NE+m_output_size));
 setBytesReadPerRep(sizeof(Real_type)*(81*m_NE+(m_op==qinterp::Operation::Values?12:24)*m_NE));
 setBytesWrittenPerRep(sizeof(Real_type)*m_output_size);setBytesModifyWrittenPerRep(0);setBytesAtomicModifyWrittenPerRep(0);
 // Tensor contractions, with each multiply/add counted as two FLOPs.
 setFLOPsPerRep(m_NE*(m_op==qinterp::Operation::Values?2664:m_op==qinterp::Operation::Derivatives?7344:8240));
}
void QINTERP3D::setUp(VariantID vid,size_t) {
 {auto b=allocAndInitDataConstForInit(m_B,12,Real_type(0),vid);
  auto g=allocAndInitDataConstForInit(m_G,12,Real_type(0),vid);mfemdata::basis(m_B,m_G);}
 {auto x=allocAndInitDataConstForInit(m_X,81*m_NE,Real_type(0),vid);mfemdata::elementVector(m_NE,m_X);}
 allocAndInitDataConst(m_Y,m_output_size,Real_type(0),vid);
}
void QINTERP3D::updateChecksum(VariantID vid,size_t) {
 std::vector<Real_type> actual(m_output_size),canonical(m_output_size);
 copyData(DataSpace::Host,actual.data(),getDataSpace(vid),m_Y,m_output_size);
 if(m_op==qinterp::Operation::Determinants) canonical=actual;
 else {
  Index_type derivatives=m_op==qinterp::Operation::Derivatives?3:1;
  for(Index_type e=0;e<m_NE;++e) for(Index_type d=0;d<derivatives;++d) for(Index_type c=0;c<3;++c) for(Index_type q=0;q<64;++q)
   canonical[qinterp::outputIndex(qinterp::QVectorLayout::byNODES,e,q,c,d,derivatives)]=actual[qinterp::outputIndex(m_layout,e,q,c,d,derivatives)];
 }
 addToChecksum(DataSpace::Host,canonical.data(),m_output_size);
}
void QINTERP3D::tearDown(VariantID vid,size_t) {
 for(Real_ptr *p:{&m_B,&m_G,&m_X,&m_Y}) deallocData(*p,vid);
}
}}
