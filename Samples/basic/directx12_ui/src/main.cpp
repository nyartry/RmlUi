#include <RmlUi/Core.h>
#include <RmlUi/Debugger.h>
#include <RmlUi_Backend.h>
#include <Shell.h>

namespace {

struct HudData {
	int frame_count = 0;
	int button_clicks = 0;
	int runtime_seconds = 0;
	int shield_percent = 72;
	float shield = 72.0f;
	double elapsed_time = 0.0;
	bool diagnostics_visible = true;
	Rml::String status = "DirectX 12 backend ready";

	void AddClick(Rml::DataModelHandle model, Rml::Event& /*event*/, const Rml::VariantList& /*arguments*/)
	{
		button_clicks += 1;
		shield = Rml::Math::Min(shield + 7.5f, 100.0f);
		shield_percent = static_cast<int>(shield + 0.5f);
		status = Rml::CreateString("UI event received on click %d", button_clicks);

		model.DirtyVariable("button_clicks");
		model.DirtyVariable("shield_percent");
		model.DirtyVariable("shield");
		model.DirtyVariable("status");
	}

	void ToggleDiagnostics(Rml::DataModelHandle model, Rml::Event& /*event*/, const Rml::VariantList& /*arguments*/)
	{
		diagnostics_visible = !diagnostics_visible;
		status = diagnostics_visible ? "Diagnostics panel visible" : "Diagnostics panel hidden";

		model.DirtyVariable("diagnostics_visible");
		model.DirtyVariable("status");
	}

	void Reset(Rml::DataModelHandle model, Rml::Event& /*event*/, const Rml::VariantList& /*arguments*/)
	{
		button_clicks = 0;
		shield = 72.0f;
		shield_percent = 72;
		status = "Sample state reset";

		model.DirtyVariable("button_clicks");
		model.DirtyVariable("shield_percent");
		model.DirtyVariable("shield");
		model.DirtyVariable("status");
	}
};

HudData hud_data;
Rml::DataModelHandle hud_model;

bool InitializeDataModel(Rml::Context* context)
{
	Rml::DataModelConstructor constructor = context->CreateDataModel("dx12_hud");
	if (!constructor)
		return false;

	constructor.Bind("frame_count", &hud_data.frame_count);
	constructor.Bind("button_clicks", &hud_data.button_clicks);
	constructor.Bind("runtime_seconds", &hud_data.runtime_seconds);
	constructor.Bind("shield_percent", &hud_data.shield_percent);
	constructor.Bind("shield", &hud_data.shield);
	constructor.Bind("elapsed_time", &hud_data.elapsed_time);
	constructor.Bind("diagnostics_visible", &hud_data.diagnostics_visible);
	constructor.Bind("status", &hud_data.status);

	constructor.BindEventCallback("add_click", &HudData::AddClick, &hud_data);
	constructor.BindEventCallback("toggle_diagnostics", &HudData::ToggleDiagnostics, &hud_data);
	constructor.BindEventCallback("reset", &HudData::Reset, &hud_data);

	hud_model = constructor.GetModelHandle();
	return true;
}

void UpdateDataModel(double dt)
{
	hud_data.elapsed_time += dt;
	hud_data.frame_count += 1;
	hud_data.shield = Rml::Math::Max(hud_data.shield - static_cast<float>(dt * 2.5), 0.0f);
	hud_data.runtime_seconds = static_cast<int>(hud_data.elapsed_time);
	hud_data.shield_percent = static_cast<int>(hud_data.shield + 0.5f);

	hud_model.DirtyVariable("elapsed_time");
	hud_model.DirtyVariable("frame_count");
	hud_model.DirtyVariable("runtime_seconds");
	hud_model.DirtyVariable("shield_percent");
	hud_model.DirtyVariable("shield");
}

bool ProcessKey(Rml::Context* context, Rml::Input::KeyIdentifier key, int key_modifier, float native_dp_ratio, bool priority)
{
	if (key == Rml::Input::KI_ESCAPE)
	{
		Backend::RequestExit();
		return false;
	}

	return Shell::ProcessKeyDownShortcuts(context, key, key_modifier, native_dp_ratio, priority);
}

} // namespace

#if defined RMLUI_PLATFORM_WIN32
	#include <RmlUi_Include_Windows.h>
int APIENTRY WinMain(HINSTANCE /*instance_handle*/, HINSTANCE /*previous_instance_handle*/, char* /*command_line*/, int /*command_show*/)
#else
int main(int /*argc*/, char** /*argv*/)
#endif
{
	const int window_width = 1280;
	const int window_height = 720;

	if (!Shell::Initialize())
		return -1;

	if (!Backend::Initialize("DirectX 12 UI Sample", window_width, window_height, true))
	{
		Shell::Shutdown();
		return -1;
	}

	Rml::SetSystemInterface(Backend::GetSystemInterface());
	Rml::SetRenderInterface(Backend::GetRenderInterface());

	Rml::Initialise();

	Rml::Context* context = Rml::CreateContext("main", Rml::Vector2i(window_width, window_height));
	if (!context || !InitializeDataModel(context))
	{
		Rml::Shutdown();
		Backend::Shutdown();
		Shell::Shutdown();
		return -1;
	}

	Rml::Debugger::Initialise(context);
	Shell::LoadFonts();

	Rml::ElementDocument* document = context->LoadDocument("basic/directx12_ui/data/directx12_ui.rml");
	if (!document)
	{
		Rml::Shutdown();
		Backend::Shutdown();
		Shell::Shutdown();
		return -1;
	}

	document->Show();

	double previous_time = Rml::GetSystemInterface()->GetElapsedTime();
	bool running = true;
	while (running)
	{
		running = Backend::ProcessEvents(context, &ProcessKey, true);

		const double current_time = Rml::GetSystemInterface()->GetElapsedTime();
		const double dt = Rml::Math::Min(current_time - previous_time, 0.1);
		previous_time = current_time;

		UpdateDataModel(dt);
		context->Update();

		Backend::BeginFrame();
		context->Render();
		Backend::PresentFrame();
	}

	Rml::Shutdown();
	Backend::Shutdown();
	Shell::Shutdown();

	return 0;
}
