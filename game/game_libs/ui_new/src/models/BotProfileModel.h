#pragma once

#include <RmlUi/Core/Types.h>
#include "framework/BaseMenuObserver.h"

class BotProfileModel : private BaseMenuObserver
{
public:
	struct ProfileData
	{
		size_t index = 0;
		Rml::String profileName;
		Rml::String skin;
		Rml::String playerName;
	};

	explicit BotProfileModel(BaseMenu* parentMenu);

	void RefreshProfiles();
	size_t Count() const;
	const ProfileData* GetProfile(size_t index) const;

protected:
	bool SetUpDataModelBindings(Rml::DataModelConstructor& constructor) override;

private:
	std::vector<ProfileData> m_BotProfiles;
};
