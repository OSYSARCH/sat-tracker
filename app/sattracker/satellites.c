/**
 * Satellite Initialization and TLE Management
 */

#include "satellites.h"
#include <string.h>
#include <stdio.h>

// ============================================================================
// Satellite Initialization
// ============================================================================

void initSatellites(SatelliteState satellites[NUM_SATELLITES]) {
    // Initialize ISS
    SatelliteState *iss = &satellites[SAT_ISS];
    memset(iss, 0, sizeof(SatelliteState));
    strncpy(iss->name, "ISS", sizeof(iss->name) - 1);
    iss->downlinkFreqHz = ISS_DOWNLINK_HZ;
    iss->uplinkFreqHz = ISS_UPLINK_HZ;

    if (sgp4_parse_tle("ISS (ZARYA)", ISS_TLE_LINE1, ISS_TLE_LINE2, &iss->tle) == 0) {
        sgp4_init(&iss->tle);
        printf("ISS TLE loaded successfully\r\n");
    } else {
        printf("ERROR: Failed to parse ISS TLE\r\n");
    }

    // Initialize SO-50
    SatelliteState *so50 = &satellites[SAT_SO50];
    memset(so50, 0, sizeof(SatelliteState));
    strncpy(so50->name, "SO-50", sizeof(so50->name) - 1);
    so50->downlinkFreqHz = SO50_DOWNLINK_HZ;
    so50->uplinkFreqHz = SO50_UPLINK_HZ;

    if (sgp4_parse_tle("SO-50", SO50_TLE_LINE1, SO50_TLE_LINE2, &so50->tle) == 0) {
        sgp4_init(&so50->tle);
        printf("SO-50 TLE loaded successfully\r\n");
    } else {
        printf("ERROR: Failed to parse SO-50 TLE\r\n");
    }

    // Initialize AO-91
    SatelliteState *ao91 = &satellites[SAT_AO91];
    memset(ao91, 0, sizeof(SatelliteState));
    strncpy(ao91->name, "AO-91", sizeof(ao91->name) - 1);
    ao91->downlinkFreqHz = AO91_DOWNLINK_HZ;
    ao91->uplinkFreqHz = AO91_UPLINK_HZ;

    if (sgp4_parse_tle("AO-91", AO91_TLE_LINE1, AO91_TLE_LINE2, &ao91->tle) == 0) {
        sgp4_init(&ao91->tle);
        printf("AO-91 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse AO-91 TLE\r\n");
    }

    // Initialize AO-27
    SatelliteState *ao27 = &satellites[SAT_AO27];
    memset(ao27, 0, sizeof(SatelliteState));
    strncpy(ao27->name, "AO-27", sizeof(ao27->name) - 1);
    ao27->downlinkFreqHz = AO27_DOWNLINK_HZ;
    ao27->uplinkFreqHz = AO27_UPLINK_HZ;

    if (sgp4_parse_tle("AO-27", AO27_TLE_LINE1, AO27_TLE_LINE2, &ao27->tle) == 0) {
        sgp4_init(&ao27->tle);
        printf("AO-27 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse AO-27 TLE\r\n");
    }

    // Initialize AO-85
    SatelliteState *ao85 = &satellites[SAT_AO85];
    memset(ao85, 0, sizeof(SatelliteState));
    strncpy(ao85->name, "AO-85", sizeof(ao85->name) - 1);
    ao85->downlinkFreqHz = AO85_DOWNLINK_HZ;
    ao85->uplinkFreqHz = AO85_UPLINK_HZ;

    if (sgp4_parse_tle("AO-85", AO85_TLE_LINE1, AO85_TLE_LINE2, &ao85->tle) == 0) {
        sgp4_init(&ao85->tle);
        printf("AO-85 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse AO-85 TLE\r\n");
    }

    // Initialize AO-95
    SatelliteState *ao95 = &satellites[SAT_AO95];
    memset(ao95, 0, sizeof(SatelliteState));
    strncpy(ao95->name, "AO-95", sizeof(ao95->name) - 1);
    ao95->downlinkFreqHz = AO95_DOWNLINK_HZ;
    ao95->uplinkFreqHz = AO95_UPLINK_HZ;

    if (sgp4_parse_tle("AO-95", AO95_TLE_LINE1, AO95_TLE_LINE2, &ao95->tle) == 0) {
        sgp4_init(&ao95->tle);
        printf("AO-95 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse AO-95 TLE\r\n");
    }

    // Initialize JY1SAT
    SatelliteState *jy1sat = &satellites[SAT_JY1SAT];
    memset(jy1sat, 0, sizeof(SatelliteState));
    strncpy(jy1sat->name, "JY1SAT", sizeof(jy1sat->name) - 1);
    jy1sat->downlinkFreqHz = JY1SAT_DOWNLINK_HZ;
    jy1sat->uplinkFreqHz = JY1SAT_UPLINK_HZ;

    if (sgp4_parse_tle("JY1SAT", JY1SAT_TLE_LINE1, JY1SAT_TLE_LINE2, &jy1sat->tle) == 0) {
        sgp4_init(&jy1sat->tle);
        printf("JY1SAT TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse JY1SAT TLE\r\n");
    }

    // Initialize AO-123
    SatelliteState *ao123 = &satellites[SAT_AO123];
    memset(ao123, 0, sizeof(SatelliteState));
    strncpy(ao123->name, "AO-123", sizeof(ao123->name) - 1);
    ao123->downlinkFreqHz = AO123_DOWNLINK_HZ;
    ao123->uplinkFreqHz = AO123_UPLINK_HZ;

    if (sgp4_parse_tle("AO-123", AO123_TLE_LINE1, AO123_TLE_LINE2, &ao123->tle) == 0) {
        sgp4_init(&ao123->tle);
        printf("AO-123 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse AO-123 TLE\r\n");
    }

    // Initialize XW-3 (CAS-9)
    SatelliteState *xw3 = &satellites[SAT_XW3];
    memset(xw3, 0, sizeof(SatelliteState));
    strncpy(xw3->name, "XW-3", sizeof(xw3->name) - 1);
    xw3->downlinkFreqHz = XW3_DOWNLINK_HZ;
    xw3->uplinkFreqHz = XW3_UPLINK_HZ;

    if (sgp4_parse_tle("XW-3", XW3_TLE_LINE1, XW3_TLE_LINE2, &xw3->tle) == 0) {
        sgp4_init(&xw3->tle);
        printf("XW-3 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse XW-3 TLE\r\n");
    }

    // Initialize RS-44
    SatelliteState *rs44 = &satellites[SAT_RS44];
    memset(rs44, 0, sizeof(SatelliteState));
    strncpy(rs44->name, "RS-44", sizeof(rs44->name) - 1);
    rs44->downlinkFreqHz = RS44_DOWNLINK_HZ;
    rs44->uplinkFreqHz = RS44_UPLINK_HZ;

    if (sgp4_parse_tle("RS-44", RS44_TLE_LINE1, RS44_TLE_LINE2, &rs44->tle) == 0) {
        sgp4_init(&rs44->tle);
        printf("RS-44 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse RS-44 TLE\r\n");
    }

    // Initialize LILACSAT-2
    SatelliteState *lilac = &satellites[SAT_LILACSAT];
    memset(lilac, 0, sizeof(SatelliteState));
    strncpy(lilac->name, "LILACSAT", sizeof(lilac->name) - 1);
    lilac->downlinkFreqHz = LILACSAT_DOWNLINK_HZ;
    lilac->uplinkFreqHz = LILACSAT_UPLINK_HZ;

    if (sgp4_parse_tle("LILACSAT-2", LILACSAT_TLE_LINE1, LILACSAT_TLE_LINE2, &lilac->tle) == 0) {
        sgp4_init(&lilac->tle);
        printf("LILACSAT TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse LILACSAT TLE\r\n");
    }

    // Initialize GREENCUBE
    SatelliteState *green = &satellites[SAT_GREENCUBE];
    memset(green, 0, sizeof(SatelliteState));
    strncpy(green->name, "IO-117", sizeof(green->name) - 1);
    green->downlinkFreqHz = GREENCUBE_DOWNLINK_HZ;
    green->uplinkFreqHz = GREENCUBE_UPLINK_HZ;

    if (sgp4_parse_tle("GREENCUBE", GREENCUBE_TLE_LINE1, GREENCUBE_TLE_LINE2, &green->tle) == 0) {
        sgp4_init(&green->tle);
        printf("IO-117 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse IO-117 TLE\r\n");
    }

    // Initialize AO-73 (FUNCUBE-1)
    SatelliteState *ao73 = &satellites[SAT_AO73];
    memset(ao73, 0, sizeof(SatelliteState));
    strncpy(ao73->name, "AO-73", sizeof(ao73->name) - 1);
    ao73->downlinkFreqHz = AO73_DOWNLINK_HZ;
    ao73->uplinkFreqHz = AO73_UPLINK_HZ;

    if (sgp4_parse_tle("AO-73", AO73_TLE_LINE1, AO73_TLE_LINE2, &ao73->tle) == 0) {
        sgp4_init(&ao73->tle);
        printf("AO-73 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse AO-73 TLE\r\n");
    }

    // Initialize TEVEL-1
    SatelliteState *tevel1 = &satellites[SAT_TEVEL1];
    memset(tevel1, 0, sizeof(SatelliteState));
    strncpy(tevel1->name, "TEVEL-1", sizeof(tevel1->name) - 1);
    tevel1->downlinkFreqHz = TEVEL1_DOWNLINK_HZ;
    tevel1->uplinkFreqHz = TEVEL1_UPLINK_HZ;

    if (sgp4_parse_tle("TEVEL-1", TEVEL1_TLE_LINE1, TEVEL1_TLE_LINE2, &tevel1->tle) == 0) {
        sgp4_init(&tevel1->tle);
        printf("TEVEL-1 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse TEVEL-1 TLE\r\n");
    }

    // Initialize TEVEL-2
    SatelliteState *tevel2 = &satellites[SAT_TEVEL2];
    memset(tevel2, 0, sizeof(SatelliteState));
    strncpy(tevel2->name, "TEVEL-2", sizeof(tevel2->name) - 1);
    tevel2->downlinkFreqHz = TEVEL2_DOWNLINK_HZ;
    tevel2->uplinkFreqHz = TEVEL2_UPLINK_HZ;

    if (sgp4_parse_tle("TEVEL-2", TEVEL2_TLE_LINE1, TEVEL2_TLE_LINE2, &tevel2->tle) == 0) {
        sgp4_init(&tevel2->tle);
        printf("TEVEL-2 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse TEVEL-2 TLE\r\n");
    }

    // Initialize PO-101
    SatelliteState *po101 = &satellites[SAT_PO101];
    memset(po101, 0, sizeof(SatelliteState));
    strncpy(po101->name, "PO-101", sizeof(po101->name) - 1);
    po101->downlinkFreqHz = PO101_DOWNLINK_HZ;
    po101->uplinkFreqHz = PO101_UPLINK_HZ;

    if (sgp4_parse_tle("PO-101", PO101_TLE_LINE1, PO101_TLE_LINE2, &po101->tle) == 0) {
        sgp4_init(&po101->tle);
        printf("PO-101 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse PO-101 TLE\r\n");
    }

    // Initialize AO-7 (OSCAR-7) - 1974 classic!
    SatelliteState *ao7 = &satellites[SAT_AO7];
    memset(ao7, 0, sizeof(SatelliteState));
    strncpy(ao7->name, "AO-7", sizeof(ao7->name) - 1);
    ao7->downlinkFreqHz = AO7_DOWNLINK_HZ;
    ao7->uplinkFreqHz = AO7_UPLINK_HZ;

    if (sgp4_parse_tle("AO-7", AO7_TLE_LINE1, AO7_TLE_LINE2, &ao7->tle) == 0) {
        sgp4_init(&ao7->tle);
        printf("AO-7 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse AO-7 TLE\r\n");
    }

    // Initialize FO-29
    SatelliteState *fo29 = &satellites[SAT_FO29];
    memset(fo29, 0, sizeof(SatelliteState));
    strncpy(fo29->name, "FO-29", sizeof(fo29->name) - 1);
    fo29->downlinkFreqHz = FO29_DOWNLINK_HZ;
    fo29->uplinkFreqHz = FO29_UPLINK_HZ;

    if (sgp4_parse_tle("FO-29", FO29_TLE_LINE1, FO29_TLE_LINE2, &fo29->tle) == 0) {
        sgp4_init(&fo29->tle);
        printf("FO-29 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse FO-29 TLE\r\n");
    }

    // Initialize SALSAT
    SatelliteState *salsat = &satellites[SAT_SALSAT];
    memset(salsat, 0, sizeof(SatelliteState));
    strncpy(salsat->name, "SALSAT", sizeof(salsat->name) - 1);
    salsat->downlinkFreqHz = SALSAT_DOWNLINK_HZ;
    salsat->uplinkFreqHz = SALSAT_UPLINK_HZ;

    if (sgp4_parse_tle("SALSAT", SALSAT_TLE_LINE1, SALSAT_TLE_LINE2, &salsat->tle) == 0) {
        sgp4_init(&salsat->tle);
        printf("SALSAT TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse SALSAT TLE\r\n");
    }

    // Initialize SONATE-2
    SatelliteState *sonate2 = &satellites[SAT_SONATE2];
    memset(sonate2, 0, sizeof(SatelliteState));
    strncpy(sonate2->name, "SONATE2", sizeof(sonate2->name) - 1);
    sonate2->downlinkFreqHz = SONATE2_DOWNLINK_HZ;
    sonate2->uplinkFreqHz = SONATE2_UPLINK_HZ;

    if (sgp4_parse_tle("SONATE-2", SONATE2_TLE_LINE1, SONATE2_TLE_LINE2, &sonate2->tle) == 0) {
        sgp4_init(&sonate2->tle);
        printf("SONATE2 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse SONATE2 TLE\r\n");
    }

    // Initialize ITASAT
    SatelliteState *itasat = &satellites[SAT_ITASAT];
    memset(itasat, 0, sizeof(SatelliteState));
    strncpy(itasat->name, "ITASAT", sizeof(itasat->name) - 1);
    itasat->downlinkFreqHz = ITASAT_DOWNLINK_HZ;
    itasat->uplinkFreqHz = ITASAT_UPLINK_HZ;

    if (sgp4_parse_tle("ITASAT", ITASAT_TLE_LINE1, ITASAT_TLE_LINE2, &itasat->tle) == 0) {
        sgp4_init(&itasat->tle);
        printf("ITASAT TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse ITASAT TLE\r\n");
    }

    // Initialize MESAT1
    SatelliteState *mesat1 = &satellites[SAT_MESAT1];
    memset(mesat1, 0, sizeof(SatelliteState));
    strncpy(mesat1->name, "MESAT1", sizeof(mesat1->name) - 1);
    mesat1->downlinkFreqHz = MESAT1_DOWNLINK_HZ;
    mesat1->uplinkFreqHz = MESAT1_UPLINK_HZ;

    if (sgp4_parse_tle("MESAT1", MESAT1_TLE_LINE1, MESAT1_TLE_LINE2, &mesat1->tle) == 0) {
        sgp4_init(&mesat1->tle);
        printf("MESAT1 TLE loaded\r\n");
    } else {
        printf("ERROR: Failed to parse MESAT1 TLE\r\n");
    }

    printf("All %d satellites initialized\r\n", NUM_SATELLITES);
}

