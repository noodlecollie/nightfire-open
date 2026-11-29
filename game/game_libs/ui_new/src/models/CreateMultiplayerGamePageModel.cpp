#include "models/CreateMultiplayerGamePageModel.h"
#include "game/Utils.h"
#include <algorithm>

static constexpr const char* const NAME_SCORE_LIMIT = "scoreLimit";
static constexpr const char* const NAME_TIME_LIMIT = "timeLimit";
static constexpr const char* const NAME_FRIENDLY_FIRE = "friendlyFire";
static constexpr const char* const NAME_SERVER_NAME = "serverName";
static constexpr const char* const NAME_GAME_MODE = "gameMode";
static constexpr const char* const NAME_MAX_PLAYERS = "maxPlayers";
static constexpr const char* const NAME_HAS_TIME_LIMIT = "hasTimeLimit";
static constexpr const char* const NAME_HAS_SCORE_LIMIT = "hasScoreLimit";
static constexpr const char* const NAME_MAPS = "maps";
static constexpr const char* const NAME_SELECTED_MAP = "selectedMap";
static constexpr const char* const NAME_NUM_BOTS_AVAILABLE = "numBotsAvailable";
static constexpr const char* const NAME_ADDED_BOTS = "addedBots";
static constexpr const char* const NAME_SELECTED_BOT_PROFILE_TO_ADD = "selectedBotProfileToAdd";
static constexpr const char* const NAME_MAX_ALLOWED_BOTS = "maxAllowedBots";

static constexpr const char* const PROP_MAP_FILE_NAME = "fileName";
static constexpr const char* const PROP_MAP_DESCRIPTION = "description";
static constexpr const char* const PROP_BOT_INDEX = "index";
static constexpr const char* const PROP_BOT_PROFILE_INDEX = "profileIndex";
static constexpr const char* const PROP_BOT_PLAYER_NAME = "playerName";

static constexpr int TIME_LIMIT_MIN = 1;
static constexpr int TIME_LIMIT_MAX = 10 * 60;
static constexpr int TIME_LIMIT_DEFAULT = 10;
static constexpr int SCORE_LIMIT_MIN = 1;
static constexpr int SCORE_LIMIT_MAX = 999;
static constexpr int SCORE_LIMIT_DEFAULT = 10;
static constexpr int MAX_PLAYERS_MIN = 4;
static constexpr int MAX_PLAYERS_MAX = 32;
static constexpr int MAX_PLAYERS_DEFAULT = 16;

CreateMultiplayerGamePageModel::CreateMultiplayerGamePageModel(BaseMenu* parentMenu) :
	BaseMenuObserver(parentMenu),
	m_CvarModel(parentMenu),
	m_BotProfileModel(parentMenu),
	m_TimeLimit(m_CvarModel, "mp_timelimit", TIME_LIMIT_DEFAULT, TIME_LIMIT_MIN, TIME_LIMIT_MAX),
	m_ScoreLimit(m_CvarModel, "mp_fraglimit", SCORE_LIMIT_DEFAULT, SCORE_LIMIT_MIN, SCORE_LIMIT_MAX),
	m_MaxPlayers(m_CvarModel, "maxplayers", MAX_PLAYERS_DEFAULT, MAX_PLAYERS_MIN, MAX_PLAYERS_MAX)
{
	m_CvarModel.AddEntry<bool>(NAME_FRIENDLY_FIRE, "mp_friendlyfire");
	m_CvarModel.AddEntry<Rml::String>(NAME_SERVER_NAME, "hostname");
}

// Maybe this will need to be made dynamic at some point later.
void CreateMultiplayerGamePageModel::ValidateAndSubmit(const Rml::String& variableName)
{
	if ( variableName == m_TimeLimit.VariableName() )
	{
		m_TimeLimit.ValidateAndSubmit();
		return;
	}

	if ( variableName == m_ScoreLimit.VariableName() )
	{
		m_ScoreLimit.ValidateAndSubmit();
		return;
	}

	if ( variableName == m_MaxPlayers.VariableName() )
	{
		m_MaxPlayers.ValidateAndSubmit();
		return;
	}
}

void CreateMultiplayerGamePageModel::SubmitAll()
{
	m_TimeLimit.ValidateAndSubmit();
	m_ScoreLimit.ValidateAndSubmit();
	m_MaxPlayers.ValidateAndSubmit();
	m_CvarModel.WriteAll();
}

void CreateMultiplayerGamePageModel::RefreshMapList()
{
	std::vector<MapListing> maps = GetMapListings();
	m_Maps.clear();
	m_Maps.reserve(maps.size());

	for ( const MapListing& listing : maps )
	{
		m_Maps.emplace_back(listing);
	}

	DirtyVariable(NAME_MAPS);

	m_SelectedMap = (!m_Maps.empty()) ? m_Maps[0].fileName : Rml::String();
	DirtyVariable(NAME_SELECTED_MAP);
}

