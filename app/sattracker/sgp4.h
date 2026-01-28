/**
 * SGP4 Satellite Propagation Model
 *
 * Simplified General Perturbations model for predicting satellite positions.
 * This is a simplified implementation suitable for embedded systems.
 */

#ifndef SGP4_H
#define SGP4_H

#include <stdint.h>
#include <time.h>
#include <math.h>

// ============================================================================
// Constants
// ============================================================================

#define SGP4_PI          3.14159265358979323846
#define SGP4_TWOPI       (2.0 * SGP4_PI)
#define SGP4_DEG2RAD     (SGP4_PI / 180.0)
#define SGP4_RAD2DEG     (180.0 / SGP4_PI)

// WGS84 Earth parameters
#define SGP4_EARTH_RADIUS_KM  6378.137       // Equatorial radius (km)
#define SGP4_EARTH_FLAT       (1.0/298.257223563)  // Flattening
#define SGP4_MU              398600.4418     // Gravitational parameter (km³/s²)
#define SGP4_J2              0.00108262998905  // Second zonal harmonic
#define SGP4_J3              -0.00000253215306  // Third zonal harmonic
#define SGP4_J4              -0.00000161098761  // Fourth zonal harmonic

// Derived constants
#define SGP4_XKE             0.0743669161331734  // sqrt(GM) in earth radii^1.5/min
#define SGP4_CK2             (0.5 * SGP4_J2 * SGP4_EARTH_RADIUS_KM * SGP4_EARTH_RADIUS_KM)
#define SGP4_CK4             (-0.375 * SGP4_J4 * pow(SGP4_EARTH_RADIUS_KM, 4))
#define SGP4_QOMS2T          1.880279159015270643865e-09
#define SGP4_S               1.01222928

// Time constants
#define SGP4_MIN_PER_DAY     1440.0
#define SGP4_SEC_PER_DAY     86400.0

// ============================================================================
// Data structures
// ============================================================================

/**
 * Two-Line Element (TLE) set parsed and preprocessed for SGP4
 */
typedef struct {
    // Identification
    char name[25];
    uint32_t catalogNumber;
    char classification;
    int launchYear;
    int launchNumber;
    char launchPiece[4];

    // Epoch
    int epochYear;
    double epochDay;       // Day of year with fractional day
    time_t epochUnix;      // Unix timestamp of epoch

    // Mean motion derivatives
    double ndot;           // First derivative of mean motion (rev/day²)
    double nddot;          // Second derivative of mean motion (rev/day³)

    // BSTAR drag term
    double bstar;

    // Orbital elements at epoch
    double inclo;          // Inclination (radians)
    double nodeo;          // Right ascension of ascending node (radians)
    double ecco;           // Eccentricity
    double argpo;          // Argument of perigee (radians)
    double mo;             // Mean anomaly (radians)
    double no_kozai;       // Mean motion (radians/minute) - Kozai convention

    // Preprocessed SGP4 parameters (calculated once during init)
    double a;              // Semi-major axis
    double alta;           // Apogee altitude
    double altp;           // Perigee altitude
    double no_unkozai;     // Mean motion (radians/minute) - un-Kozai'd

    // Internal SGP4 variables
    double d2, d3, d4;
    double t2cof, t3cof, t4cof, t5cof;
    double x1mth2, x7thm1;
    double mdot, nodedot, argpdot;
    double xlcof, aycof;
    double delmo, sinmo;
    double eta, etasq;
    double omgcof, xmcof, xnodcf;
    double cc1, cc4, cc5;

    int method;            // 0 = SGP4, 1 = SDP4 (deep space)
    int error;             // Error code

} TLEData;

/**
 * Satellite position in Earth-Centered Inertial (ECI) coordinates
 */
typedef struct {
    double x, y, z;        // Position (km)
    double vx, vy, vz;     // Velocity (km/s)
    time_t timestamp;

    // Geodetic coordinates (calculated from ECI)
    double latitude;       // degrees
    double longitude;      // degrees
    double altitude;       // km above ellipsoid
} SatellitePosition;

/**
 * Observer location on Earth's surface
 */
typedef struct {
    double latitude;       // degrees
    double longitude;      // degrees
    double altitude;       // meters above sea level
} ObserverLocation;

// ============================================================================
// Function prototypes
// ============================================================================

/**
 * Parse a TLE from standard two-line format
 *
 * @param line0 Name line (optional, can be NULL)
 * @param line1 First line of TLE
 * @param line2 Second line of TLE
 * @param tle   Output TLE structure
 * @return 0 on success, error code otherwise
 */
int sgp4_parse_tle(const char *line0, const char *line1, const char *line2, TLEData *tle);

/**
 * Initialize SGP4 propagator for a TLE
 * Must be called after parsing and before propagation
 *
 * @param tle TLE structure to initialize
 * @return 0 on success, error code otherwise
 */
int sgp4_init(TLEData *tle);

/**
 * Propagate satellite position to given time
 *
 * @param tle      Initialized TLE structure
 * @param time     Target time (Unix timestamp)
 * @param pos      Output position structure
 * @return 0 on success, error code otherwise
 */
int sgp4_propagate(TLEData *tle, time_t time, SatellitePosition *pos);

/**
 * Convert ECI position to geodetic coordinates
 *
 * @param pos Position structure (ECI coords in, geodetic added)
 */
void sgp4_eci_to_geodetic(SatellitePosition *pos);

/**
 * Calculate topocentric position (azimuth, elevation, range) from observer
 *
 * @param pos       Satellite position in ECI
 * @param observer  Observer location
 * @param azimuth   Output azimuth (degrees, 0=North, 90=East)
 * @param elevation Output elevation (degrees, 0=horizon, 90=zenith)
 * @param range     Output slant range (km)
 */
void calculateTopocentricPosition(const SatellitePosition *pos,
                                  const ObserverLocation *observer,
                                  float *azimuth, float *elevation, float *range);

/**
 * Convert Unix timestamp to Julian Date
 */
double sgp4_unix_to_jd(time_t unix_time);

/**
 * Convert Julian Date to Unix timestamp
 */
time_t sgp4_jd_to_unix(double jd);

/**
 * Get Greenwich Mean Sidereal Time for given Julian Date
 */
double sgp4_gstime(double jd);

/**
 * Find next AOS (Acquisition of Signal) time
 * Searches forward from startTime to find when satellite rises above minElevation
 *
 * @param tle          TLE data
 * @param obs          Observer location
 * @param startTime    Start searching from this time
 * @param minElevation Minimum elevation in degrees (typically 0-5)
 * @param maxSeconds   Maximum time to search (typically 24h = 86400)
 * @return Unix timestamp of AOS, or 0 if not found within maxSeconds
 */
time_t findNextAOS(TLEData *tle, const ObserverLocation *obs, time_t startTime,
                   float minElevation, int maxSeconds);

/**
 * Find next LOS (Loss of Signal) time
 * Searches forward from startTime to find when satellite drops below minElevation
 *
 * @param tle          TLE data
 * @param obs          Observer location
 * @param startTime    Start searching from this time
 * @param minElevation Minimum elevation in degrees
 * @param maxSeconds   Maximum time to search
 * @return Unix timestamp of LOS, or 0 if not found within maxSeconds
 */
time_t findNextLOS(TLEData *tle, const ObserverLocation *obs, time_t startTime,
                   float minElevation, int maxSeconds);

#endif // SGP4_H
