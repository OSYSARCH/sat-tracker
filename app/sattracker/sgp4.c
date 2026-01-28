/**
 * SGP4 Satellite Propagation - Simplified Implementation
 * Based on SpaceTrack Report #3 and Vallado's revisited algorithms
 */

#include "sgp4.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

// ============================================================================
// Constants
// ============================================================================

#define XKE     0.07436685316871385  // sqrt(GM) in Earth radii^1.5 / min
#define XKMPER  6378.135             // Earth radius km
#define XJ2     1.082616e-3
#define XJ3     -2.53881e-6
#define XJ4     -1.65597e-6
#define AE      1.0                  // Earth radius in Earth radii (=1)
// CK2 is J2 coefficient for secular perturbations (in Earth radii units)
#define CK2     (0.5 * XJ2 * AE * AE)  // = 5.413080e-4
#define CK4     (-0.375 * XJ4 * AE * AE * AE * AE)
#define QOMS2T  1.88027916e-9
#define S       1.01222928

// ============================================================================
// Helper: Parse TLE exponential format (e.g., " 12345-4" -> 0.12345e-4)
// ============================================================================

static double parseTleFloat(const char *str, int len) {
    char buf[16];
    strncpy(buf, str, len);
    buf[len] = '\0';

    // Find the implicit decimal and exponent
    double mantissa = 0;
    int exp = 0;
    int expSign = 1;
    int sign = 1;
    int i = 0;

    // Skip spaces
    while (i < len && buf[i] == ' ') i++;

    // Check sign
    if (buf[i] == '-') { sign = -1; i++; }
    else if (buf[i] == '+') { i++; }

    // Read digits as 0.xxxxx
    double divisor = 10.0;
    while (i < len && buf[i] >= '0' && buf[i] <= '9') {
        mantissa += (buf[i] - '0') / divisor;
        divisor *= 10.0;
        i++;
    }

    // Check for exponent sign
    if (i < len && (buf[i] == '-' || buf[i] == '+')) {
        expSign = (buf[i] == '-') ? -1 : 1;
        i++;
    }

    // Read exponent
    while (i < len && buf[i] >= '0' && buf[i] <= '9') {
        exp = exp * 10 + (buf[i] - '0');
        i++;
    }

    return sign * mantissa * pow(10.0, expSign * exp);
}

// ============================================================================
// TLE Parsing
// ============================================================================

