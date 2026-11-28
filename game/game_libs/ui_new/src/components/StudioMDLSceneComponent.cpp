#include "components/StudioMDLSceneComponent.h"
#include <RmlUi/Core/Context.h>
#include "EnginePublicAPI/entity_types.h"
#include "MathLib/utils.h"
#include "framework/ElementFinder.h"
#include "framework/DataModelConstructorHelper.h"
#include "elements/StudioMDLSceneElement.h"
#include "rmlui/RmlUiBackend.h"
#include "udll_int.h"
#include "UIDebug.h"

static constexpr const char* const NAME_MODELS = "models";
static constexpr const char* const NAME_CAMERA = "camera";
static constexpr const char* const NAME_ORBIT_MODE = "orbitMode";
static constexpr const char* const NAME_ORBIT_SENSITIVITY = "orbitSensitivity";

static constexpr const char* const PROP_X = "x";
static constexpr const char* const PROP_Y = "y";
static constexpr const char* const PROP_Z = "z";
static constexpr const char* const PROP_PITCH = "pitch";
static constexpr const char* const PROP_YAW = "yaw";
static constexpr const char* const PROP_ROLL = "roll";
static constexpr const char* const PROP_POSITION = "position";
static constexpr const char* const PROP_ANGLES = "angles";
static constexpr const char* const PROP_PATH = "path";
static constexpr const char* const PROP_DISTANCE = "distance";
static constexpr const char* const PROP_FOV = "fov";

static float CalcPerpendicularFov(float fov, float dimInParallelAxis, float dimInPerpendicularAxis)
{
	if ( dimInParallelAxis == 0.0f || dimInPerpendicularAxis == 0.0f || fov <= 0.0f )
	{
		return 0.0f;
	}

	float x = dimInParallelAxis / tanf(DEG2RADF(fov) * 0.5f);
	float halfFov = atanf(dimInPerpendicularAxis / x);
	return RAD2DEGF(halfFov) * 2;
}

StudioMDLSceneComponent::SceneModel::SceneModel()
{
	memset(&entity, 0, sizeof(entity));

	entity.index = 0;
	entity.curstate.body = 0;
	entity.curstate.animtime = gpGlobals->time;  // start animation
	entity.curstate.sequence = 1;
	entity.curstate.scale = 1.0f;
	entity.curstate.frame = 0.0f;
	entity.curstate.framerate = 1.0f;
	entity.curstate.effects |= EF_FULLBRIGHT;
	entity.curstate.controller[0] = 127;
	entity.curstate.controller[1] = 127;
	entity.curstate.controller[2] = 127;
	entity.curstate.controller[3] = 127;
	entity.latched.prevcontroller[0] = 127;
	entity.latched.prevcontroller[1] = 127;
	entity.latched.prevcontroller[2] = 127;
	entity.latched.prevcontroller[3] = 127;
	entity.player = false;
}

StudioMDLSceneComponent::StudioMDLSceneComponent(BaseMenu* parentMenu, Rml::String id) :
	BaseComponent(parentMenu, std::move(id)),
	m_ViewEventListener(this, &StudioMDLSceneComponent::HandleViewEvent)
{
}

void StudioMDLSceneComponent::SetModelPath(size_t elementIndex, const Rml::String& path)
{
	if ( elementIndex >= m_Model.models.size() )
	{
		return;
	}

	m_Model.models[elementIndex].path = path;
}

void StudioMDLSceneComponent::SetCameraFOVBasedOnHeight(float height)
{
	m_HeightForVerticalFov = height;
}

void StudioMDLSceneComponent::ResetCamera()
{
	m_Model.camera = m_Model.defaultCamera;
	DirtyVariable(NAME_CAMERA);
}

StudioMDLSceneElement* StudioMDLSceneComponent::GetSceneElement() const
{
	ASSERT(m_Scene);
	return m_Scene;
}

bool StudioMDLSceneComponent::ComponentLoadFromDocument(Rml::ElementDocument*)
{
	ElementFinder finder;

	finder.Add(ComponentElementPtrPtr(), "studiomdlscene", &m_Scene);

	if ( !finder.FindAll() )
	{
		return false;
	}

	m_Scene->SetRenderCallback(
		[this]()
		{
			Render();
		}
	);

	CreateDataEntries();

	m_Scene->AddEventListener(Rml::EventId::Dragstart, &m_ViewEventListener);
	m_Scene->AddEventListener(Rml::EventId::Drag, &m_ViewEventListener);
	m_Scene->AddEventListener(Rml::EventId::Dragend, &m_ViewEventListener);

	return true;
}

