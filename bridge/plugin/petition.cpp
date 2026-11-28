#include "petition.h"
namespace df3d_session {
flatbuffers::Offset<df3d::mirror::PetitionReviewState> serializePetition(flatbuffers::FlatBufferBuilder& b,const PetitionInfo& p) {
 namespace m=df3d::mirror;flatbuffers::Offset<m::AgreementInfo> agreement;
 if(p.hasAgreement){const auto& a=p.agreement;std::vector<flatbuffers::Offset<m::AgreementDetail>> ds;std::vector<flatbuffers::Offset<m::AgreementParty>> ps;
 for(const auto& d:a.details)ds.push_back(m::CreateAgreementDetail(b,d.id,d.kind,d.siteId,d.year,d.yearTick,d.applicantParty,d.governmentParty,d.locationType,d.tier,d.profession,d.deityType,d.deityId,b.CreateString(d.description)));
 for(const auto& q:a.parties)ps.push_back(m::CreateAgreementParty(b,q.id,b.CreateVector(q.entityIds),b.CreateVector(q.histfigIds),b.CreateString(q.name)));
 agreement=m::CreateAgreementInfo(b,a.id,m::AgreementStatus(a.status),a.notApproved,a.concluded,a.continuing,b.CreateVector(ds),b.CreateVector(ps),b.CreateString(a.summary),a.complete,b.CreateString(a.reason));}
 return m::CreatePetitionReviewState(b,p.id,p.receipt,p.canReview,p.canRespond,p.canClose,b.CreateString(p.reason),agreement,p.guildhallValue,p.grandGuildhallValue);
}
}
