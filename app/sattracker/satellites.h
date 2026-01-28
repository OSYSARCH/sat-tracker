/**
 * Satellite Definitions and TLE Data
 *
 * Defines popular VHF/UHF FM amateur radio satellites suitable for
 * handheld transceivers and portable operation.
 */

#ifndef SATELLITES_H
#define SATELLITES_H

#include <stdbool.h>
#include "sgp4.h"

// Number of tracked satellites
#define NUM_SATELLITES 22

// Satellite indices
#define SAT_ISS       0
#define SAT_SO50      1
#define SAT_AO91      2
#define SAT_AO27      3
#define SAT_AO85      4
#define SAT_AO95      5
#define SAT_JY1SAT    6
#define SAT_AO123     7
#define SAT_XW3       8
#define SAT_RS44      9
#define SAT_LILACSAT  10
#define SAT_GREENCUBE 11
#define SAT_AO73      12
#define SAT_TEVEL1    13
#define SAT_TEVEL2    14
#define SAT_PO101     15
#define SAT_AO7       16
#define SAT_FO29      17
#define SAT_SALSAT    18
#define SAT_SONATE2   19
#define SAT_ITASAT    20
#define SAT_MESAT1    21

/**
 * Complete satellite tracking state
 */
typedef struct {
    // Identification
    char name[16];

    // TLE data
    TLEData tle;

    // Current position (updated periodically)
    SatellitePosition position;

    // Observer-relative position
    float azimuth;         // degrees, 0=North, 90=East
    float elevation;       // degrees, 0=horizon, 90=zenith
    float range;           // km

    // Radio frequencies
    double downlinkFreqHz; // Nominal downlink frequency (Hz)
    double uplinkFreqHz;   // Nominal uplink frequency (Hz)
    double rxFrequency;    // Doppler-corrected receive frequency (Hz)
    double txFrequency;    // Doppler-corrected transmit frequency (Hz)

    // Doppler shift
    double dopplerShift;   // Hz (positive = approaching)

    // Signal quality estimates
    float signalStrength;  // 0.0 - 1.0
    bool isVisible;        // Above horizon

    // Pass prediction
    time_t nextAOS;        // Next Acquisition of Signal (rise above horizon)
    time_t nextLOS;        // Next Loss of Signal (set below horizon)
    float maxElevation;    // Maximum elevation of next/current pass

} SatelliteState;

/**
 * Initialize satellites with current TLE data
 *
 * Note: TLE data should be updated periodically (daily) for accuracy.
 * These are sample TLEs - for production use, fetch current TLEs from
 * Celestrak (celestrak.org) or Space-Track (space-track.org).
 */
void initSatellites(SatelliteState satellites[NUM_SATELLITES]);

/**
 * Update TLE data from network (if WiFi available)
 * Returns 0 on success, -1 on failure
 */
int updateTLEFromNetwork(SatelliteState satellites[NUM_SATELLITES]);

// ============================================================================
// TLE Data (Updated Jan 26, 2026 from Celestrak)
// Update periodically from: https://celestrak.org/NORAD/elements/amateur.txt
// ============================================================================

// ISS (ZARYA) - International Space Station
// Downlink: 437.800 MHz FM
// Uplink: 145.990 MHz FM
#define ISS_TLE_LINE1 "1 25544U 98067A   26025.85231030  .00015065  00000+0  28863-3 0  9993"
#define ISS_TLE_LINE2 "2 25544  51.6320 284.1090 0010795  30.6881 329.4736 15.48186756549699"
#define ISS_DOWNLINK_HZ  437800000.0
#define ISS_UPLINK_HZ    145990000.0

// SO-50 (SaudiSat-1C) - Saudi amateur radio satellite
// Downlink: 436.795 MHz FM
// Uplink: 145.850 MHz FM (67 Hz PL tone required)
#define SO50_TLE_LINE1 "1 27607U 02058C   26025.92258193  .00002614  00000+0  32703-3 0  9991"
#define SO50_TLE_LINE2 "2 27607  64.5515 209.0182 0073924 288.3801  70.9275 14.82598581243366"
#define SO50_DOWNLINK_HZ  436795000.0
#define SO50_UPLINK_HZ    145850000.0

// AO-91 (RadFxSat / Fox-1B) - AMSAT satellite
// Downlink: 145.960 MHz FM
// Uplink: 435.250 MHz FM (67 Hz PL tone required)
#define AO91_TLE_LINE1 "1 43017U 17073E   26025.59893276  .00012842  00000+0  58762-3 0  9994"
#define AO91_TLE_LINE2 "2 43017  97.4911 255.8192 0159770  99.7788 262.1525 15.09884902443850"
#define AO91_DOWNLINK_HZ  145960000.0
#define AO91_UPLINK_HZ    435250000.0

// AO-27 (EYESAT A) - FM transponder
// Downlink: 436.795 MHz FM
// Uplink: 145.850 MHz FM
#define AO27_TLE_LINE1 "1 22825U 93061C   26027.66068859  .00000221  00000+0  10123-3 0  9997"
#define AO27_TLE_LINE2 "2 22825  98.7072  95.0214 0009005 147.1267 213.0478 14.30898046686904"
#define AO27_DOWNLINK_HZ  436795000.0
#define AO27_UPLINK_HZ    145850000.0

