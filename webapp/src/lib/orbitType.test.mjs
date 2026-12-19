import assert from 'node:assert/strict';
import { test } from 'node:test';
import { getOrbitType } from './orbitType.ts';

// Real mean elements from the live catalogue, 2026-11-03: rev/day, eccentricity, degrees.
const cases = [
	['ISS (ZARYA)', 15.49154261, 0.0007124, 51.6331, 'LEO'],
	['NAVSTAR 38, GPS', 1.88695315, 0.0061889, 56.1374, 'MEO'],
	['GOES 16, station-kept GEO', 1.00270694, 0.0002613, 0.6814, 'GEO'],
	['ASTRA 1KR, station-kept GEO', 1.0027075, 0.000376, 0.8272, 'GEO'],
	['MOLNIYA 2-10', 2.01157315, 0.6661683, 65.1982, 'HEO'],
	['ARIANE 5 R/B, GTO', 2.27311137, 0.716382, 5.5278, 'HEO'],
	['INTELSAT 901, graveyard', 0.98821387, 0.0000982, 1.6176, 'High orbit'],
	['BEIDOU 5-like IGSO, synchronous but inclined', 1.0027, 0.005, 54.3, 'High orbit']
];

for (const [name, meanMotion, eccentricity, inclination, expected] of cases) {
	test(name, () => {
		assert.equal(getOrbitType({ meanMotion, eccentricity, inclination }), expected);
	});
}

test('a retired GEO comsat drifting in inclination is still GEO', () => {
	assert.equal(getOrbitType({ meanMotion: 1.0027, eccentricity: 0.0005, inclination: 14 }), 'GEO');
});
