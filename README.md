# <p align=center style="text-align: center;"> <img alt="Banner" src="https://cdn.jsdelivr.net/gh/aspctt/scvk@main/assets/banner.png"> </p>

<p align="center" style="text-align: center;">
	<img alt="Available for" src="https://img.shields.io/badge/Available_for-1.1.641-blue">
	<img alt="Requires" src="https://img.shields.io/badge/Requires-Nothing-brightgreen">
	<img alt="License" src="https://img.shields.io/badge/License-LGPL--2.1--or--later-red">
</p>

<p align="center" style="text-align: center;">
	<a alt="Buy Me a Coffee" href="https://buymeacoffee.com/aspctt"><img alt="Buy Me a Coffee" height="40" src="https://cdn.jsdelivr.net/npm/@intergrav/devins-badges@3/assets/compact/donate/buymeacoffee-singular_vector.svg"></a>
</p>

<p align="center" style="text-align: center;">
	<a alt="Available on GitHub" href="https://github.com/aspctt/scvk"><img alt="Available on GitHub" src="https://cdn.jsdelivr.net/npm/@intergrav/devins-badges@3/assets/compact-minimal/available/github_vector.svg"></a>
	<a alt="Available on STEX" href="https://community.simtropolis.com/files/file/37697-scvk-dll/"><img alt="Available on STEX" src="https://cdn.jsdelivr.net/gh/aspctt/aspctt-badges@main/assets/compact-minimal/available/simtropolis_vector.svg"></a>
</p>

A native Vulkan renderer for SimCity 4.

SimCity 4 shipped in 2003 with a DirectX 7 renderer and an unfinished OpenGL
one. Both have aged badly against modern drivers. scvk replaces the renderer
with one built on Vulkan, loaded as a DLL plugin through the game's own GZCOM
plugin system.

This project is not affiliated with, endorsed by, or supported by Electronic
Arts Inc. or Maxis. Vulkan and the Vulkan logo are registered trademarks of the
Khronos Group Inc.

## Status

**Stable.** The whole game draws, from the region view to cities, menus and loading
screens. It has been played on NVIDIA and AMD graphics cards, on Windows and on Linux,
and Intel graphics are untested.