// AO-85 (FOX-1A) - AMSAT FM satellite
// Downlink: 145.980 MHz FM
// Uplink: 435.180 MHz FM (67 Hz PL tone)
#define AO85_TLE_LINE1 "1 40967U 15058D   26027.85651848  .00004558  00000+0  41555-3 0  9991"
#define AO85_TLE_LINE2 "2 40967  64.7770 354.7816 0130909 112.0278 249.4799 14.90023367 92657"
#define AO85_DOWNLINK_HZ  145980000.0
#define AO85_UPLINK_HZ    435180000.0

// AO-95 (FOX-1CLIFF) - AMSAT FM satellite
// Downlink: 145.920 MHz FM
// Uplink: 435.300 MHz FM (67 Hz PL tone)
#define AO95_TLE_LINE1 "1 43770U 18099N   26027.60182865  .00017373  00000+0  73457-3 0  9990"
#define AO95_TLE_LINE2 "2 43770  97.4605  88.5672 0010500 119.4327 240.7959 15.23233935391794"
#define AO95_DOWNLINK_HZ  145920000.0
#define AO95_UPLINK_HZ    435300000.0

// JY1SAT (JO-97) - Jordanian FM satellite
// Downlink: 145.840 MHz FM
// Uplink: 435.100 MHz FM (67 Hz PL tone)
#define JY1SAT_TLE_LINE1 "1 43803U 18099AX  26027.60028207  .00023837  00000+0  85546-3 0  9990"
#define JY1SAT_TLE_LINE2 "2 43803  97.4349  90.3060 0007160  57.4153 302.7777 15.28664073392114"
#define JY1SAT_DOWNLINK_HZ  145840000.0
#define JY1SAT_UPLINK_HZ    435100000.0

// AO-123 (ASRTU-1) - Russian FM satellite
// Downlink: 437.050 MHz FM
// Uplink: 145.825 MHz FM
#define AO123_TLE_LINE1 "1 61781U 24199AY  26027.83600949  .00015112  00000+0  47229-3 0  9990"
#define AO123_TLE_LINE2 "2 61781  97.3219 257.8079 0016063  90.6089 269.6994 15.33129470112400"
#define AO123_DOWNLINK_HZ  437050000.0
#define AO123_UPLINK_HZ    145825000.0

// XW-3 (CAS-9) - Chinese FM/Linear satellite
// Downlink: 437.275 MHz FM (also has linear transponder)
// Uplink: 145.870 MHz FM
#define XW3_TLE_LINE1 "1 50466U 21131B   26027.88998323  .00001122  00000+0  36142-3 0  9990"
#define XW3_TLE_LINE2 "2 50466  98.5003 121.0724 0004735 147.7063 212.4416 14.41192418214903"
#define XW3_DOWNLINK_HZ  437275000.0
#define XW3_UPLINK_HZ    145870000.0

// RS-44 - Russian linear transponder satellite
// Downlink: 435.610-435.670 MHz SSB/CW
// Uplink: 145.935-145.995 MHz SSB/CW
#define RS44_TLE_LINE1 "1 44909U 19096E   26027.59395939  .00000012  00000+0 -28920-5 0  9999"
#define RS44_TLE_LINE2 "2 44909  82.5182  73.1366 0218555 113.0164 249.4149 12.79746728284361"
#define RS44_DOWNLINK_HZ  435640000.0
#define RS44_UPLINK_HZ    145965000.0

// LILACSAT-2 - Chinese FM satellite
// Downlink: 437.200 MHz FM
// Uplink: 144.350 MHz FM
#define LILACSAT_TLE_LINE1 "1 40908U 15049K   26027.83480547  .00022919  00000+0  46346-3 0  9994"
#define LILACSAT_TLE_LINE2 "2 40908  97.4873  59.6785 0009051  51.8804 308.3260 15.46428440574020"
#define LILACSAT_DOWNLINK_HZ  437200000.0
#define LILACSAT_UPLINK_HZ    144350000.0

// GREENCUBE (IO-117) - Italian digipeater satellite
// Downlink: 435.310 MHz (9600 baud GMSK)
#define GREENCUBE_TLE_LINE1 "1 53109U 22080E   26023.28677148 -.00000003  00000+0  00000+0 0  9998"
#define GREENCUBE_TLE_LINE2 "2 53109  70.1620 348.6313 0009140 319.4350  40.5628  6.42583220 82752"
#define GREENCUBE_DOWNLINK_HZ  435310000.0
#define GREENCUBE_UPLINK_HZ    435310000.0

// AO-73 (FUNCUBE-1) - Linear transponder satellite
// Downlink: 145.935-145.970 MHz USB
// Uplink: 435.130-435.150 MHz LSB
#define AO73_TLE_LINE1 "1 39444U 13066AE  26027.48711050  .00015288  00000+0  10080-2 0  9997"
#define AO73_TLE_LINE2 "2 39444  97.8117 356.3746 0036893 325.1259  34.7551 15.07012983658458"
#define AO73_DOWNLINK_HZ  145950000.0
#define AO73_UPLINK_HZ    435140000.0

