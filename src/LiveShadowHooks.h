/*
 *  SCD3D11 - a free Direct3D 11 driver for SimCity 4's SimGL interface
 *  Copyright (C) 2026
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation, under
 *  version 2.1 of the License, or (at your option) any later version.
 */

#pragma once

//// Dependencies

#include <stdint.h>

/**
 * The game-side half of live shadows, opt-in with -LiveShadows:on.
 *
 * Prebuilt network pieces and True3D props are told apart here, and cVKDriver captures
 * their draws as indexed casters. The game's lighting is read here for the composite: the
 * direction its sun shines, its shadow colour and strength, and how much of the day is
 * left in them.
 *
 * Carried over from SCD3D11. Only game version 641 is changed.
 */
namespace scvk::LiveShadowHooks
{
	//// Public API

	/** Patches the game, when live shadows are switched on. Returns whether the hooks are in place. */
	bool Install(void);

	/** Puts the game's code back as it was. */
	void Uninstall(void);

	/** Whether the hooks are in place, which is what turns live shadows on. */
	bool Enabled(void);

	/**
	 * Whether the LiveShadows cheat or SetLiveShadowsEnabled has paused live shadows.
	 * Nothing casts live while they are, and the game draws its own shadows again, network
	 * shadow masks included.
	 */
	bool Paused(void);

	/** Pauses live shadows, or resumes them. Returns whether they are paused now. */
	bool TogglePause(void);

	/**
	 * Pauses or resumes live shadows, as the cheat does, and changes nothing when they are
	 * already so. Returns whether they are paused now, false without the hooks. Main
	 * thread, between frames: the network mask gate it writes runs there as the game draws.
	 */
	bool SetPaused(bool shouldPause);

	/**
	 * Turns live shadows on or off while the game runs, for SC4 Options API's Mod Options,
	 * which calls it on the game's thread between frames and saves the choice in scvk.ini.
	 *
	 * With the hooks in place, which takes live shadows on at start, it resumes or pauses
	 * them from the next frame, the same pause the LiveShadows cheat makes. Paused, SC4's
	 * own shadows come back, except its hill shading, which TerrainShadows keeps out of the
	 * terrain and model lighting until the next start. Without the hooks, turning them on
	 * waits for the next start. Returns whether the change took effect now: false when it
	 * waits, when another plugin kept the patches out, or when -LiveShadows fixed the
	 * setting for this launch.
	 */
	bool SetLiveShadowsEnabled(bool areEnabled);

	/**
	 * Whether a network piece mapped or dropped its shadow masks after the cheat, since the
	 * last call. Its terrain was drawn before it, so the view needs drawing again to show it.
	 */
	bool ConsumeMaskChange(void);

	/** Whether a prebuilt network piece or its model is being drawn on this thread. */
	bool NetworkDrawActive(void);

	/** Whether any relaxed prop's mesh has been recorded, cheap enough to ask on every draw. */
	bool HasPropMeshes(void);

	/** False when no recorded prop mesh has this many vertices, so a draw of that size cannot match and need not be hashed. */
	bool MayMatchPropMesh(uint32_t vertexCount);

	/** Whether a draw's mesh, hashed as RegisterPropMesh hashes it, is a relaxed prop's. */
	bool MatchPropSignature(uint64_t signature);

	/**
	 * Records a relaxed prop's mesh, from the position and coordinate streams the game hands
	 * AddShadow, for cVKDriver to recognise when the prop is drawn. ShadowRegistry falls back
	 * on it for a prop it cannot keep.
	 */
	void RegisterPropMesh(uint32_t count, void const* positions, void const* coordinates);

	/** The world direction the game's shadows travel, from its GetShadowDirection. */
	bool SunDirection(float direction[3]);

	/** The game's shadow colour and strength, as its GetShadowParams hands them out. */
	bool ShadowParams(float colour[3], float& strength);

	/** How much of the day the shadow tint carries, 0 at night to 1 by day. */
	bool ShadowDaylight(float& daylight);
}
