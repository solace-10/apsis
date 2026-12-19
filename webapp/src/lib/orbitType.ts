import type { SpaceObject } from '$lib/wasm/types';

const EARTH_MU = 398600.4418; // km^3/s^2
const EARTH_RADIUS = 6378.137; // km
const SECONDS_PER_DAY = 86400;

const LEO_MAX_SEMI_MAJOR_AXIS = EARTH_RADIUS + 2000; // km
const GEO_SEMI_MAJOR_AXIS = 42164; // km

// The IADC protected GEO region is +/-200 km and +/-15 degrees of latitude, and the catalogue agrees:
// the graveyard peak starts just above that band, and inclinations drop away sharply at 15 degrees
// as retired comsats drift. A wider +/-1% of period would be +/-281 km, and take in the graveyard.
const GEO_MAX_SEMI_MAJOR_AXIS_OFFSET = 200; // km
const GEO_MAX_INCLINATION = 15; // degrees
const GEO_MAX_ECCENTRICITY = 0.01;

const HEO_MIN_ECCENTRICITY = 0.25;

type MeanElements = Pick<SpaceObject, 'meanMotion' | 'eccentricity' | 'inclination'>;

/**
 * Classify from the mean elements rather than the current altitude, so the answer holds over the
 * whole orbit: a Molniya at perigee is still a Molniya.
 */
export function getOrbitType({ meanMotion, eccentricity, inclination }: MeanElements): string {
	if (eccentricity > HEO_MIN_ECCENTRICITY) return 'HEO';

	const radiansPerSecond = (meanMotion * 2 * Math.PI) / SECONDS_PER_DAY;
	const semiMajorAxis = Math.cbrt(EARTH_MU / radiansPerSecond ** 2);
	const geoOffset = semiMajorAxis - GEO_SEMI_MAJOR_AXIS;

	if (
		Math.abs(geoOffset) <= GEO_MAX_SEMI_MAJOR_AXIS_OFFSET &&
		eccentricity <= GEO_MAX_ECCENTRICITY &&
		inclination <= GEO_MAX_INCLINATION
	) {
		return 'GEO';
	}

	if (semiMajorAxis < LEO_MAX_SEMI_MAJOR_AXIS) return 'LEO';
	if (geoOffset < -GEO_MAX_SEMI_MAJOR_AXIS_OFFSET) return 'MEO';
	return 'High orbit';
}
