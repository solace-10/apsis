/**
 * Svelte stores for Apsis game state.
 * Provides reactive access to game data from WASM module.
 */

import { writable, derived, type Readable } from 'svelte/store';
import { pandora } from '$pandora/pandora-bridge';
import type {
	SpaceObject,
	SpaceObjectGroup,
	SpaceObjectInterop,
	OverlayState,
	ApsisModule
} from '$lib/wasm/types';
import { fromInterop } from '$lib/wasm/types';
import { getModule, onStateChange, loadModule } from '$lib/wasm/module';

// Module instance store
const moduleStore = writable<ApsisModule | null>(null);

// Selected object store
const selectedObjectStore = writable<SpaceObject | null>(null);

// Groups store
const groupsStore = writable<SpaceObjectGroup[]>([]);

// Overlay state store
const overlayStore = writable<OverlayState>({
	grid: false,
	atmosphere: true,
	labels: true,
	orbits: true,
	groundTracks: false
});

// Module loading state
export const moduleLoading = writable<boolean>(true);
export const moduleError = writable<string | null>(null);

/**
 * Subscribe to the game's UI events (game/src/ui_events.cpp).
 */
export function setupWasmCallbacks(): void {
	pandora.on<SpaceObjectInterop>('spaceObjectSelected', (interop) =>
		selectedObjectStore.set(fromInterop(interop))
	);
	pandora.on<SpaceObjectInterop>('spaceObjectUpdated', (interop) =>
		selectedObjectStore.set(fromInterop(interop))
	);
	pandora.on('spaceObjectDeselected', () => selectedObjectStore.set(null));
	pandora.on<SpaceObjectGroup[]>('groupFiltersChanged', (groups) => groupsStore.set(groups));
}

function setGroupFilterEnabled(groupId: string, enabled: boolean): void {
	pandora.call('setGroupFilterEnabled', { groupId, enabled });
}

/**
 * Initialize the game stores by loading the WASM module.
 */
export async function initializeGame(): Promise<void> {
	moduleLoading.set(true);
	moduleError.set(null);

	try {
		const module = await loadModule();
		moduleStore.set(module);
		overlayStore.set(module.getOverlayState());

		onStateChange(() => {
			overlayStore.set(module.getOverlayState());
		});

		moduleLoading.set(false);
	} catch (err) {
		moduleError.set(err instanceof Error ? err.message : 'Failed to load module');
		moduleLoading.set(false);
	}
}

/**
 * Selected space object (readonly).
 */
export const selectedObject: Readable<SpaceObject | null> = {
	subscribe: selectedObjectStore.subscribe
};

/**
 * All object groups (readonly).
 */
export const groups: Readable<SpaceObjectGroup[]> = {
	subscribe: groupsStore.subscribe
};

/**
 * Visible groups only.
 */
export const visibleGroups: Readable<SpaceObjectGroup[]> = derived(groups, ($groups) =>
	$groups.filter((g) => g.visible)
);

/**
 * Overlay state (readonly).
 */
export const overlays: Readable<OverlayState> = {
	subscribe: overlayStore.subscribe
};

/**
 * Deselect the current space object.
 */
export function selectObject(id: number | null): void {
	if (id === null) {
		selectedObjectStore.set(null);
	}
}

/**
 * Toggle visibility of an object group.
 */
export function toggleGroupVisibility(groupId: string): void {
	let currentVisible = false;
	groups.subscribe((g) => {
		const group = g.find((gr) => gr.id === groupId);
		if (group) {
			currentVisible = group.visible;
		}
	})();
	setGroupFilterEnabled(groupId, !currentVisible);
}

/**
 * Set visibility of an object group.
 */
export function setGroupVisibility(groupId: string, visible: boolean): void {
	setGroupFilterEnabled(groupId, visible);
}

/**
 * Toggle an overlay.
 */
export function toggleOverlay(overlay: keyof OverlayState): void {
	const module = getModule();
	const currentState = module.getOverlayState();
	module.setOverlay(overlay, !currentState[overlay]);
}

/**
 * Set overlay state.
 */
export function setOverlay(overlay: keyof OverlayState, enabled: boolean): void {
	const module = getModule();
	module.setOverlay(overlay, enabled);
}
