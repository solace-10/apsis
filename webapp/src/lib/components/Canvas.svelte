<script lang="ts">
	import { onMount } from 'svelte';
	import { moduleLoading, moduleError, reportFatalError, setupWasmCallbacks } from '$lib/stores/game';

	let canvas: HTMLCanvasElement;
	let statusText = $state('Downloading...');
	let showOverlay = $state(true);

	const UNEXPECTED_ERROR = 'Apsis stopped working. Reload the page to try again.';

	async function hasWebGpu(): Promise<boolean> {
		const gpu = (navigator as unknown as { gpu?: { requestAdapter(): Promise<unknown> } }).gpu;
		// A browser can have WebGPU but no usable adapter, e.g. with hardware acceleration off.
		return !!(await gpu?.requestAdapter().catch(() => null));
	}

	onMount(async () => {
		// Set up before the first await: the listeners below cover load failures from here on.
		window.addEventListener('error', (e) => {
			// No error object means nothing threw, e.g. ResizeObserver loop notifications.
			if (e.error) reportFatalError(UNEXPECTED_ERROR);
		});
		// Failing to fetch or instantiate game.wasm, and aborts inside promise callbacks, land here.
		window.addEventListener('unhandledrejection', () => reportFatalError(UNEXPECTED_ERROR));

		if (!(await hasWebGpu())) {
			reportFatalError(
				"Apsis needs WebGPU, which isn't available here. Try the latest Chrome or Edge, and check that hardware acceleration is turned on."
			);
			return;
		}

		// Initialize C++ -> JS callbacks before loading WASM
		setupWasmCallbacks();
		// Set up the global Module object that Emscripten expects
		const Module = {
			print(...args: unknown[]) {
				console.log(...args);
			},
			canvas: canvas,
			setStatus(text: string) {
				if (!Module.setStatus.last) Module.setStatus.last = { time: Date.now(), text: '' };
				if (text === Module.setStatus.last.text) return;
				const m = text.match(/([^(]+)\((\d+(\.\d+)?)\/(\d+)\)/);
				const now = Date.now();
				if (m && now - Module.setStatus.last.time < 30) return;
				Module.setStatus.last.time = now;
				Module.setStatus.last.text = text;
				if (m) {
					text = m[1];
				}
				statusText = text;
				if (!text) {
					showOverlay = false;
					moduleLoading.set(false);
				}
			},
			totalDependencies: 0,
			monitorRunDependencies(left: number) {
				this.totalDependencies = Math.max(this.totalDependencies, left);
				Module.setStatus(
					left
						? 'Preparing... (' + (this.totalDependencies - left) + '/' + this.totalDependencies + ')'
						: 'All downloads complete.'
				);
			}
		} as typeof Module & { setStatus: { last?: { time: number; text: string } } };

		Module.setStatus('Downloading...');

		// Expose Module globally for Emscripten
		(window as unknown as { Module: typeof Module }).Module = Module;

		// Prevent context menu on right-click
		canvas.addEventListener('contextmenu', (e) => e.preventDefault());

		// Prevent middle-click default behavior
		canvas.addEventListener('auxclick', (e) => e.preventDefault());

		// Load the game.js script
		const script = document.createElement('script');
		script.src = '/game.js';
		script.async = true;
		script.onerror = () =>
			reportFatalError("Apsis couldn't load. Check your connection and reload the page.");
		document.body.appendChild(script);
	});

</script>

<canvas bind:this={canvas} id="canvas" class="game-canvas" tabindex="-1"></canvas>

{#if $moduleError}
	<div class="overlay error">
		<p role="alert">{$moduleError}</p>
	</div>
{:else if showOverlay}
	<div class="overlay">
		<div class="status">{statusText}</div>
	</div>
{/if}

<style>
	.game-canvas {
		position: absolute;
		top: 0;
		left: 0;
		width: 100%;
		height: 100%;
		display: block;
		border: none;
		background: #000;
	}

	.overlay {
		position: fixed;
		top: 0;
		left: 0;
		width: 100%;
		height: 100%;
		display: flex;
		flex-direction: column;
		justify-content: center;
		align-items: center;
		background: var(--ground);
		z-index: 10;
		pointer-events: none;
	}

	.overlay.error {
		pointer-events: auto;
	}

	.overlay.error p {
		max-width: 44ch;
		padding: 16px;
		font-size: 16px;
		line-height: 24px;
		text-align: center;
		overflow-wrap: anywhere;
		white-space: pre-line;
	}

	.status {
		font-size: 12px;
		line-height: 16px;
		font-weight: 800;
		letter-spacing: 0.16em;
		text-transform: uppercase;
	}
</style>