void CreateMultiplayerGamePageModel::RefreshBotProfileList()
{
	ClearSelectedBotProfile();
	m_BotProfileModel.RefreshProfiles();
}

Rml::String CreateMultiplayerGamePageModel::SelectedMap() const
{
	return m_SelectedMap;
}

void CreateMultiplayerGamePageModel::SetSelectedMap(Rml::String selectedMap)
{
	if ( m_SelectedMap != selectedMap )
	{
		m_SelectedMap = std::move(selectedMap);
		DirtyVariable(NAME_SELECTED_MAP);
	}
}

size_t CreateMultiplayerGamePageModel::BotProfileCount() const
{
	return m_BotProfileModel.Count();
}

size_t CreateMultiplayerGamePageModel::SelectedBotProfileIndex() const
{
	return m_SelectedBotProfileToAdd;
}

void CreateMultiplayerGamePageModel::SetSelectedBotProfileIndex(size_t index)
{
	if ( index == m_SelectedBotProfileToAdd )
	{
		return;
	}

	m_SelectedBotProfileToAdd = index;
	DirtyVariable(NAME_SELECTED_BOT_PROFILE_TO_ADD);
}

void CreateMultiplayerGamePageModel::ClearSelectedBotProfile()
{
	SetSelectedBotProfileIndex(INVALID_INDEX);
}

const BotProfileModel::ProfileData* CreateMultiplayerGamePageModel::GetSelectedBotProfile() const
{
	return m_BotProfileModel.GetProfile(m_SelectedBotProfileToAdd);
}

bool CreateMultiplayerGamePageModel::AddSelectedBotProfileToGame()
{
	if ( m_SelectedBotProfileToAdd >= m_BotProfileModel.Count() || m_AddedBots.size() >= GetMaxAllowedBotsInGame() )
	{
		return false;
	}

	const BotProfileModel::ProfileData* profile = GetSelectedBotProfile();

	Rml::String strippedName = Rml::StringUtilities::StripWhitespace(profile->playerName);
	Rml::String playerName = UniqueBotPlayerName(strippedName);

	if ( playerName.empty() )
	{
		return false;
	}

	m_AddedBots.push_back(BotEntry {m_AddedBots.size(), profile->index, std::move(playerName)});
	DirtyVariable(NAME_ADDED_BOTS);
	return true;
}

bool CreateMultiplayerGamePageModel::SetUpDataModelBindings(Rml::DataModelConstructor& constructor)
{
	Rml::StructHandle<MapEntry> mapEntryType = constructor.RegisterStruct<MapEntry>();
	Rml::StructHandle<BotEntry> botEntryType = constructor.RegisterStruct<BotEntry>();

	if ( !mapEntryType || !botEntryType )
	{
		return false;
	}

	if ( !mapEntryType.RegisterMember(PROP_MAP_FILE_NAME, &MapEntry::fileName) ||
		 !mapEntryType.RegisterMember(PROP_MAP_DESCRIPTION, &MapEntry::description) )
	{
		return false;
	}

	if ( !botEntryType.RegisterMember(PROP_BOT_INDEX, &BotEntry::index) ||
		 !botEntryType.RegisterMember(PROP_BOT_PROFILE_INDEX, &BotEntry::profileIndex) ||
		 !botEntryType.RegisterMember(PROP_BOT_PLAYER_NAME, &BotEntry::playerName) )
	{
		return false;
	}

	if ( !constructor.RegisterArray<std::vector<MapEntry>>() || !constructor.Bind(NAME_MAPS, &m_Maps) )
	{
		return false;
	}

	if ( !constructor.RegisterArray<std::vector<BotEntry>>() || !constructor.Bind(NAME_ADDED_BOTS, &m_AddedBots) )
	{
		return false;
	}

	if ( !constructor.Bind(NAME_SELECTED_MAP, &m_SelectedMap) || !constructor.Bind(NAME_GAME_MODE, &m_GameMode) ||
		 !constructor.Bind(NAME_SELECTED_BOT_PROFILE_TO_ADD, &m_SelectedBotProfileToAdd) ||
		 !constructor.BindFunc(
			 NAME_MAX_ALLOWED_BOTS,
			 [this](Rml::Variant& outVar)
			 {
				 outVar = GetMaxAllowedBotsInGame();
			 }
		 ) )
	{
		return false;
	}

	if ( !m_TimeLimit.Bind(constructor, NAME_TIME_LIMIT, NAME_HAS_TIME_LIMIT) )
	{
		return false;
	}

	if ( !m_ScoreLimit.Bind(constructor, NAME_SCORE_LIMIT, NAME_HAS_SCORE_LIMIT) )
	{
		return false;
	}

	if ( !m_MaxPlayers.Bind(constructor, NAME_MAX_PLAYERS) )
	{
		return false;
	}

	return true;
}

