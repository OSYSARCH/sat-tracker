/**
 * Doppler Effect Calculations for Satellite Tracking
 *
 * Calculates frequency shift due to relative motion between
 * satellite and ground observer.
 */

#ifndef DOPPLER_H
#define DOPPLER_H

#include "sgp4.h"

// Speed of light in km/s
#define SPEED_OF_LIGHT_KMS  299792.458

/**
 * Calculate Doppler shift for a satellite signal
 *
 * The Doppler shift is calculated based on the radial velocity
 * (rate of change of range) between the satellite and observer.
 *
 * Formula: df = f0 * (v_radial / c)
 *
 * Where:
 *   df = Doppler shift (Hz)
 *   f0 = nominal frequency (Hz)
 *   v_radial = radial velocity (km/s, positive = approaching)
 *   c = speed of light (km/s)
 *
 * Sign convention:
 *   Positive Doppler = satellite approaching = higher frequency
 *   Negative Doppler = satellite receding = lower frequency
 *
 * @param satPos       Satellite position and velocity (ECI)
 * @param observer     Observer location on Earth
 * @param nominalFreq  Nominal signal frequency (Hz)
 * @return Doppler shift in Hz (positive = approaching)
 */
double calculateDopplerShift(const SatellitePosition *satPos,
                             const ObserverLocation *observer,
                             double nominalFreqHz);

/**
 * Calculate radial velocity between satellite and observer
 *
 * @param satPos    Satellite position and velocity (ECI)
 * @param observer  Observer location on Earth
 * @return Radial velocity in km/s (positive = approaching)
 */
double calculateRadialVelocity(const SatellitePosition *satPos,
                               const ObserverLocation *observer);

/**
 * Get receive frequency (downlink with Doppler compensation)
 *
 * When receiving a satellite signal, you need to tune your
 * receiver HIGHER when the satellite is approaching (positive Doppler)
 * and LOWER when receding (negative Doppler).
 *
 * @param nominalFreq  Satellite's nominal transmit frequency (Hz)
 * @param dopplerShift Calculated Doppler shift (Hz)
 * @return Frequency to tune receiver to (Hz)
 */
double getReceiveFrequency(double nominalFreqHz, double dopplerShift);

/**
 * Get transmit frequency (uplink with Doppler pre-compensation)
 *
 * When transmitting to a satellite, you need to transmit LOWER
 * when the satellite is approaching, so it receives your signal
 * at the correct frequency after Doppler shift.
 *
 * @param nominalFreq  Satellite's nominal receive frequency (Hz)
 * @param dopplerShift Calculated Doppler shift (Hz)
 * @return Frequency to transmit on (Hz)
 */
double getTransmitFrequency(double nominalFreqHz, double dopplerShift);

/**
 * Estimate maximum Doppler shift for a given frequency and satellite altitude
 *
 * LEO satellites at ~400km typically see max Doppler of:
 *   ~3.4 kHz at 145 MHz
 *   ~10 kHz at 436 MHz
 *
 * @param nominalFreq    Nominal frequency (Hz)
 * @param altitudeKm     Satellite altitude (km)
 * @return Maximum expected Doppler shift (Hz)
 */
double estimateMaxDoppler(double nominalFreqHz, double altitudeKm);

#endif // DOPPLER_H