void StudioMDLSceneComponent::ComponentUnload()
{
	m_Scene = nullptr;
	m_Model = {};
}

bool StudioMDLSceneComponent::SetUpDataModelBindings(Rml::DataModelConstructor& constructor)
{
	DataModelConstructorHelper helper(constructor);

	const bool positionRegistered = helper.RegisterStructIdempotent<Position>(
		[](Rml::StructHandle<Position>& handle)
		{
			return handle.RegisterMember(PROP_X, &Position::x) && handle.RegisterMember(PROP_Y, &Position::y) &&
				handle.RegisterMember(PROP_Z, &Position::z);
		}
	);

	if ( !positionRegistered )
	{
		return false;
	}

	const bool anglesRegistered = helper.RegisterStructIdempotent<Angles>(
		[](Rml::StructHandle<Angles>& handle)
		{
			return handle.RegisterMember(PROP_PITCH, &Angles::pitch) && handle.RegisterMember(PROP_YAW, &Angles::yaw) &&
				handle.RegisterMember(PROP_ROLL, &Angles::roll);
		}
	);

	if ( !anglesRegistered )
	{
		return false;
	}

	const bool modelRegistered = helper.RegisterStructIdempotent<SceneModel>(
		[](Rml::StructHandle<SceneModel>& handle)
		{
			return handle.RegisterMember(PROP_POSITION, &SceneModel::position) &&
				handle.RegisterMember(PROP_ANGLES, &SceneModel::angles) &&
				handle.RegisterMember(PROP_PATH, &SceneModel::path);
		}
	);

	if ( !modelRegistered )
	{
		return false;
	}

	const bool cameraRegistered = helper.RegisterStructIdempotent<SceneCamera>(
		[](Rml::StructHandle<SceneCamera>& handle)
		{
			return handle.RegisterMember(PROP_POSITION, &SceneCamera::position) &&
				handle.RegisterMember(PROP_ANGLES, &SceneCamera::angles) &&
				handle.RegisterMember(PROP_DISTANCE, &SceneCamera::distance) &&
				handle.RegisterMember(PROP_FOV, &SceneCamera::fov);
		}
	);

	if ( !cameraRegistered )
	{
		return false;
	}

	if ( !helper.RegisterArrayIdempotent<std::vector<SceneModel>>() ||
		 !helper.RegisterArrayIdempotent<std::vector<SceneCamera>>() )
	{
		return false;
	}

	if ( !constructor.Bind(NAME_MODELS, &m_Model.models) || !constructor.Bind(NAME_CAMERA, &m_Model.camera) ||
		 !constructor.Bind(NAME_ORBIT_SENSITIVITY, &m_Model.orbitSensitivity) )
	{
		return false;
	}

	const bool orbitModeBound = constructor.BindFunc(
		NAME_ORBIT_MODE,
		[this](Rml::Variant& outVar)
		{
			outVar = CameraOrbitModeString(m_Model.orbitMode);
		},
		[this](const Rml::Variant& inVar)
		{
			if ( !ParseCameraOrbitModeString(inVar.Get<Rml::String>(), m_Model.orbitMode) )
			{
				Rml::Log::Message(
					Rml::Log::Type::LT_WARNING,
					"Cannot set unrecognised camera orbit mode \"%s\"",
					inVar.Get<Rml::String>().c_str()
				);
			}
		}
	);

	if ( !orbitModeBound )
	{
		return false;
	}

	return true;
}

