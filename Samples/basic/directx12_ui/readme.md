# DirectX 12 UI Sample

This sample shows the minimal path for rendering RmlUi on the DirectX 12 backend.

Build it by selecting a DX12 backend:

```sh
cmake -S . -B Build/dx12-ui -DRMLUI_SAMPLES=ON -DRMLUI_BACKEND=Win32_DX12
cmake --build Build/dx12-ui --target rmlui_sample_directx12_ui --config Debug
```

The executable opens a DirectX 12 window, installs the RmlUi system and render interfaces, loads `data/directx12_ui.rml`, and updates a small C++ data model every frame.

The important integration points for your own DirectX 12 project are:

- Create or reuse a `RenderInterface_DX12`.
- Call `Rml::SetSystemInterface(...)` and `Rml::SetRenderInterface(...)` before `Rml::Initialise()`.
- Create an `Rml::Context` that matches your swapchain size.
- Forward input events to the context through the platform layer.
- Each frame, call `context->Update()`, begin your DX12 frame, call `context->Render()`, then present.
