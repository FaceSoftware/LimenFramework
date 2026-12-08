// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Net/Serialization/FastArraySerializer.h"


/**
 * @brief Specializes TStructOpsTypeTraits for a replicated struct type to enable its net delta serializer.
 * @param ReplicatedArrayType The struct type to specialize the traits for.
 */
#define DECLARE_STRUCT_OPS_TYPE_TRAITS(ReplicatedArrayType) \
	template<> \
	struct TStructOpsTypeTraits<ReplicatedArrayType> : public TStructOpsTypeTraitsBase2<ReplicatedArrayType> \
	{ \
		enum  \
		{ \
			WithNetDeltaSerializer = true, \
	   }; \
	};