// ============================================================================
// TLE Update from Network (Celestrak)
// ============================================================================

// This function would fetch updated TLE data from Celestrak
// For now, it's a placeholder - in production, implement HTTP fetch
int updateTLEFromNetwork(SatelliteState satellites[NUM_SATELLITES]) {
    // Celestrak URLs for amateur satellite TLEs:
    // https://celestrak.org/NORAD/elements/gp.php?CATNR=25544&FORMAT=TLE  (ISS)
    // https://celestrak.org/NORAD/elements/gp.php?CATNR=27607&FORMAT=TLE  (SO-50)
    // https://celestrak.org/NORAD/elements/gp.php?CATNR=43017&FORMAT=TLE  (AO-91)

    // TODO: Implement HTTP client to fetch TLE data
    // For the AZ3166, you can use the HTTPClient class

    printf("TLE network update not implemented - using hardcoded TLEs\r\n");
    return -1;
}

// ============================================================================
// Alternative: Manual TLE update via Serial
// ============================================================================

/**
 * Parse a TLE received via serial port
 * Format: Three lines (name, line1, line2) followed by empty line
 *
 * Example usage:
 *   Call startTLEUpdate() to begin
 *   Send three lines via serial
 *   Returns satellite index on success, -1 on failure
 */

static char tleName[32];
static char tleLine1[80];
static char tleLine2[80];
static int tleLineCount = 0;