// TEVEL-1 - Israeli FM satellite
// Downlink: 436.400 MHz FM
// Uplink: 145.970 MHz FM
#define TEVEL1_TLE_LINE1 "1 63217U 25052H   26027.16826734  .00027026  00000+0  97308-3 0  9993"
#define TEVEL1_TLE_LINE2 "2 63217  97.4051 283.4760 0000840 280.7677  79.3468 15.28553463 48513"
#define TEVEL1_DOWNLINK_HZ  436400000.0
#define TEVEL1_UPLINK_HZ    145970000.0

// TEVEL-2 - Israeli FM satellite
// Downlink: 436.400 MHz FM
// Uplink: 145.970 MHz FM
#define TEVEL2_TLE_LINE1 "1 63219U 25052K   26027.49628808  .00028008  00000+0  10076-2 0  9990"
#define TEVEL2_TLE_LINE2 "2 63219  97.4052 283.8027 0000758 281.8915  78.2239 15.28574648 48568"
#define TEVEL2_DOWNLINK_HZ  436400000.0
#define TEVEL2_UPLINK_HZ    145970000.0

// PO-101 (DIWATA-2B) - Filipino amateur satellite
// Downlink: 437.500 MHz FM
// Uplink: 145.900 MHz FM
#define PO101_TLE_LINE1 "1 43678U 18084H   26027.82637449  .00003410  00000+0  28107-3 0  9997"
#define PO101_TLE_LINE2 "2 43678  98.1099 218.1804 0007332 257.4004 102.6398 14.99755537395176"
#define PO101_DOWNLINK_HZ  437500000.0
#define PO101_UPLINK_HZ    145900000.0

// AO-7 (OSCAR-7) - Classic amateur satellite (1974!)
// Mode A: 145.850-145.950 MHz uplink, 29.400-29.500 MHz downlink
// Mode B: 432.125-432.175 MHz uplink, 145.975-145.925 MHz downlink
#define AO7_TLE_LINE1 "1 07530U 74089B   26027.55149356 -.00000017  00000+0  18346-3 0  9991"
#define AO7_TLE_LINE2 "2 07530 101.9969  39.3011 0012329  40.6714  76.2573 12.53695389342895"
#define AO7_DOWNLINK_HZ  145950000.0
#define AO7_UPLINK_HZ    432150000.0

// FO-29 (JAS-2) - Japanese linear transponder
// Downlink: 435.800-435.900 MHz USB
// Uplink: 145.900-146.000 MHz LSB
#define FO29_TLE_LINE1 "1 24278U 96046B   26027.61389522  .00000010  00000+0  43308-4 0  9993"
#define FO29_TLE_LINE2 "2 24278  98.5432 255.5795 0350908 101.1161 262.9641 13.53265872454151"
#define FO29_DOWNLINK_HZ  435850000.0
#define FO29_UPLINK_HZ    145950000.0

// SALSAT - German amateur satellite
// Downlink: 435.950 MHz FM (APRS)
#define SALSAT_TLE_LINE1 "1 46495U 20068K   26027.47480042  .00013673  00000+0  51316-3 0  9998"
#define SALSAT_TLE_LINE2 "2 46495  97.8823  22.2553 0012235  77.8478 282.4130 15.27277538293865"
#define SALSAT_DOWNLINK_HZ  435950000.0
#define SALSAT_UPLINK_HZ    435950000.0

// SONATE-2 - German experimental satellite
// Downlink: 437.025 MHz
#define SONATE2_TLE_LINE1 "1 59112U 24043Q   26027.33397182  .00043690  00000+0  82923-3 0  9992"
#define SONATE2_TLE_LINE2 "2 59112  97.5343 170.3941 0008384   3.6796 356.4514 15.48141514106021"
#define SONATE2_DOWNLINK_HZ  437025000.0
#define SONATE2_UPLINK_HZ    437025000.0

// ITASAT - Italian amateur satellite
// Downlink: 437.050 MHz
#define ITASAT_TLE_LINE1 "1 43786U 18099AE  26027.62309015  .00011853  00000+0  60214-3 0  9991"
#define ITASAT_TLE_LINE2 "2 43786  97.4260  81.9864 0014439 119.9873 240.2796 15.16942153391586"
#define ITASAT_DOWNLINK_HZ  437050000.0
#define ITASAT_UPLINK_HZ    437050000.0

// MESAT1 - Malaysian amateur satellite
// Downlink: 437.375 MHz
#define MESAT1_TLE_LINE1 "1 60209U 24121B   26027.55024185  .00051682  00000+0  69609-3 0  9993"
#define MESAT1_TLE_LINE2 "2 60209  97.4115 114.9619 0006614 291.8612  68.1909 15.59174740 36621"
#define MESAT1_DOWNLINK_HZ  437375000.0
#define MESAT1_UPLINK_HZ    437375000.0

#endif // SATELLITES_H
