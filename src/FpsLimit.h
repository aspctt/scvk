/*
 * scvk - a native Vulkan renderer for SimCity 4
 *
 * Copyright (C) 2026 aspctt
 *
 * The simulation speed FPS caps and the addresses that hold them were
 * identified by caspervg's sc4-disable-fps-limits
 * (https://github.com/caspervg/sc4-disable-fps-limits), LGPL-2.1-or-later.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation, under
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

namespace scvk
{
	//// Public API

	/**
	 * Changes how SimCity 4 paces its frames.
	 *
	 * The game's simulator pads every frame with simulation and idle work until it has
	 * lasted 1000 / rate milliseconds, and at least 15 ms of it padding. The rate is the
	 * speed's cap, 30 at Turtle, 20 at Rhino and 15 at Cheetah, and a fixed 30 while the
	 * city is paused. Three changes, each a few bytes of the game's code:
	 *
	 * - A paused city's frames are no longer padded. The padding only gives the idle
	 *   agents time while nothing is simulated, and it held a paused city at 30 frames a
	 *   second.
	 * - The animation clock counts frames shorter than 2 ms as they are. It used to round
	 *   them up, so lot animations ran fast above 500 frames a second.
	 * - The speed caps become the main display's refresh rate, when it is above 30 Hz, or
	 *   what -MaxFPS:<n> or MaxFPS in scvk.ini asks for. Off or 0 keeps the game's caps.
	 *   Each is a one-byte immediate.
	 *
	 * The 15 ms minimum stays, which holds a running city near 60 frames a second whatever
	 * the cap. A raised cap still takes simulation time: with 10 ms of drawing, a Cheetah
	 * frame gave the simulation 56 ms of every 66, and a raised cap gives it 15 of every
	 * 25. A city heavy enough to use that time simulates more slowly.
	 *
	 * This lives in scvk because frame pacing and presentation are the same concern. A cap
	 * another plugin, such as caspervg's sc4-disable-fps-limits, has already changed is
	 * left as that plugin set it.
	 *
	 * Only game version 641 is changed, and only after the bytes at the target addresses
	 * are confirmed to hold what we expect. Calling it again changes nothing, since code
	 * already changed is left alone. The caps that still held the game's own values are
	 * scvk's from then on, which SetMaxFps changes again.
	 */
	void ApplyFpsLimitSettings(void);

	/**
	 * Whether -MaxFPS:off, or MaxFPS=off or 0 in scvk.ini or through SetMaxFps, asks scvk
	 * to leave the frame rate alone: the game keeps its speed caps, and presents are not
	 * held to twice the refresh rate. See PresentLimiter.
	 */
	bool IsMaxFpsOff(void);

	/**
	 * Whether -MaxFPS decided the choice for this launch, rather than scvk.ini or the
	 * default. SC4 Options API's Mod Options shows the setting as fixed while it is.
	 */
	bool IsMaxFpsSetByLaunchOption(void);

	/**
	 * Changes MaxFPS while the game runs, for SC4 Options API's Mod Options, which calls it
	 * on the game's thread between frames and saves the choice in scvk.ini itself. Takes
	 * what MaxFPS in scvk.ini takes: off or 0, screen, or a number up to 255.
	 *
	 * The present limit follows from the next present. The speed caps scvk owns change at
	 * once, back to 30, 20 and 15 for off, and an open city's current speed gets its new
	 * cap from the next frame (the simulator's own copy at +0x84, which the game's FPS
	 * cheat also writes). Caps another plugin such as sc4-disable-fps-limits changed stay
	 * as it set them, and on another build, or when ApplyFpsLimitSettings never ran (scvk
	 * not drawing, outside the DirectX benchmark), only the present
	 * limit follows. False, changing nothing, for a value that is none of those or when
	 * -MaxFPS fixed the setting for this launch.
	 */
	bool SetMaxFps(char const* value);
}
