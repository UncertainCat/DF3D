#pragma once
#include "management_data.h"
#include "mirror_generated.h"
#include <cstdint>
#include <string>
namespace df3d_session {
struct PetitionInfo {
 int32_t id=-1,guildhallValue=0,grandGuildhallValue=0;
 uint64_t receipt=0,revision=0;
 bool canReview=false,canRespond=false,canClose=false,hasAgreement=false;
 std::string reason;
 df3d_management::AgreementInfo agreement;
};
flatbuffers::Offset<df3d::mirror::PetitionReviewState> serializePetition(flatbuffers::FlatBufferBuilder& b,const PetitionInfo& info);
}
