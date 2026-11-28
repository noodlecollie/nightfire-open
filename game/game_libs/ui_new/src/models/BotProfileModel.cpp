#include "models/BotProfileModel.h"
#include "framework/DataModelConstructorHelper.h"
#include "udll_int.h"

static constexpr const char* const NAME_BOT_PROFILES = "botProfiles";

static constexpr const char* const PROP_PROFILE_INDEX = "profileIndex";
static constexpr const char* const PROP_PROFILE_NAME = "profileName";
static constexpr const char* const PROP_SKIN = "skin";
static constexpr const char* const PROP_PLAYER_NAME = "playerName";

BotProfileModel::BotProfileModel(BaseMenu* parentMenu) :
	BaseMenuObserver(parentMenu)
{
}

void BotProfileModel::RefreshProfiles()
{
	m_BotProfiles.clear();

	size_t botCount = gEngfuncs.BotProfiles_Count();
	m_BotProfiles.reserve(botCount);

	for ( size_t index = 0; index < botCount; ++index )
	{
		const char* profileName = gEngfuncs.BotProfiles_GetProfileName(index);
		const char* skin = gEngfuncs.BotProfiles_GetSkin(index);
		const char* playerName = gEngfuncs.BotProfiles_GetPlayerName(index);

		ProfileData profile;

		profile.index = index;
		profile.profileName = profileName ? profileName : "";
		profile.skin = skin ? skin : "";
		profile.playerName = playerName ? playerName : "";

		m_BotProfiles.push_back(std::move(profile));
	}

	DirtyVariable(NAME_BOT_PROFILES);
}

size_t BotProfileModel::Count() const
{
	return m_BotProfiles.size();
}

const BotProfileModel::ProfileData* BotProfileModel::GetProfile(size_t index) const
{
	return index < m_BotProfiles.size() ? &m_BotProfiles[index] : nullptr;
}

bool BotProfileModel::SetUpDataModelBindings(Rml::DataModelConstructor& constructor)
{
	DataModelConstructorHelper helper(constructor);

	bool profileDataRegistered = helper.RegisterStructIdempotent<ProfileData>(
		[](Rml::StructHandle<ProfileData>& handle)
		{
			return handle.RegisterMember(PROP_PROFILE_INDEX, &ProfileData::index) &&
				handle.RegisterMember(PROP_PROFILE_NAME, &ProfileData::profileName) &&
				handle.RegisterMember(PROP_SKIN, &ProfileData::skin) &&
				handle.RegisterMember(PROP_PLAYER_NAME, &ProfileData::playerName);
		}
	);

	if ( !profileDataRegistered )
	{
		return false;
	}

	if ( !helper.RegisterArrayIdempotent<std::vector<ProfileData>>() )
	{
		return false;
	}

	if ( !constructor.Bind(NAME_BOT_PROFILES, &m_BotProfiles) )
	{
		return false;
	}

	return true;
}
