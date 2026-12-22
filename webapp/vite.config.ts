import { sveltekit } from '@sveltejs/kit/vite';
import { defineConfig } from 'vite';

export default defineConfig({
	plugins: [sveltekit()],
	server: {
		port: 6173,
		fs: {
			// The dev server may serve $pandora (svelte.config.js), which is outside the webapp.
			allow: ['../pandora/src/ui']
		}
	}
});
