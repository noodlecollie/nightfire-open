#include "menus/temp_new/NewCreateMultiplayerGameMenu.h"
#include <RmlUi/Core/ElementDocument.h>
#include "game/CreateGame.h"

static constexpr const char* const EVENT_CREATE_GAME = "createGame";
static constexpr const char* const EVENT_SELECT_MAP = "selectMap";
static constexpr const char* const EVENT_SELECT_BOT_PROFILE_TO_ADD = "selectBotProfileToAdd";
static constexpr const char* const EVENT_ADD_BOT_PROFILE = "addBotProfile";
static constexpr const char* const EVENT_REMOVE_BOT_PROFILE = "removeBotProfile";

NewCreateMultiplayerGameMenu::NewCreateMultiplayerGameMenu() :
	MenuPage("new_create_multiplayer_game_menu", "create_multiplayer_game_menu.rml"),
	m_TooltipComponent(this, "tooltip_component", "tooltip_container", "tooltipText"),
	m_SceneComponent(this, "bot_preview_component"),
	m_PageModel(this),
	m_InputFieldEventListener(
		this,
		&NewCreateMultiplayerGameMenu::ProcessInputFieldEvent,
		"input[type='text'][validate]",
		{Rml::EventId::Blur}
	),
	m_ShowHideListener(
		this,
		&NewCreateMultiplayerGameMenu::HandleShowHideEvents,
		{Rml::EventId::Show, Rml::EventId::Hide}
	),
	m_SceneResizeListener(this, &NewCreateMultiplayerGameMenu::HandleSceneResizedEvent, {Rml::EventId::Resize})
{
}

bool NewCreateMultiplayerGameMenu::OnSetUpDataModelBindings(Rml::DataModelConstructor& constructor)
{
	if ( !MenuPage::OnSetUpDataModelBindings(constructor) )
	{
		return false;
	}

	const bool eventsBound =
		constructor.BindEventCallback(EVENT_CREATE_GAME, &NewCreateMultiplayerGameMenu::HandleCreateGame, this) &&
		constructor.BindEventCallback(EVENT_SELECT_MAP, &NewCreateMultiplayerGameMenu::HandleSelectMap, this) &&
		constructor.BindEventCallback(
			EVENT_SELECT_BOT_PROFILE_TO_ADD,
			&NewCreateMultiplayerGameMenu::HandleSelectBotProfileToAdd,
			this
		) &&
		constructor
			.BindEventCallback(EVENT_ADD_BOT_PROFILE, &NewCreateMultiplayerGameMenu::HandleAddBotProfile, this) &&
		constructor
			.BindEventCallback(EVENT_REMOVE_BOT_PROFILE, &NewCreateMultiplayerGameMenu::HandleRemoveBotProfile, this);

	if ( !eventsBound )
	{
		return false;
	}

	return true;
}

void NewCreateMultiplayerGameMenu::ProcessInputFieldEvent(Rml::Event& event)
{
	Rml::Element* element = event.GetTargetElement();

	if ( !element )
	{
		ASSERT(false);
		return;
	}

	Rml::Variant* dataValueAttr = element->GetAttribute("data-value");

	if ( !dataValueAttr )
	{
		ASSERT(false);
		return;
	}

	m_PageModel.ValidateAndSubmit(dataValueAttr->Get<Rml::String>());
}

void NewCreateMultiplayerGameMenu::HandleShowHideEvents(Rml::Event& event)
{
	switch ( event.GetId() )
	{
		case Rml::EventId::Show:
		{
			m_PageModel.RefreshMapList();
			m_PageModel.RefreshBotProfileList();
			break;
		}

		case Rml::EventId::Hide:
		{
			m_PageModel.ClearSelectedBotProfile();
			break;
		}

		default:
		{
			ASSERT(false);
			break;
		}
	}
}

void NewCreateMultiplayerGameMenu::HandleSceneResizedEvent(Rml::Event&)
{
	ReframeBotPlayerModel();
}

void NewCreateMultiplayerGameMenu::HandleSelectMap(Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
{
	if ( args.size() < 1 )
	{
		return;
	}

	m_PageModel.SetSelectedMap(args[0].Get<Rml::String>());
}

void NewCreateMultiplayerGameMenu::HandleCreateGame(Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
{
	Rml::String mapName = m_PageModel.SelectedMap();

	if ( mapName.empty() )
	{
		ASSERT(false);
		return;
	}

	m_PageModel.SubmitAll();

	CreateMultiplayerGame(mapName);
}

void NewCreateMultiplayerGameMenu::HandleSelectBotProfileToAdd(
	Rml::DataModelHandle,
	Rml::Event&,
	const Rml::VariantList& args
)
{
	if ( args.empty() )
	{
		return;
	}

	const size_t index = args[0].Get<size_t>(CreateMultiplayerGamePageModel::INVALID_INDEX);
	SelectBotProfile(index);
}

void NewCreateMultiplayerGameMenu::HandleAddBotProfile(Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
{
	if ( args.empty() )
	{
		return;
	}

	const size_t index = args[0].Get<size_t>(CreateMultiplayerGamePageModel::INVALID_INDEX);
	SelectBotProfile(index);

	if ( index != CreateMultiplayerGamePageModel::INVALID_INDEX && !m_PageModel.AddSelectedBotProfileToGame() )
	{
		Rml::Log::Message(Rml::Log::Type::LT_WARNING, "Failed to add bot profile %zu to in-game list", index);
	}
}

void NewCreateMultiplayerGameMenu::HandleRemoveBotProfile(
	Rml::DataModelHandle,
	Rml::Event&,
	const Rml::VariantList& /* args */
)
{
	// TODO: Need a selected index for the right hand list before we can do anything here.
}

void NewCreateMultiplayerGameMenu::SelectBotProfile(size_t index)
{
	m_PageModel.SetSelectedBotProfileIndex(index);

	const BotProfileModel::ProfileData* profile = m_PageModel.GetSelectedBotProfile();
	m_SceneComponent.SetModelPath(0, profile ? profile->skin : "");

	m_SceneComponent.ResetCamera();
	ReframeBotPlayerModel();
}

// Re-frame the player model in the view, based on the height of a player.
// This has a little extra spave applied on top of the standard 72 units.
void NewCreateMultiplayerGameMenu::ReframeBotPlayerModel()
{
	m_SceneComponent.SetCameraFOVBasedOnHeight(90.0f);
}