void startTLEUpdate() {
    tleLineCount = 0;
    printf("Ready for TLE update. Send: name, line1, line2\r\n");
}

int processTLELine(const char *line, SatelliteState satellites[NUM_SATELLITES]) {
    switch (tleLineCount) {
        case 0:
            strncpy(tleName, line, sizeof(tleName) - 1);
            tleName[sizeof(tleName) - 1] = '\0';
            tleLineCount++;
            printf("Got name, waiting for line 1...\r\n");
            return -1;

        case 1:
            strncpy(tleLine1, line, sizeof(tleLine1) - 1);
            tleLine1[sizeof(tleLine1) - 1] = '\0';
            tleLineCount++;
            printf("Got line 1, waiting for line 2...\r\n");
            return -1;

        case 2:
            strncpy(tleLine2, line, sizeof(tleLine2) - 1);
            tleLine2[sizeof(tleLine2) - 1] = '\0';
            tleLineCount = 0;

            // Determine which satellite based on catalog number
            TLEData tempTle;
            if (sgp4_parse_tle(tleName, tleLine1, tleLine2, &tempTle) != 0) {
                printf("ERROR: Failed to parse TLE\r\n");
                return -1;
            }

            int satIndex = -1;
            switch (tempTle.catalogNumber) {
                case 25544: satIndex = SAT_ISS; break;
                case 27607: satIndex = SAT_SO50; break;
                case 43017: satIndex = SAT_AO91; break;
                default:
                    printf("Unknown satellite: %d\r\n", (int)tempTle.catalogNumber);
                    return -1;
            }

            // Update satellite TLE
            memcpy(&satellites[satIndex].tle, &tempTle, sizeof(TLEData));
            if (sgp4_init(&satellites[satIndex].tle) == 0) {
                printf("Updated TLE for %s\r\n", satellites[satIndex].name);
                return satIndex;
            } else {
                printf("ERROR: SGP4 init failed\r\n");
                return -1;
            }
    }

    return -1;
}
