#pragma once

#include "EnginePublicAPI/cl_entity.h"
#include "EnginePublicAPI/ref_params.h"
#include "framework/BaseComponent.h"
#include "framework/EventListenerObject.h"
#include "elements/StudioMDLSceneElementUtils.h"

class StudioMDLSceneElement;
class StudioMDLSceneItemElement;

class StudioMDLSceneComponent : public BaseComponent
{
public:
	explicit StudioMDLSceneComponent(BaseMenu* parentMenu, Rml::String id);

	void SetModelPath(size_t modelIndex, const Rml::String& path);

	// Given a specific height, sets the camera FOV to frame this height
	// exactly. This basically computes a view cone where the horizontal
	// axis is the camera's distance from its view origin, and the height
	// of the cone is this provided height.
	// Note that this is done on the next render call, once the dimensions
	// of the view are properly calculated.
	void SetCameraFOVBasedOnHeight(float height);

	void ResetCamera();

	StudioMDLSceneElement* GetSceneElement() const;

protected:
	bool ComponentLoadFromDocument(Rml::ElementDocument* document) override;
	void ComponentUnload() override;
	bool SetUpDataModelBindings(Rml::DataModelConstructor& constructor) override;

private:
	struct Position
	{
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
	};

	struct Angles
	{
		float pitch = 0.0f;
		float yaw = 0.0f;
		float roll = 0.0f;
	};

	struct SceneModel
	{
		std::string path;
		Position position {};
		Angles angles {};

		cl_entity_t entity = {};
		std::string cachedPath;

		SceneModel();
	};

	struct SceneCamera
	{
		Position position {};
		Angles angles {};
		float distance = 0.0f;
		float fov = 90.0f;
	};

	struct DataModel
	{
		std::vector<SceneModel> models;
		SceneCamera camera;
		SceneCamera defaultCamera;
		float orbitSensitivity = 1.0f;
		CameraOrbitMode orbitMode = CameraOrbitMode::None;
	};

	void HandleViewEvent(Rml::Event& event);
	void HandleOrbitMouseDrag(const Rml::Vector2i& delta);
	void CreateDataEntries();
	void Render();
	ref_viewpass_t CreateCameraParams(const Rml::Rectanglei& viewport, const SceneCamera& camera) const;
	void CalcYFov(ref_viewpass_t& def) const;
	void CalcVerticalFovBasedOnHeight(float height);

	StudioMDLSceneElement* m_Scene = nullptr;
	DataModel m_Model {};
	EventListenerObject m_ViewEventListener;
	Rml::Vector2i m_LastDragLoc;
	float m_HeightForVerticalFov = 0.0f;
};