int sgp4_parse_tle(const char *line0, const char *line1, const char *line2, TLEData *tle) {
    if (!tle || !line1 || !line2) return -1;

    memset(tle, 0, sizeof(TLEData));

    // Copy name
    if (line0) {
        strncpy(tle->name, line0, 24);
        tle->name[24] = '\0';
        // Trim
        for (int i = strlen(tle->name) - 1; i >= 0 && tle->name[i] == ' '; i--)
            tle->name[i] = '\0';
    }

    if (line1[0] != '1' || line2[0] != '2') return -2;

    char buf[16];

    // Epoch year (columns 19-20)
    strncpy(buf, line1 + 18, 2); buf[2] = '\0';
    tle->epochYear = atoi(buf);
    if (tle->epochYear < 57) tle->epochYear += 2000;
    else tle->epochYear += 1900;

    // Epoch day (columns 21-32)
    strncpy(buf, line1 + 20, 12); buf[12] = '\0';
    tle->epochDay = atof(buf);

    // BSTAR (columns 54-61)
    tle->bstar = parseTleFloat(line1 + 53, 8);

    // Inclination (columns 9-16 of line 2)
    strncpy(buf, line2 + 8, 8); buf[8] = '\0';
    tle->inclo = atof(buf) * SGP4_DEG2RAD;

    // RAAN (columns 18-25 of line 2)
    strncpy(buf, line2 + 17, 8); buf[8] = '\0';
    tle->nodeo = atof(buf) * SGP4_DEG2RAD;

    // Eccentricity (columns 27-33 of line 2, implied decimal)
    strncpy(buf, line2 + 26, 7); buf[7] = '\0';
    tle->ecco = atof(buf) * 1e-7;

    // Argument of perigee (columns 35-42 of line 2)
    strncpy(buf, line2 + 34, 8); buf[8] = '\0';
    tle->argpo = atof(buf) * SGP4_DEG2RAD;

    // Mean anomaly (columns 44-51 of line 2)
    strncpy(buf, line2 + 43, 8); buf[8] = '\0';
    tle->mo = atof(buf) * SGP4_DEG2RAD;

    // Mean motion rev/day (columns 53-63 of line 2)
    strncpy(buf, line2 + 52, 11); buf[11] = '\0';
    double n0 = atof(buf);  // rev/day

    // Convert to rad/min
    tle->no_kozai = n0 * SGP4_TWOPI / 1440.0;

    // Calculate epoch Unix time
    // Use a direct calculation to avoid mktime() timezone issues on embedded systems
    // Unix epoch for Jan 1, 2000 00:00:00 UTC = 946684800
    // Days from Jan 1, 2000 to Jan 1 of epochYear
    int year = tle->epochYear;
    int days_since_2000 = 0;
    for (int y = 2000; y < year; y++) {
        days_since_2000 += (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 366 : 365;
    }
    tle->epochUnix = 946684800 + (time_t)(days_since_2000 * 86400) + (time_t)((tle->epochDay - 1.0) * 86400.0);

    return 0;
}

// ============================================================================
// SGP4 Init
// ============================================================================

int sgp4_init(TLEData *tle) {
    if (!tle) return -1;

    double cosio = cos(tle->inclo);
    double cosio2 = cosio * cosio;

    double a1 = pow(XKE / tle->no_kozai, 2.0/3.0);
    double d1 = 0.75 * XJ2 * (3.0 * cosio2 - 1.0) / (sqrt(1.0 - tle->ecco * tle->ecco) * (1.0 - tle->ecco * tle->ecco));
    double del = d1 / (a1 * a1);
    double a0 = a1 * (1.0 - del * (1.0/3.0 + del * (1.0 + 134.0/81.0 * del)));
    double del0 = d1 / (a0 * a0);
    tle->no_unkozai = tle->no_kozai / (1.0 + del0);

    tle->a = pow(XKE / tle->no_unkozai, 2.0/3.0);

    // Store commonly used values
    tle->x1mth2 = 1.0 - cosio2;
    tle->x7thm1 = 7.0 * cosio2 - 1.0;

    return 0;
}

// ============================================================================
// SGP4 Propagation
// ============================================================================

int sgp4_propagate(TLEData *tle, time_t time, SatellitePosition *pos) {
    if (!tle || !pos) return -1;

    // Time since epoch in minutes
    double tsince = (double)(time - tle->epochUnix) / 60.0;

    double cosio = cos(tle->inclo);
    double sinio = sin(tle->inclo);
    double cosio2 = cosio * cosio;

    double a = tle->a;
    double e = tle->ecco;
    double p = a * (1.0 - e * e);

    // Secular effects
    double xnodp = tle->no_unkozai;
    double c1 = CK2 * 1.5;
    double c2 = c1 / p / p;

    double xmdot = xnodp * (1.0 + c2 * (sqrt(1.0 - e*e) * (-0.5 + 1.5*cosio2)));
    double omgdot = -c2 * xnodp * (1.0 - 5.0 * cosio2);
    double xnodot = -2.0 * c2 * xnodp * cosio;

    // Update for secular effects
    double xmp = tle->mo + xmdot * tsince;
    double omgadf = tle->argpo + omgdot * tsince;
    double xnode = tle->nodeo + xnodot * tsince;

    // Solve Kepler's equation
    double u = fmod(xmp, SGP4_TWOPI);
    if (u < 0) u += SGP4_TWOPI;

    double eo1 = u;
    for (int i = 0; i < 10; i++) {
        double sineo1 = sin(eo1);
        double coseo1 = cos(eo1);
        double f = u - eo1 + e * sineo1;
        double fp = -1.0 + e * coseo1;
        double delta = -f / fp;
        eo1 += delta;
        if (fabs(delta) < 1e-12) break;
    }

    double sineo1 = sin(eo1);
    double coseo1 = cos(eo1);

    // True anomaly
    double sinv = sqrt(1.0 - e*e) * sineo1 / (1.0 - e * coseo1);
    double cosv = (coseo1 - e) / (1.0 - e * coseo1);
    double v = atan2(sinv, cosv);

    // Radius
    double r = a * (1.0 - e * coseo1);

    // Argument of latitude
    double su = v + omgadf;
    double sin_su = sin(su);
    double cos_su = cos(su);

    // Position in orbital plane
    double xn = XKE / pow(a, 1.5);
    double rdot = xn * a * e * sineo1 / sqrt(1.0 - e*e);
    double rfdot = xn * a * sqrt(1.0 - e*e) / r;

    // Orientation vectors
    double sin_node = sin(xnode);
    double cos_node = cos(xnode);

    double ux = cos_node * cos_su - sin_node * sin_su * cosio;
    double uy = sin_node * cos_su + cos_node * sin_su * cosio;
    double uz = sin_su * sinio;

    double vx = -cos_node * sin_su - sin_node * cos_su * cosio;
    double vy = -sin_node * sin_su + cos_node * cos_su * cosio;
    double vz = cos_su * sinio;

    // Position and velocity (Earth radii and Earth radii/min)
    pos->x = r * ux * XKMPER;
    pos->y = r * uy * XKMPER;
    pos->z = r * uz * XKMPER;
    pos->vx = (rdot * ux + rfdot * vx) * XKMPER / 60.0;
    pos->vy = (rdot * uy + rfdot * vy) * XKMPER / 60.0;
    pos->vz = (rdot * uz + rfdot * vz) * XKMPER / 60.0;

    pos->timestamp = time;

    // Convert to geodetic
    sgp4_eci_to_geodetic(pos);

    return 0;
}

// ============================================================================
// Time Utilities
// ============================================================================

double sgp4_unix_to_jd(time_t unix_time) {
    return 2440587.5 + (double)unix_time / 86400.0;
}

time_t sgp4_jd_to_unix(double jd) {
    return (time_t)((jd - 2440587.5) * 86400.0);
}

double sgp4_gstime(double jd) {
    double tut1 = (jd - 2451545.0) / 36525.0;
    double gmst = 67310.54841 + (876600.0 * 3600.0 + 8640184.812866) * tut1
                  + 0.093104 * tut1 * tut1
                  - 6.2e-6 * tut1 * tut1 * tut1;
    gmst = fmod(gmst * SGP4_DEG2RAD / 240.0, SGP4_TWOPI);
    if (gmst < 0.0) gmst += SGP4_TWOPI;
    return gmst;
}

// ============================================================================
// ECI to Geodetic Conversion
// ============================================================================

void sgp4_eci_to_geodetic(SatellitePosition *pos) {
    if (!pos) return;

    double jd = sgp4_unix_to_jd(pos->timestamp);
    double gmst = sgp4_gstime(jd);

    // ECI to ECEF rotation
    double c = cos(gmst);
    double s = sin(gmst);
    double x = pos->x * c + pos->y * s;
    double y = -pos->x * s + pos->y * c;
    double z = pos->z;

    // ECEF to geodetic (WGS84)
    double a = 6378.137;
    double f = 1.0 / 298.257223563;
    double e2 = f * (2.0 - f);

    pos->longitude = atan2(y, x) * SGP4_RAD2DEG;

    double r = sqrt(x*x + y*y);
    double lat = atan2(z, r);

    // Iterate for latitude
    for (int i = 0; i < 10; i++) {
        double sinlat = sin(lat);
        double N = a / sqrt(1.0 - e2 * sinlat * sinlat);
        lat = atan2(z + e2 * N * sinlat, r);
    }

    pos->latitude = lat * SGP4_RAD2DEG;

    double sinlat = sin(lat);
    double N = a / sqrt(1.0 - e2 * sinlat * sinlat);
    pos->altitude = r / cos(lat) - N;
}

// ============================================================================
// Topocentric Position (Az/El/Range)
// ============================================================================

void calculateTopocentricPosition(const SatellitePosition *sat,
                                  const ObserverLocation *obs,
                                  float *az, float *el, float *range) {
    if (!sat || !obs || !az || !el || !range) return;

    double jd = sgp4_unix_to_jd(sat->timestamp);
    double gmst = sgp4_gstime(jd);

    // Observer position in ECEF
    double lat = obs->latitude * SGP4_DEG2RAD;
    double lon = obs->longitude * SGP4_DEG2RAD;
    double alt = obs->altitude / 1000.0;  // m to km

    double a = 6378.137;
    double f = 1.0 / 298.257223563;
    double e2 = f * (2.0 - f);

    double sinlat = sin(lat);
    double coslat = cos(lat);
    double N = a / sqrt(1.0 - e2 * sinlat * sinlat);

    // Observer ECEF
    double obs_x = (N + alt) * coslat * cos(lon);
    double obs_y = (N + alt) * coslat * sin(lon);
    double obs_z = (N * (1.0 - e2) + alt) * sinlat;

    // Satellite ECI to ECEF
    double c = cos(gmst);
    double s = sin(gmst);
    double sat_x = sat->x * c + sat->y * s;
    double sat_y = -sat->x * s + sat->y * c;
    double sat_z = sat->z;

    // Range vector ECEF
    double dx = sat_x - obs_x;
    double dy = sat_y - obs_y;
    double dz = sat_z - obs_z;

    *range = sqrt(dx*dx + dy*dy + dz*dz);

    // To topocentric (South-East-Zenith)
    double sinlon = sin(lon);
    double coslon = cos(lon);

    double top_s = sinlat * coslon * dx + sinlat * sinlon * dy - coslat * dz;
    double top_e = -sinlon * dx + coslon * dy;
    double top_z = coslat * coslon * dx + coslat * sinlon * dy + sinlat * dz;

    // Azimuth (from North, clockwise)
    double azimuth = atan2(top_e, -top_s);
    if (azimuth < 0) azimuth += SGP4_TWOPI;
    *az = (float)(azimuth * SGP4_RAD2DEG);

    // Elevation
    *el = (float)(asin(top_z / (double)*range) * SGP4_RAD2DEG);
}

// ============================================================================
// Pass Prediction - Find AOS/LOS times
// ============================================================================

// Helper: get elevation at a given time
static float getElevationAtTime(TLEData *tle, const ObserverLocation *obs, time_t t) {
    SatellitePosition pos;
    float az, el, range;

    if (sgp4_propagate(tle, t, &pos) != 0) {
        return -90.0f;  // Error - return below horizon
    }

    calculateTopocentricPosition(&pos, obs, &az, &el, &range);
    return el;
}

time_t findNextAOS(TLEData *tle, const ObserverLocation *obs, time_t startTime,
                   float minElevation, int maxSeconds) {
    // Coarse search: step by 60 seconds to find approximate AOS
    int step = 60;
    time_t t = startTime;
    time_t endTime = startTime + maxSeconds;

    float prevEl = getElevationAtTime(tle, obs, t);

    // If already visible, we need to find LOS first, then next AOS
    if (prevEl > minElevation) {
        // Find LOS first
        time_t los = findNextLOS(tle, obs, t, minElevation, maxSeconds / 2);
        if (los == 0) return 0;
        t = los + 60;  // Start searching after LOS
        prevEl = getElevationAtTime(tle, obs, t);
    }

    // Coarse search for rise
    while (t < endTime) {
        float el = getElevationAtTime(tle, obs, t);

        if (prevEl <= minElevation && el > minElevation) {
            // Found approximate AOS, refine with binary search
            time_t lo = t - step;
            time_t hi = t;

            while (hi - lo > 1) {
                time_t mid = (lo + hi) / 2;
                float midEl = getElevationAtTime(tle, obs, mid);
                if (midEl > minElevation) {
                    hi = mid;
                } else {
                    lo = mid;
                }
            }
            return hi;
        }

        prevEl = el;
        t += step;
    }

    return 0;  // Not found
}

time_t findNextLOS(TLEData *tle, const ObserverLocation *obs, time_t startTime,
                   float minElevation, int maxSeconds) {
    // Coarse search: step by 30 seconds
    int step = 30;
    time_t t = startTime;
    time_t endTime = startTime + maxSeconds;

    float prevEl = getElevationAtTime(tle, obs, t);

    // If not visible, return 0
    if (prevEl <= minElevation) {
        return 0;
    }

    // Search for set
    while (t < endTime) {
        t += step;
        float el = getElevationAtTime(tle, obs, t);

        if (prevEl > minElevation && el <= minElevation) {
            // Found approximate LOS, refine with binary search
            time_t lo = t - step;
            time_t hi = t;

            while (hi - lo > 1) {
                time_t mid = (lo + hi) / 2;
                float midEl = getElevationAtTime(tle, obs, mid);
                if (midEl > minElevation) {
                    lo = mid;
                } else {
                    hi = mid;
                }
            }
            return hi;
        }

    }

    return 0;  // Not found (pass longer than maxSeconds)
}
