# Dear ImGui renderer for bgfx

VCLib adapts the BSD 2-Clause licensed ImGui renderer from bgfx.cmake `v1.175.9677-624`, which pins bgfx `aaa13c88f`. Its Dear ImGui import corresponds to version **1.93.1 WIP** (`19302`) on the docking branch. VCLib fetches 1.93.1 sources for the core, GLFW and OpenGL2 backends, and standard library helpers. [bgfx renderer sources](https://github.com/bkaradzic/bgfx/tree/aaa13c88f0bb70bdb51792972e4ba9c0ca33f46f/examples/common/imgui) · [Dear ImGui bgfx revision](https://github.com/ocornut/imgui/tree/5c7c293a66d7a659d4e6a1abdf18291ce004c07e)

Each VCLib window owns its ImGui context. `ImGui_ImplBgfx_NewFrame` selects the bgfx view for that context. Omitting the view ID selects the last view supported by the renderer. Draw commands use logical coordinates for projection and framebuffer pixels for the viewport and clipping on high-DPI displays.

The bgfx texture overload of `ImGui::Image` uses `ImageWithBg`. The tint still modulates the texture. The final color argument, previously used for a border, now fills the area behind the image and shows through transparent texels.

The implementation keeps the upstream example code for secondary viewport swap chains and output color spaces in comments. VCLib allocates its own views and framebuffers, loads shader programs through its program manager, and uses GLFW or Qt for input. Its ImGui fragment shaders use the default sRGB path. The commented output code records the upstream white-level scaling for linear, PQ, HLG and Display P3 output.
