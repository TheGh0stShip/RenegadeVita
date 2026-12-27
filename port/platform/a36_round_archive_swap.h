#pragma once

#include "a31_client_connect_boundary.h"
#include "vita/a35_level_load_status.h"
#include "ffactorylist.h"
#include "mixfile.h"
#include <memory>
#include <utility>

// Publish the next provider only after the old world's owners are gone.
struct A36RoundArchiveSwap {
	FileFactoryListClass *FactoryList;
	std::unique_ptr<MixFileFactoryClass> *CurrentFactory;
	std::unique_ptr<MixFileFactoryClass> *NextFactory;
	const char *NextArchive;
	A31ClientConnect *DirectClient;
	bool SwapArchive;
	std::unique_ptr<MixFileFactoryClass> *CurrentGlacierSupplement;
	std::unique_ptr<MixFileFactoryClass> *NextGlacierSupplement;
	bool SwapGlacierSupplement;
};

inline bool Commit_Round_Archive_Swap_After_Core_Shutdown(void *opaque)
{
	A36RoundArchiveSwap *swap = static_cast<A36RoundArchiveSwap *>(opaque);
	if (swap == NULL || swap->FactoryList == NULL || swap->CurrentFactory == NULL ||
		swap->NextFactory == NULL || swap->NextArchive == NULL ||
		(swap->SwapGlacierSupplement && (swap->CurrentGlacierSupplement == NULL ||
		 swap->NextGlacierSupplement == NULL))) {
		A35_Level_Load_Record_Failure(A35_LOAD_RESOURCE_PROVIDER_FAILED);
		return false;
	}
	if (swap->DirectClient != NULL &&
		!swap->DirectClient->Commit_Round_Resources_After_Core_Shutdown()) return false;
	if (swap->SwapArchive) {
		if (*swap->CurrentFactory) {
			swap->FactoryList->Remove_FileFactory(swap->CurrentFactory->get());
		}
		*swap->CurrentFactory = std::move(*swap->NextFactory);
		if (*swap->CurrentFactory) {
			swap->FactoryList->Add_FileFactory(swap->CurrentFactory->get(), swap->NextArchive);
		}
	}
	if (swap->SwapGlacierSupplement) {
		if (*swap->CurrentGlacierSupplement) {
			swap->FactoryList->Remove_FileFactory(swap->CurrentGlacierSupplement->get());
		}
		*swap->CurrentGlacierSupplement = std::move(*swap->NextGlacierSupplement);
		if (*swap->CurrentGlacierSupplement) {
			swap->FactoryList->Add_FileFactory(swap->CurrentGlacierSupplement->get(),
				"M02.mix Glacier retail texture fallback");
		}
	}
	return true;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
