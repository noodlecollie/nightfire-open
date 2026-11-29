#pragma once

#include "models/CvarModel.h"
#include "framework/BaseMenuObserver.h"
#include "game/Utils.h"
#include "models/BotProfileModel.h"

#include <limits>

class BaseMenu;

class CreateMultiplayerGamePageModel : private BaseMenuObserver
{
public:
	static constexpr size_t INVALID_INDEX = std::numeric_limits<size_t>::max();

	CreateMultiplayerGamePageModel(BaseMenu* parentMenu);

	void ValidateAndSubmit(const Rml::String& variableName);
	void SubmitAll();

	void RefreshMapList();
	void RefreshBotProfileList();

	Rml::String SelectedMap() const;
	void SetSelectedMap(Rml::String selectedMap);

	size_t BotProfileCount() const;
	size_t SelectedBotProfileIndex() const;
	void SetSelectedBotProfileIndex(size_t index);
	void ClearSelectedBotProfile();
	const BotProfileModel::ProfileData* GetSelectedBotProfile() const;

	bool AddSelectedBotProfileToGame();

protected:
	bool SetUpDataModelBindings(Rml::DataModelConstructor& constructor) override;

private:
	class ValidatorProxy
	{
	public:
		ValidatorProxy(
			CvarModel& cvarModel,
			const Rml::String& cvarName,
			int defaultValue = 0,
			int min = std::numeric_limits<int>::min(),
			int max = std::numeric_limits<int>::max()
		);

		bool Bind(
			Rml::DataModelConstructor& constructor,
			Rml::String bufferedValueName,
			Rml::String enabledValueName = Rml::String()
		);

		void ValidateAndSubmit();

		const Rml::String& VariableName() const;
		int GetBufferedValue() const;

	private:
		int Clamp(int value) const;

		CvarModel& m_CvarModel;
		CvarDataVar<int>* m_Cvar = nullptr;
		int m_BufferedValue = 0;
		bool m_EnabledValue = false;
		int m_Min = std::numeric_limits<int>::min();
		int m_Max = std::numeric_limits<int>::max();

		Rml::DataModelHandle m_ModelHandle;
		Rml::String m_BufferedValueName;
	};

	struct MapEntry
	{
		Rml::String fileName;
		Rml::String description;

		MapEntry() = default;

		// To keep this internal and independent from the utils function,
		// we just make a copy of the utils struct data.
		explicit MapEntry(const MapListing& listing) :
			fileName(listing.fileName),
			description(listing.description)
		{
		}
	};

	struct BotEntry
	{
		size_t index = 0;
		size_t profileIndex = 0;
		Rml::String playerName;
	};

	static constexpr const char* const GAME_MODE_DEATHMATCH = "dm";
	static constexpr size_t MAX_BOT_NAME_LENGTH = 32;

	Rml::String UniqueBotPlayerName(const Rml::String& origName) const;
	size_t GetMaxAllowedBotsInGame() const;

	CvarModel m_CvarModel;
	BotProfileModel m_BotProfileModel;
	Rml::String m_GameMode = GAME_MODE_DEATHMATCH;

	ValidatorProxy m_TimeLimit;
	ValidatorProxy m_ScoreLimit;
	ValidatorProxy m_MaxPlayers;

	std::vector<MapEntry> m_Maps;
	Rml::String m_SelectedMap;
	std::vector<BotEntry> m_AddedBots;
	size_t m_SelectedBotProfileToAdd = INVALID_INDEX;
};
