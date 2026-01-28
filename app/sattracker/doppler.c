/**
 * Doppler Effect Calculations Implementation
 */

#include "doppler.h"
#include <stdio.h>
#include <math.h>

// ============================================================================
// Radial Velocity Calculation
// ============================================================================

double calculateRadialVelocity(const SatellitePosition *satPos,
                               const ObserverLocation *observer) {
    if (!satPos || !observer) {
        return 0.0;
    }

    // Get current Julian Date and GMST
    double jd = sgp4_unix_to_jd(satPos->timestamp);
    double gmst = sgp4_gstime(jd);

    // Convert observer position to ECI coordinates
    double obsLatRad = observer->latitude * SGP4_DEG2RAD;
    double obsLonRad = observer->longitude * SGP4_DEG2RAD;
    double obsAlt = observer->altitude / 1000.0;  // meters to km

    // Earth parameters
    double e2 = SGP4_EARTH_FLAT * (2.0 - SGP4_EARTH_FLAT);
    double sinLat = sin(obsLatRad);
    double cosLat = cos(obsLatRad);
    double N = SGP4_EARTH_RADIUS_KM / sqrt(1.0 - e2 * sinLat * sinLat);

    // Observer position in ECEF
    double obs_x_ecef = (N + obsAlt) * cosLat * cos(obsLonRad);
    double obs_y_ecef = (N + obsAlt) * cosLat * sin(obsLonRad);
    double obs_z_ecef = (N * (1.0 - e2) + obsAlt) * sinLat;

    // Rotate observer position from ECEF to ECI
    double cosGmst = cos(gmst);
    double sinGmst = sin(gmst);

    double obs_x = obs_x_ecef * cosGmst - obs_y_ecef * sinGmst;
    double obs_y = obs_x_ecef * sinGmst + obs_y_ecef * cosGmst;
    double obs_z = obs_z_ecef;

    // Observer velocity in ECI (due to Earth's rotation)
    // Earth's rotation rate: 7.2921150e-5 rad/s
    double omega_earth = 7.2921150e-5;
    double obs_vx = -omega_earth * obs_y;
    double obs_vy = omega_earth * obs_x;
    double obs_vz = 0.0;

    // Range vector from observer to satellite (ECI)
    double range_x = satPos->x - obs_x;
    double range_y = satPos->y - obs_y;
    double range_z = satPos->z - obs_z;
    double range_mag = sqrt(range_x*range_x + range_y*range_y + range_z*range_z);

    if (range_mag < 1.0) {
        return 0.0;  // Avoid division by zero
    }

    // Unit vector from observer to satellite
    double range_ux = range_x / range_mag;
    double range_uy = range_y / range_mag;
    double range_uz = range_z / range_mag;

    // Relative velocity (satellite velocity - observer velocity)
    double rel_vx = satPos->vx - obs_vx;
    double rel_vy = satPos->vy - obs_vy;
    double rel_vz = satPos->vz - obs_vz;

    // Radial velocity = dot product of relative velocity and range unit vector
    // Positive = satellite moving away from observer
    // Negative = satellite moving toward observer
    double radial_velocity = rel_vx * range_ux + rel_vy * range_uy + rel_vz * range_uz;

    // Note: We return NEGATIVE of this because we want positive = approaching
    // (higher frequency perceived by observer)
    return -radial_velocity;
}

// ============================================================================
// Doppler Shift Calculation
// ============================================================================

double calculateDopplerShift(const SatellitePosition *satPos,
                             const ObserverLocation *observer,
                             double nominalFreqHz) {
    // Get radial velocity (positive = approaching)
    double v_radial = calculateRadialVelocity(satPos, observer);

    // Doppler shift: df = f0 * (v / c)
    // Positive radial velocity (approaching) = positive Doppler (higher freq)
    double dopplerShift = nominalFreqHz * (v_radial / SPEED_OF_LIGHT_KMS);

    return dopplerShift;
}

// ============================================================================
// Frequency Corrections
// ============================================================================

double getReceiveFrequency(double nominalFreqHz, double dopplerShift) {
    // When receiving, the signal is shifted by the Doppler effect
    // We need to tune to the shifted frequency
    return nominalFreqHz + dopplerShift;
}

double getTransmitFrequency(double nominalFreqHz, double dopplerShift) {
    // When transmitting, we pre-compensate for Doppler
    // If satellite is approaching (positive Doppler), we transmit lower
    // so it arrives at the satellite at the correct frequency
    return nominalFreqHz - dopplerShift;
}

// ============================================================================
// Maximum Doppler Estimation
// ============================================================================

double estimateMaxDoppler(double nominalFreqHz, double altitudeKm) {
    // Maximum Doppler occurs at horizon crossing where satellite velocity
    // is nearly perpendicular to the line of sight but still has significant
    // radial component.

    // For a circular orbit, orbital velocity is:
    // v = sqrt(GM/r) where r = Earth radius + altitude

    double r = SGP4_EARTH_RADIUS_KM + altitudeKm;
    double v_orbital = sqrt(SGP4_MU / r);  // km/s

    // Maximum radial velocity is approximately the orbital velocity
    // times sin(angle) where angle depends on geometry.
    // For LEO satellites, a good approximation is ~90% of orbital velocity
    // at low elevation angles.

    double v_radial_max = v_orbital * 0.90;

    // Maximum Doppler
    double maxDoppler = nominalFreqHz * (v_radial_max / SPEED_OF_LIGHT_KMS);

    return fabs(maxDoppler);
}

// ============================================================================
// Helper: Print Doppler Information
// ============================================================================

void printDopplerInfo(const char *satName,
                      double nominalFreqMHz,
                      double dopplerHz,
                      double rxFreqHz) {
    // This is for debugging/serial output
    printf("%s Doppler:\r\n", satName);
    printf("  Nominal: %.4f MHz\r\n", nominalFreqMHz);
    printf("  Doppler: %+.1f Hz\r\n", dopplerHz);
    printf("  Rx Freq: %.6f MHz\r\n", rxFreqHz / 1e6);

    if (dopplerHz > 0) {
        printf("  Status: APPROACHING (tune higher)\r\n");
    } else if (dopplerHz < 0) {
        printf("  Status: RECEDING (tune lower)\r\n");
    } else {
        printf("  Status: AT CLOSEST APPROACH\r\n");
    }
}