void StudioMDLSceneComponent::HandleViewEvent(Rml::Event& event)
{
	switch ( event.GetId() )
	{
		case Rml::EventId::Dragstart:
		{
			int dragX = event.GetParameter<int>("mouse_x", 0);
			int dragY = event.GetParameter<int>("mouse_y", 0);

			m_LastDragLoc = Rml::Vector2i(dragX, dragY);
			event.StopPropagation();
			break;
		}

		case Rml::EventId::Drag:
		{
			int dragX = event.GetParameter<int>("mouse_x", 0);
			int dragY = event.GetParameter<int>("mouse_y", 0);

			Rml::Vector2i newLoc(dragX, dragY);
			HandleOrbitMouseDrag(newLoc - m_LastDragLoc);
			m_LastDragLoc = newLoc;

			event.StopPropagation();
			break;
		}

		case Rml::EventId::Dragend:
		{
			m_LastDragLoc = Rml::Vector2i();
			event.StopPropagation();
			break;
		}

		default:
		{
			break;
		}
	}
}

void StudioMDLSceneComponent::HandleOrbitMouseDrag(const Rml::Vector2i& delta)
{
	if ( m_Model.orbitMode == CameraOrbitMode::None )
	{
		return;
	}

	SceneCamera& camera = m_Model.camera;

	float sensitivity =
		m_Model.orbitSensitivity * RmlUiBackend::StaticInstance().GetRmlContext()->GetDensityIndependentPixelRatio();

	const Rml::Vector2f orbitDelta(
		-1.0f * static_cast<float>(delta.x) * sensitivity,
		static_cast<float>(delta.y) * sensitivity
	);

	camera.angles.yaw = fmodf(camera.angles.yaw + orbitDelta.x, 360.0f);

	if ( m_Model.orbitMode == CameraOrbitMode::DragPitchYaw )
	{
		camera.angles.pitch += orbitDelta.y;

		if ( camera.angles.pitch < -89.0f )
		{
			camera.angles.pitch = -89.0f;
		}
		else if ( camera.angles.pitch > 89.0f )
		{
			camera.angles.pitch = 89.0f;
		}
	}

	DirtyVariable(NAME_CAMERA);
}

void StudioMDLSceneComponent::CreateDataEntries()
{
	m_Model = {};

	ASSERT(m_Scene);
	std::vector<StudioMDLSceneElement::SceneModel> inModels = m_Scene->TakeRmlModels();
	std::vector<StudioMDLSceneElement::SceneCamera> inCameras = m_Scene->TakeRmlCameras();

	Rml::Log::Message(
		Rml::Log::Type::LT_DEBUG,
		"StudioMDLSceneComponent: Creating data entries for %zu models and %zu cameras",
		inModels.size(),
		inCameras.size()
	);

	m_Model.models.reserve(inModels.size());

	for ( StudioMDLSceneElement::SceneModel& inModel : inModels )
	{
		SceneModel model {};

		model.position.x = inModel.position.x;
		model.position.y = inModel.position.y;
		model.position.z = inModel.position.z;
		model.angles.pitch = inModel.angles.x;
		model.angles.yaw = inModel.angles.y;
		model.angles.roll = inModel.angles.z;
		model.path = inModel.path;

		m_Model.models.push_back(std::move(model));
	}

	if ( inCameras.size() > 1 )
	{
		Rml::Log::Message(
			Rml::Log::Type::LT_WARNING,
			"StudioMDLSceneComponent: Found %zu camera elements. Only the first will be used."
		);
	}

	if ( !inCameras.empty() )
	{
		const StudioMDLSceneElement::SceneCamera& inCamera = inCameras.front();
		m_Model.defaultCamera.position.x = inCamera.position.x;
		m_Model.defaultCamera.position.y = inCamera.position.y;
		m_Model.defaultCamera.position.z = inCamera.position.z;
		m_Model.defaultCamera.angles.pitch = inCamera.angles.x;
		m_Model.defaultCamera.angles.yaw = inCamera.angles.y;
		m_Model.defaultCamera.angles.roll = inCamera.angles.z;
		m_Model.defaultCamera.distance = inCamera.distance;
		m_Model.defaultCamera.fov = inCamera.fov;
	}
	else
	{
		m_Model.defaultCamera = SceneCamera {};
	}

	m_Model.camera = m_Model.defaultCamera;

	DirtyVariable(NAME_MODELS);
	DirtyVariable(NAME_CAMERA);

	m_Model.orbitSensitivity = m_Scene->GetOrbitSensitivity();
	DirtyVariable(NAME_ORBIT_SENSITIVITY);

	m_Model.orbitMode = m_Scene->GetCameraOrbitMode();
	DirtyVariable(NAME_ORBIT_MODE);
}
void StudioMDLSceneComponent::Render()
{
	if ( !m_Scene || m_Model.models.empty() )
	{
		return;
	}

	const Rml::Vector2i topLeft(
		static_cast<int>(m_Scene->GetAbsoluteLeft()),
		static_cast<int>(m_Scene->GetAbsoluteTop())
	);

	const Rml::Vector2f size = m_Scene->GetBox().GetSize();

	const Rml::Rectanglei viewport =
		Rml::Rectanglei::FromPositionSize(topLeft, Rml::Vector2i(static_cast<int>(size.x), static_cast<int>(size.y)));

	if ( m_HeightForVerticalFov != 0.0f )
	{
		CalcVerticalFovBasedOnHeight(m_HeightForVerticalFov);
		m_HeightForVerticalFov = 0.0f;
	}

	ref_viewpass_t camera = CreateCameraParams(viewport, m_Model.camera);

	gUiGlFuncs.renderer.setRendererMode(UI_GL_RENDERER_MODE_GAME);
	gEngfuncs.pfnClearScene();

	// Requires a matching call to gEngfuncs.pfnRenderScene()!
	gEngfuncs.pfnUpdateScene();

	for ( SceneModel& model : m_Model.models )
	{
		gEngfuncs.CL_CreateVisibleEntity(ET_NORMAL, &model.entity);

		if ( model.cachedPath != model.path )
		{
			model.cachedPath = model.path;
			gEngfuncs.pfnSetModel(&model.entity, model.cachedPath.c_str());
		}
	}

	// Important! This must always be called, so that the scene that was
	// pushed on the stack in gEngfuncs.pfnClearScene() is popped properly.
	gEngfuncs.pfnRenderScene(&camera);

	gUiGlFuncs.renderer.setRendererMode(UI_GL_RENDERER_MODE_UI);
}

