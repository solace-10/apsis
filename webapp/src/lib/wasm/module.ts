/**
 * WASM module wrapper with mock data for development.
 * Replace mock implementations with real embind calls when C++ bindings are ready.
 */

import type { OverlayState, ApsisModule } from './types';

let overlayState: OverlayState = {
	grid: false,
	atmosphere: true,
	labels: true,
	orbits: true,
	groundTracks: false
};

// State change callbacks
type StateChangeCallback = () => void;
const stateChangeCallbacks: StateChangeCallback[] = [];

function notifyStateChange(): void {
	for (const callback of stateChangeCallbacks) {
		callback();
	}
}

/**
 * Mock implementation of ApsisModule.
 * Replace with actual WASM module when C++ embind bindings are ready.
 */
export const mockModule: ApsisModule = {
	getOverlayState(): OverlayState {
		return { ...overlayState };
	},

	setOverlay(overlay: keyof OverlayState, enabled: boolean): void {
		overlayState[overlay] = enabled;
		notifyStateChange();
	},

	setTimeScale(_scale: number): void {
		notifyStateChange();
	},

	initCanvas(_canvas: HTMLCanvasElement): void {
		console.log('[Mock] Canvas initialized');
	},

	resize(_width: number, _height: number): void {
		// Mock: would resize render target
	}
};

/**
 * Subscribe to state changes.
 * Returns unsubscribe function.
 */
export function onStateChange(callback: StateChangeCallback): () => void {
	stateChangeCallbacks.push(callback);
	return () => {
		const index = stateChangeCallbacks.indexOf(callback);
		if (index >= 0) {
			stateChangeCallbacks.splice(index, 1);
		}
	};
}

/**
 * Get the current module instance.
 * In production, this would load and return the actual WASM module.
 */
export function getModule(): ApsisModule {
	return mockModule;
}

/**
 * Load the WASM module asynchronously.
 * For now, returns the mock module immediately.
 */
export async function loadModule(): Promise<ApsisModule> {
	// TODO: Replace with actual WASM loading:
	// const module = await import('/game.js');
	// return await module.default();
	return mockModule;
}