| Area | Status |
|---|---|
| Startup, video modes, swapchain | Working, windowed, fullscreen and borderless |
| Terrain, buildings, interface | Working |
| Textures, blending, depth | Working |
| Day and night lighting, cloud shadows | Working |
| Loading screens | Working |
| Fog | Working, though the game never turns it on |
| In-game photos | Working |
| ReShade | Working, effects under the interface with the city's depth |
| Live True3D shadows | Off by default, see [Live shadows](#live-shadows) |
| Performance | Faster than DirectX 7 in every [benchmark](#benchmark) scene, most of all zoomed out |

Known issues:

- An NVIDIA profile for SimCity 4 that differs from the global settings, such as
  Monitor Technology set to Fixed Refresh while G-SYNC is on, can blank the screen for
  a moment on Alt+Tab in borderless, like a resolution change. Resetting the profile
  to the global settings avoids it.

## How it works

SimCity 4 selects a renderer by GZCOM class ID and knows exactly three:
DirectX (`0xBADB6906`), OpenGL (`0xC4554841`), and Software (`0x7ACA35C6`).
There is no way to register a fourth. scvk therefore claims the **OpenGL class
ID** and registers at a higher version so the GZCOM prefers it over the game's
built-in driver. It claims the **DirectX class ID**, the game's default, as well,
one version lower, so the game picks scvk without any settings while a renderer
built for that slot, such as [scd3d11](https://github.com/caspervg/scd3d11), still
takes it.

When a hardware driver fails to start, SimCity 4 switches to its Software driver and
lets its graphics rules choose again at the next start, and where they choose Software
it stays there. scvk takes the game back to its DirectX slot once after each such
failure, as scd3d11 does, unless `-d:` or `Driver=` in `SC4GraphicsOptions.ini` chose
the driver. `scvk-software.txt` next to `scvk.dll` marks the try, so a start that keeps
failing leaves the game on Software, and `-d:DirectX` tries scvk again.

SC4 Options API asks the game for the renderer chosen in its Graphic Options window at
every start. scvk takes that as the player's choice: it draws only when Vulkan was
chosen, leaves a Software driver alone and shows no setup dialog for the other
renderers. Any `-d:` launch option leaves the driver to the game and scvk as before.

The interface the game expects, `cIGZGDriver`, is a fixed function API: roughly
OpenGL 1.2 with extensions, including a matrix stack, alpha test, fog, and
two-stage texture environment combiners. Vulkan has none of that. So scvk is
not a thin translation layer but a fixed function emulator, which is why the
design centres on a packed state key selecting a cached pipeline, with an
ubershader reproducing the combiner network in fragment code.

The game draws into a back buffer of scvk's own, the size of its video mode, and scvk
copies it into the window when the frame is shown. The back buffer survives from one
frame to the next, as DirectX's does, since the game only redraws what changed.

### Depth buffer

The game's DirectX renderer takes the first depth format the graphics card lists,
which is 16-bit on NVIDIA, and custom content is made for that. Lights laid exactly
on a model only line up with it after 16-bit rounding, so scvk uses a 16-bit depth
buffer too, and surfaces that sit very close together band as they do on DirectX.

The depth buffer has an 8-bit stencil as well, which the game never uses but
SC4RenderServices does, from 0.8.3 on, to draw terrain decals back over shadows once
per pixel. Live shadows mark prerendered buildings in its top bit, which
SC4RenderServices leaves free. Not every card pairs 16-bit depth with a stencil, and on those scvk takes a
24-bit or 32-bit one and rounds every depth to 16 bits itself.

`-DepthBuffer:32` or `Use32BitDepth=true` in `scvk.ini` gives a 32-bit depth buffer,
as scvk had up to 0.2.0. The banding goes away, but those lights can leave thin lines
after scrolling. `-DepthBuffer:16` keeps the default for a launch whatever the ini says.
scd3d11's `-Depth16:off` and `-Depth16:on` do the same as `-DepthBuffer:32` and `16`.

### Window modes

scvk starts the game borderless: a window with no frame that covers the main monitor,
at the desktop's current size. The display keeps its mode, and other windows can be
switched to over the game. The city scrolls when the cursor reaches the screen's edge,
as in exclusive fullscreen.

In borderless and fullscreen the cursor stays on the main monitor while the game is in
front, and goes free again when another window is switched to.

Launch options pick another mode for that launch. `-w` or `-windowed` gives a window
and `-f` or `-fullscreen` exclusive fullscreen, both at the size in the game's
options, and `-r` sets a size of its own. `-b` or `-borderless` asks for borderless
outright and leaves out any `-r` size, while `-borderless:off` keeps the mode in the
game's options.

With sc4-graphics-options installed, its `WindowMode` decides instead, and its
`Borderless` gives the same window. `-b` still wins over its other modes. When the
game falls back to its own renderer, it keeps the mode from its options.

With SC4 Options API installed, the screen size and window mode come from its Graphic
Options window, and scvk's borderless default and launch options stand aside. A change
made there takes effect at once, without a restart: scvk keeps its window and device and
draws at the new size.

### Colour depth and resolution

scvk draws in 32-bit colour, but in a 16-bit mode the game makes its own textures
16-bit, and they band. Its options and the `-r` launch option can ask for 16 bits, so
scvk sets the game's colour depth to 32 at startup and saves it in the game's
preferences.

scvk also uses a `-r` size as given. Without `-CustomResolution:enabled`, the game
swaps a size it does not know for one of its own, so `-r1920x1080` became 1800x1440.
`-CustomResolution:disabled` keeps the game's size. A size Windows does not list,
such as a 1500x900 window, crashed the game at startup, since the game wants its size
in the renderer's list of modes, so scvk adds it there, as scd3d11 does. Exclusive
fullscreen at a size the display does not offer runs in a window instead.

With sc4-graphics-options installed, its settings decide both instead.

### Live shadows

SimCity 4 draws most shadows as flat pictures laid on the ground. scd3d11 added live
shadows, which draw everything that casts into a shadow map from the game's own sun, so
shadows follow slopes, fall across walls and roofs and no longer stack where they
overlap. scvk carries them over and leaves them off by default, as scd3d11 does,
because they cost frame rate in large cities, most of all while scrolling.

`-LiveShadows:on`, or `LiveShadows=true` in `scvk.ini`, turns them on. Buildings,
trees, props, poles and network pieces then shade each other, and hills shade the land
behind them, with softer edges further from the ridge. At night they keep a quarter of their daytime strength, about as light as the
game's own night shadows look, but without their blue. `-NightShadows:<n>` or
`NightShadows=<n>` in `scvk.ini` sets that share in percent, from 0, which fades them out
by night as scd3d11 does, to 100, which keeps them as dark as by day, the way the game
keeps its own. A prerendered building already has its own shadows
painted into it, so it never shadows itself again. Prebuilt network pieces lose their flat
shadow masks, since they cast live and the two would darken the same ground twice.
`-NetworkShadowMasks:on` keeps them.

In a city, the `LiveShadows` cheat (Ctrl+X) pauses live shadows and brings back the
game's own, network shadow masks included, so the two can be compared. Typed again, it
resumes them. Network shadow masks follow the cheat piece by piece as they come into
view, and the game's own shading of hills stays off until the next start. With live shadows on, `scvk.log` also notes the game's shadow settings and
warns when one leaves buildings or props without a shadow.

### Water reflections

`-Reflections:on` lets the water reflect what stands above it: bridges, piers, buildings
on the shore and boats. scvk works them out from the picture on screen, so on their own
they only show what is in view. With [live shadows](#live-shadows) on as well, the
bridges, network pieces and props those track are also mirrored in the water, off screen
ones included, so a bridge whose deck sits above the top of the screen still shows in the
water below it. The underside of a bridge, which the camera never sees, shows in shade,
and small still ripples break the reflections up the way real water does. They are off by
default while they are new.

### ReShade

Installed for Vulkan, ReShade draws its effects over the whole frame, interface
included. With ReShade's full add-on support build, scvk registers as an add-on, as
scd3d11 does. The effects then draw once the city view is done and before the
interface goes over it, and effects that read depth get the city's own.
`-ReShade:off` leaves ReShade drawing over everything.

### Launch options

scvk takes scd3d11's launch options, so a launcher set up for one renderer works with
the other. An option that turns something on or off means on by itself, and after a
colon it takes `on`, `off`, `true`, `false`, `enabled`, `disabled`, `1` or `0`.

| Option | Effect |
|---|---|
| `-d:Vulkan` | Picks scvk for this launch, whatever scd3d11 or `Driver=` in `SC4GraphicsOptions.ini` would choose |
| `-VSync:off` | Lets the frame rate go past the display's refresh rate, up to twice it, the same as `VSync=false` in `scvk.ini` |
| `-GPU:default` | Uses the first graphics card Vulkan lists, the way Windows picks, instead of preferring a dedicated one |
| `-GPU:<n>` | Uses the nth graphics card in `scvk.log`'s list, counted from 1 |
| `-FlipModel:off` | Presents a window or borderless game with one image fewer, as exclusive fullscreen does |
| `-ReShade:off` | Leaves ReShade drawing over the interface |
| `-ViewportCull:off` | Sends every draw of a scroll to the graphics card, instead of leaving out those outside the strip being redrawn |
| `-LiveShadows:on` | Turns on [live shadows](#live-shadows), the same as `LiveShadows=true` in `scvk.ini` |
| `-NetworkShadowMasks:on` | Keeps the flat shadow masks of prebuilt network pieces under live shadows |
| `-NightShadows:<n>` | Sets the percentage of their daytime strength live shadows keep at night, 25 by default |
| `-Reflections:on` | Turns on [water reflections](#water-reflections) |
| `-MaxFPS:<n>`, `-MaxFPS:off` or `-MaxFPS:screen` | Sets the [speed caps](#fps-limits-built-in), and `off` also lifts the limit at twice the refresh rate |
| `-DepthBuffer:32` or `-DepthBuffer:16` | Picks the [depth buffer](#depth-buffer), 16-bit by default |
| `-Depth16:off` or `-Depth16:on` | The same as `-DepthBuffer:32` or `16`, under scd3d11's name |
| `-LogLevel:<level>` | Sets how much goes into `scvk.log`, from `trace` to `off` |
| `-DoctorDialog:off` | Keeps setup problems in `scvk.log` only, the same as `DoctorDialog=false` in `scvk.ini` |
| `-FullscreenMode:Borderless` | The same as `-borderless` |

## Compatibility with other mods

- [SC4Fix](https://github.com/nsgomez/sc4fix): fully compatible.
- [sc4-graphics-options](https://github.com/0xC0000054/sc4-graphics-options): fully
  compatible, and the easiest way to choose between renderers. See
  [Installing](#installing).
- [scd3d11](https://github.com/caspervg/scd3d11): can be installed alongside, and
  keeps the DirectX slot. While it draws, scvk stays idle: no Vulkan, no patches and
  no changes to the video mode. See [Installing](#installing).
- [SCGL](https://github.com/nsgomez/scgl): install one or the other. Both claim the
  OpenGL class ID, and whichever registers the higher version silently wins.

### FPS limits: built in

SimCity 4 caps its frame rate by simulation speed, at 30 for Turtle, 20 for
Rhino and 15 for Cheetah, by filling the rest of each frame with simulation.
A paused city is held at 30 the same way, though there is nothing to simulate.
That is the 30 a still camera settles at; the game skips the padding while the
camera moves.

scvk always lifts the paused 30. A paused city can then run at hundreds of
frames a second, where the game's animation clock rounded each frame up to 2 ms
and sped lot animations up, so scvk also lets it count short frames as they
are.

The speed caps go up to the display's refresh rate, so
[sc4-disable-fps-limits](https://github.com/caspervg/sc4-disable-fps-limits) is
not required, though it remains compatible, and caps it has already changed stay as
it set them. `-MaxFPS:<n>` sets the caps to a number of your own, and `-MaxFPS:off`
keeps the game's. `-MaxFPS:screen`, scd3d11's default, is scvk's too and follows the
refresh rate. `MaxFPS` in `scvk.ini` does the same, where 0 keeps the game's caps, as
it did in 0.2.

A running city still gets at least 15 ms of simulation every frame, which keeps it
near 60 frames a second whatever the cap. Raised caps take simulation time at Rhino
and Cheetah, so a heavy city can simulate more slowly, and `-MaxFPS:off` is the way
back.

scvk holds the frame rate to twice the display's refresh rate, as scd3d11 does with
`-VSync:off`. With VSync on, the refresh rate already keeps it lower, and the limit
only steps in when a graphics driver setting turns VSync off behind the game's back.
The region view and a paused city would otherwise run at well over a thousand frames a
second, which no display shows, which only makes heat, and at which the region view
lags and shakes while scrolling. Every refresh still gets a new frame, and
`-MaxFPS:off` lifts this limit too.

This lives in scvk because frame pacing and presentation are one concern. Once
the swapchain exists, the present mode and this cap have to agree, and keeping
them in separate plugins means two settings files that can contradict one
another.

scvk is more cautious than it strictly needs to be here. It requires game
version 641, and it reads each byte before changing it: if a byte does not hold
the value it expects, it leaves the byte alone and says so in the log instead of
overwriting whatever is actually there, so running both plugins is safe.

[scd3d11](https://github.com/caspervg/scd3d11) and SC4CPUOptions limit each frame's
simulation time by changing the code next to scvk's, and both work alongside it.

### Drawing over the game from another plugin

scvk.dll exports two functions that let another plugin draw over every frame, such as
an overlay made with Dear ImGui. They work like scd3d11's frame callback, with Vulkan in
place of Direct3D 11:

```c
BOOL __stdcall SCVKRegisterFrameCallback(SCVKFrameCallback callback, void* userData);
BOOL __stdcall SCVKUnregisterFrameCallback(SCVKFrameCallback callback, void* userData);
```

The callback runs on the game's main thread once a frame, after the game has drawn
everything including its interface. It gets the instance, device, queue and loader, and a
command buffer already inside a render pass on scvk's back buffer, which is copied into
the window right after. It runs once more, with the device idle, before scvk destroys a
device, which it does for every video mode the game sets. [`src/SCVKFrameCallback.h`](src/SCVKFrameCallback.h) is the whole contract
and depends on nothing else, so a plugin copies it as it is. There is no import library:
find `scvk.dll` with `GetModuleHandleW` and look the functions up with `GetProcAddress`.

## Building

Requires Visual Studio 2022 or later with the desktop C++ workload. The Vulkan
headers are in `vendor/vulkan`, so the Vulkan SDK is only needed for the validation
layers.

```
msbuild scvk.sln /p:Configuration=Release /p:Platform=Win32
```

SimCity 4 is a 32-bit process, so **Win32 is the only supported platform**.
There is deliberately no x64 configuration.

Warnings are strict and treated as errors, so a build that warns does not
finish.

### Vulkan SDK

scvk loads `vulkan-1.dll` by name rather than linking `vulkan-1.lib`, so the
SDK is only needed at build time and users do not need it installed. Nothing
Vulkan-specific ships with the DLL.

The build looks for the SDK in this order: an explicit
`/p:VulkanSdkDir=<root>`, then a `VULKAN_SDK_32` environment variable, then a
local `1.3.296.0` install, then `VULKAN_SDK`, and without any of them it uses the
headers in `vendor/vulkan`.

> **For validation layers, use SDK 1.3.296.0.** SimCity 4 is a 32-bit process,
> so the layers must be 32-bit to load into it, and 1.3.296.0 is the last
> release that ships 32-bit components at all. Later SDKs are 64-bit only and
> their layers will silently not load. Only the layers care; the headers are
> architecture independent, so a newer SDK still builds fine, just without
> validation.

Debug builds enable the validation layers when they are present and route
their output into `scvk.log`, which is the only channel visible when running
inside the game. Release builds enable neither. The layers check every draw,
which makes a Debug build many times slower, so measure performance in Release.

### Shaders

GLSL lives in `shaders/`. It is compiled to SPIR-V and embedded into
`src/ShaderBinaries.h`, which is **committed**, so building scvk needs no
shader compiler and the DLL ships no external shader files.

Regenerate only after changing a shader, with PowerShell or Python:

```
pwsh shaders/compile.ps1
python3 shaders/compile.py
```

### Linux

`tools/build-mingw.sh` builds the same 32-bit DLL on Linux with MinGW-w64, without the
game-side shadow modules, which hook the game with MSVC-only assembly. GitHub runs it
in both configurations on every push (`.github/workflows/mingw.yml`).
`tests/wine/run.sh` builds a harness that loads the DLL the way the game does and
checks every draw path pixel by pixel under Wine, without the game. The harness also
builds with Visual Studio and runs on Windows.

## Diagnostics

`tools/run-sc4.ps1` deploys a build, runs the game for a set time and collects
the log. Options are listed at the top of the script.

Launch with `-LogLevel:trace`, or set `LogLevel=trace` in `scvk.ini`, to see
everything the game asks of the renderer in `scvk.log`, and `debug` for the statistics
below without that. At either level a few screenshots (`scvk-frame-N.bmp`,
`scvk-region-N.bmp`) are saved beside it during a session, and Scroll Lock in game
saves one on demand, along with the saved scene and its depth (`scvk-key-N-*`).

Every 300 frames the log also notes the frame rate, the slowest frame and how
its time split between the game and scvk's own work (drawing, copying geometry,
textures, and waiting for the graphics card), how many textures are loaded and
how many were created, deleted or uploaded since the last note, how much
geometry was copied, how many blocks of graphics memory the textures share, how
many memory allocations scvk holds against the graphics driver's limit, and how
strong the game asked the building shadows to be.

When the game stops drawing for five seconds, the log says where it was. A stall while
the game works on its own, such as a city loading, is one line, and a stall inside
scvk is a warning with its call stack. A crash leaves the faulting address, the
registers and the stack in the log as well.

To see a debug view, put an empty file with one of these names next to
`scvk.dll`, and delete it to go back to normal:

- `scvk-debug-passes`: colours each draw by how it blends
- `scvk-debug-texture-colour` or `scvk-debug-texture-alpha`: the texture alone
- `scvk-debug-vertex-colour` or `scvk-debug-vertex-alpha`: the lit vertex
  colour alone
- `scvk-skip-cloud-shadows`: leaves out the cloud shadows
- `scvk-force-fog`: draws the fog the city view would use if its fog were on, which
  fades the far distance to white
- `scvk-validate-sync`: in Debug builds, also checks the GPU work is correctly
  ordered (slow)
- `scvk-record-tile-draws`: Scroll Lock also saves every recent draw of the
  parts of the scene the game redrew, and of the moving things drawn over it
  (`scvk-key-N-draws.bin`), which `tools/draw-records.py` reads, and its log
  lists what kinds of draws made up each redrawn part (slow)
- `scvk-small-texture-pools`: makes room for only 64 textures at a time before
  scvk has to set aside more, so an ordinary session tests that it does
- `scvk-prefer-integrated-gpu`: runs on the processor's built-in graphics instead
  of the graphics card, to test another maker's driver on the same machine

## Benchmark

`tools/benchmark.ps1` compares scvk with the game's own DirectX 7 driver on a city
of your choice, and with dgVoodoo 2 and scd3d11 when asked:

```
pwsh tools/benchmark.ps1 -Region "Blackfall" -City "Ostton" -Runs 2
```

Each run starts the game through Steam, which asks for a click, and the rest
happens by itself. The game runs in a 1920x1080 window, since DirectX 7 quits at
sizes past 2048. scvk opens the region and the city, pauses it and times every
frame through eight camera scenes: a still view, scrolling at each zoom level, a
full turn and a run of zoom changes. It then writes `scvk-benchmark.csv` and
quits. The runs alternate between the renderers, and
`tools/benchmark-report.py` turns them into average fps, 1% and 0.1% lows, frame
pacing and load times for each. Pacing covers the median and 99th percentile frame
time, stutters a minute and the average change from one frame to the next, since a few
long frames feel rough without moving the averages much.

`-Renderers` picks from `DirectX`, `dgVoodoo`, `scd3d11` and `scvk`. dgVoodoo needs
its `DDraw.dll` and `D3DImm.dll` in `Apps` beside `SimCity 4.exe` and DirectX needs
them gone, so the two go in separate sessions. scd3d11's DLL goes into Plugins for its
own runs only, copied from `-Scd3d11Path`. `-Variant` names runs that differ by a
launch option, so the report keeps them apart from the plain ones. With VSync on, the
lighter scenes sit at the monitor's refresh rate, so `-VSync:off -MaxFPS:off` shows how
far past it each renderer goes. `-GameArguments` only keeps its quotes when the script is called
from inside PowerShell:

```
& tools/benchmark.ps1 -City "Ostton" -Renderers DirectX, scvk, scd3d11 -Scd3d11Path <SCD3D11.dll> -GameArguments "-VSync:off", "-MaxFPS:off"
```

The other renderers' runs keep scvk loaded without its renderer, so all of them get
the same frame pacing fixes. Without them a paused city sits at 30 frames a second on
DirectX, and the comparison would measure that instead. A single run can also be
started by hand from the `[Benchmark]` section of `scvk.ini`.

Two runs each on Ostton with VSync off, an RTX 3070 and scvk 0.6.0, scd3d11 0.4.7 and
dgVoodoo 4.7.1, gave these average frame rates:

| Scene | DirectX | dgVoodoo | scd3d11 | scvk |
|---|---:|---:|---:|---:|
| close-still | 141 | 145 | 159 | 167 |
| close-scroll | 203 | 216 | 262 | 293 |
| near-scroll | 171 | 184 | 229 | 255 |
| middle-scroll | 144 | 168 | 215 | 234 |
| far-scroll | 110 | 135 | 194 | 204 |
| farthest-scroll | 92 | 120 | 158 | 174 |
| rotate | 175 | 220 | 259 | 279 |
| zoom | 148 | 228 | 286 | 308 |

scvk also had the best 1% and 0.1% lows in every scene, and the fewest stutters in all
but farthest-scroll, where it tied scd3d11. The gap is widest on the still view, at 7.5 stutters a minute against 49.5 on scd3d11 and
105 on DirectX. `-ViewportCull:off` scrolled 1 to 5% slower and no smoother.

## Installing

scvk needs Windows 10 or 11 or Linux through Wine or Proton, a graphics card with
Vulkan support and game version 641.

With [sc4pac](https://memo33.github.io/sc4pac/), install `aspct:scvk`. It uses the
`Plugins` folder in `Documents\SimCity 4` by default, so remove any copy from the
game's own `Plugins` folder first.

By hand, download the zip from the [releases page](https://github.com/aspctt/scvk/releases)
and copy `scvk.dll` into a `Plugins` folder, either the one in your SimCity 4
installation or the one in `Documents\SimCity 4`, but not both.

With `-UserDir`, the `Plugins` folder in that folder takes the place of the one in
`Documents\SimCity 4`, and a path with spaces needs quotes, as in
`-UserDir:"D:\My Games\SimCity 4\"`. Without them the game cuts the path at the first
space and looks in the wrong folder, so a `scvk.dll` there never loads.

That is all: the game picks scvk by default. On a machine without Vulkan, the game
keeps its own DirectX renderer.

With [sc4-graphics-options](https://github.com/0xC0000054/sc4-graphics-options),
both `Driver=DirectX` and `Driver=OpenGL` select scvk. With scd3d11 installed as
well, `DirectX` selects scd3d11 and `OpenGL` selects scvk. scvk draws in 32-bit
whatever `ColorDepth` says. Set it to 32 for windowed play: at 16, the game switches
to fullscreen whenever the desktop runs at a different depth, with any renderer.

With `Driver=DirectX` and no scd3d11, `SC4GraphicsOptions.log` says "Failed to set
the game's driver to DirectX." on every start. Nothing failed. scvk is drawing, but
it reports the OpenGL ID from either slot, which is what sc4-graphics-options
checks. `Driver=OpenGL` keeps that log quiet.

```ini
[GraphicsOptions]
Driver=OpenGL
ColorDepth=32
```

> **`Driver=OpenGL` does not select SC4's own unfinished OpenGL renderer.**
>
> This trips people up, because that renderer is famously broken and cannot
> start a game. But the game resolves a renderer by class ID, and the GZCOM
> hands out the highest-version registrant for a given class. scvk registers
> the OpenGL class ID at version 1000000 against the built-in driver's 0, so
> asking for OpenGL gets you scvk and the built-in driver never runs. SCGL
> works the same way, which is why graphics-options accepts `Driver=SCGL` as a
> literal alias for the same entry.
>
> The game starts a driver for every slot and keeps them all until it exits, so
> the log shows a second scvk driver that starts, never draws and shuts down at
> exit. That is the slot the game is not using.

A `scvk.log` file is written next to the DLL, falling back to the temp
directory if the Plugins folder is not writable. It opens with the game's command line
and the `scvk.ini` scvk read, or that there is none. `-LogLevel:<level>` sets how much
goes into it, from `trace` to `off`, and is `info` by default. When the game starts,
scvk looks over your setup and writes what it finds there: another driver drawing, a
plugin loaded twice or unable to load, an old SC4RenderServices, no 4GB patch,
compatibility mode and mistyped launch options or settings. Serious problems also show
in a dialog when the region view opens, and `DoctorDialog=false` in `scvk.ini` or
`-DoctorDialog:off` keeps them in the log. Paths in the log and the dialog show your
Windows account as `%USERPROFILE%` or `%USERNAME%`, so a log can be posted as it is.

`scvk.ini` is optional. scvk reads it from beside the DLL when it is there, for
`MaxFPS`, `VSync`, `LiveShadows`, `NightShadows`, `Use32BitDepth`, `LogLevel`,
`DoctorDialog` and the benchmark, and the [`scvk.ini`](scvk.ini) in the zip explains
each. sc4pac installs that file as
`scvk_sc4pacnew.ini`, so rename it to use it. A `scvk.ini` from 0.2 keeps working.

To turn scvk off without removing it, put a `scvk.ini` next to the DLL with
`Enabled=false` under `[Admin]`. The game itself reads that setting, so scvk is never
loaded at all. That is also the way back to the game's DirectX renderer.

## License

scvk is licensed under the **GNU Lesser General Public License, version 2.1 or
(at your option) any later version**. See [LICENSE](LICENSE).

You may link it dynamically with proprietary software such as SimCity 4, which
is the entire point of the LGPL. Changes to scvk itself must be shared under
the same terms.

Third-party sources are vendored in [`vendor/`](vendor/README.md), each
retaining its original notice:

- [gzcom-dll](https://github.com/SC4SDK/gzcom-dll) for the plugin ABI and
  driver interface declarations, LGPL-2.1-or-later
- [Scion](https://github.com/nsgomez/scion) for reference counting,
  LGPL-2.1-or-later
- [SCGL](https://github.com/nsgomez/scgl) for the driver extension interfaces
  and vertex format decoding, LGPL-2.1-or-later
- [ReShade](https://github.com/crosire/reshade)'s add-on API headers,
  BSD-3-Clause or MIT
- the [Vulkan headers](https://github.com/KhronosGroup/Vulkan-Headers), Apache-2.0

The live shadows, the ReShade integration, the watchdog and the thumbnail focus guard
come from [scd3d11](https://github.com/caspervg/scd3d11), LGPL-2.1-or-later.

Particular thanks to Nelson Gomez, whose SCGL is the reference implementation
that made the shape of this interface legible at all, to caspervg for scd3d11, and
to UlisseWolf, who ported its features to scvk. See [NOTICE](NOTICE).