ref_viewpass_t
StudioMDLSceneComponent::CreateCameraParams(const Rml::Rectanglei& viewport, const SceneCamera& camera) const
{
	ref_viewpass_t params {};

	params.viewport[0] = viewport.Left();
	params.viewport[1] = viewport.Top();
	params.viewport[2] = viewport.Width();
	params.viewport[3] = viewport.Height();

	params.fov_x = camera.fov;
	params.viewangles[0] = camera.angles.pitch;
	params.viewangles[1] = camera.angles.yaw;
	params.viewangles[2] = camera.angles.roll;
	params.vieworigin[0] = camera.position.x;
	params.vieworigin[1] = camera.position.y;
	params.vieworigin[2] = camera.position.z;

	CalcYFov(params);

	vec3_t fwd;
	AngleVectors(params.viewangles, fwd, nullptr, nullptr);
	VectorScale(fwd, -1.0f * camera.distance, fwd);
	VectorAdd(params.vieworigin, fwd, params.vieworigin);

	return params;
}

void StudioMDLSceneComponent::CalcYFov(ref_viewpass_t& def) const
{
	if ( def.viewport[2] < 1 || def.viewport[3] < 1 || def.fov_x <= 0.0f )
	{
		return;
	}

	def.fov_y =
		CalcPerpendicularFov(def.fov_x, static_cast<float>(def.viewport[2]), static_cast<float>(def.viewport[3]));
}

void StudioMDLSceneComponent::CalcVerticalFovBasedOnHeight(float height)
{
	SceneCamera& camera = m_Model.camera;

	if ( camera.distance == 0.0f )
	{
		return;
	}

	// Consider a triangle with a horizontal side that's the length
	// of the camera's distance from its origin, and the vertical
	// side is half of the input height. The angle of this triangle's
	// hypotenuse against the floor plane is half of the required
	// vertical FOV. This means:
	//   tan(0.5 * v_fov) = (0.5 * height) / cam_dist
	// So:
	//   0.5 * v_fov = tan^-1((0.5 * height) / cam_dist)

	const float oppositeOverAdjacent = (0.5f * fabsf(height)) / camera.distance;
	const float verticalFOV = RAD2DEGF(2.0f * atanf(oppositeOverAdjacent));
	const Rml::Vector2f size = m_Scene->GetBox().GetSize();
	camera.fov = CalcPerpendicularFov(verticalFOV, size.y, size.x);
}