Rml::String CreateMultiplayerGamePageModel::UniqueBotPlayerName(const Rml::String& origName) const
{
	if ( origName.empty() )
	{
		return Rml::String();
	}

	const size_t maxAllowedBots = GetMaxAllowedBotsInGame();

	for ( size_t iteration = 0; iteration < maxAllowedBots; ++iteration )
	{
		Rml::String candidateName = origName;

		if ( iteration > 0 )
		{
			const Rml::String numberString = Rml::CreateString("(%zu)", iteration);
			const size_t maxRemainderNameLength = MAX_BOT_NAME_LENGTH - numberString.length();

			if ( maxRemainderNameLength < candidateName.length() )
			{
				candidateName = candidateName.substr(maxRemainderNameLength);
			}

			candidateName += numberString;
		}

		const auto it = std::find_if(
			m_AddedBots.begin(),
			m_AddedBots.end(),
			[&candidateName](const BotEntry& entry) -> bool
			{
				return entry.playerName == candidateName;
			}
		);

		if ( it == m_AddedBots.end() )
		{
			return candidateName;
		}
	}

	return Rml::String();
}

size_t CreateMultiplayerGamePageModel::GetMaxAllowedBotsInGame() const
{
	const int maxPlayers = m_MaxPlayers.GetBufferedValue();
	return maxPlayers > 0 ? static_cast<size_t>(maxPlayers - 1) : 0;
}

CreateMultiplayerGamePageModel::ValidatorProxy::ValidatorProxy(
	CvarModel& cvarModel,
	const Rml::String& cvarName,
	int defaultValue,
	int min,
	int max
) :
	m_CvarModel(cvarModel),
	m_Min(min),
	m_Max(max)
{
	ASSERT(!cvarName.empty());

	m_Cvar = m_CvarModel.AddEntry<int>("validated_cvar_" + cvarName, cvarName);
	ASSERT(m_Cvar);

	if ( m_Max < m_Min )
	{
		std::swap(m_Min, m_Max);
	}

	m_BufferedValue = Clamp(defaultValue);
}

bool CreateMultiplayerGamePageModel::ValidatorProxy::Bind(
	Rml::DataModelConstructor& constructor,
	Rml::String bufferedValueName,
	Rml::String enabledValueName
)
{
	if ( !m_Cvar )
	{
		return false;
	}

	const bool bufferedValueResult = constructor.BindFunc(
		bufferedValueName,
		[this](Rml::Variant& outVal)
		{
			outVal = Rml::Variant(m_BufferedValue);
		},
		[this](const Rml::Variant& inVal)
		{
			m_BufferedValue = inVal.Get<int>();
		}
	);

	if ( !bufferedValueResult )
	{
		return false;
	}

	if ( !enabledValueName.empty() )
	{
		const bool enabledValueResult = constructor.BindFunc(
			enabledValueName,
			[this](Rml::Variant& outVal)
			{
				outVal = Rml::Variant(m_EnabledValue);
			},
			[this](const Rml::Variant& inVal)
			{
				m_EnabledValue = inVal.Get<bool>();
				ValidateAndSubmit();
			}
		);

		if ( !enabledValueResult )
		{
			return false;
		}
	}
	else
	{
		// Always remain enabled if we're not binding this.
		m_EnabledValue = true;
	}

	const bool changeListenerResult = m_CvarModel.SetChangeListener(
		m_Cvar->Name(),
		[this](const Rml::Variant& newVal)
		{
			const int newValue = Clamp(newVal.Get<int>());

			if ( newValue != m_BufferedValue )
			{
				m_BufferedValue = newValue;

				if ( m_ModelHandle )
				{
					m_ModelHandle.DirtyVariable(m_BufferedValueName);
				}
			}
		}
	);

	if ( !changeListenerResult )
	{
		return false;
	}

	m_ModelHandle = constructor.GetModelHandle();
	m_BufferedValueName = std::move(bufferedValueName);

	return true;
}

void CreateMultiplayerGamePageModel::ValidatorProxy::ValidateAndSubmit()
{
	const int validatedValue = Clamp(m_BufferedValue);
	const bool different = validatedValue != m_BufferedValue;
	m_BufferedValue = validatedValue;

	m_Cvar->SetValue(m_EnabledValue ? m_BufferedValue : 0);

	if ( different && m_ModelHandle )
	{
		m_ModelHandle.DirtyVariable(m_BufferedValueName);
	}
}

const Rml::String& CreateMultiplayerGamePageModel::ValidatorProxy::VariableName() const
{
	return m_BufferedValueName;
}

int CreateMultiplayerGamePageModel::ValidatorProxy::GetBufferedValue() const
{
	return m_BufferedValue;
}

int CreateMultiplayerGamePageModel::ValidatorProxy::Clamp(int value) const
{
	return std::max(m_Min, std::min(value, m_Max));
}
