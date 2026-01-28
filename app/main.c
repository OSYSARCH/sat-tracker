/**
 * Satellite Tracker for MXCHIP AZ3166 IoT DevKit
 * Eclipse ThreadX Implementation
 *
 * Demonstrates Eclipse Foundation ThreadX RTOS on the MXCHIP AZ3166
 * using native ThreadX APIs (tx_thread_create, tx_mutex_create, etc.)
 *
 * Tracks 22 amateur radio satellites including:
 * - ISS, AO-91, AO-27, SO-50, AO-73, CAS-4A/B
 * - PO-101, TEVEL series, IO-117, and more
 *
 * Thread Architecture:
 * - Main thread: Initializes system, then terminates
 * - SGP4 thread: Satellite position calculations + LED control
 * - Display thread: OLED display updates
 * - Sensor thread: Magnetometer/compass readings
 * - Button thread: Button input handling
 *
 * Copyright (c) 2026 - Eclipse ThreadX Demo
 * Licensed under MIT License
 */

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include "tx_api.h"

#include "board_init.h"
#include "cmsis_utils.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "sensor.h"
#include "sntp_client.h"
#include "wwd_networking.h"

#include "azure_config.h"
#include "sattracker/sgp4.h"
#include "sattracker/satellites.h"
#include "sattracker/doppler.h"

// ============================================================================
// Thread Configuration
// ============================================================================

#define SGP4_THREAD_STACK_SIZE     8192
#define DISPLAY_THREAD_STACK_SIZE  4096
#define SENSOR_THREAD_STACK_SIZE   2048
#define BUTTON_THREAD_STACK_SIZE   1024
#define NETWORK_THREAD_STACK_SIZE  4096

#define SGP4_THREAD_PRIORITY       8
#define DISPLAY_THREAD_PRIORITY    10
#define SENSOR_THREAD_PRIORITY     12
#define BUTTON_THREAD_PRIORITY     6
#define NETWORK_THREAD_PRIORITY    4

// ============================================================================
// ThreadX Objects
// ============================================================================

// Thread control blocks
static TX_THREAD sgp4_thread;
static TX_THREAD display_thread;
static TX_THREAD sensor_thread;
static TX_THREAD button_thread;
static TX_THREAD network_thread;

// Thread stacks
static ULONG sgp4_thread_stack[SGP4_THREAD_STACK_SIZE / sizeof(ULONG)];
static ULONG display_thread_stack[DISPLAY_THREAD_STACK_SIZE / sizeof(ULONG)];
static ULONG sensor_thread_stack[SENSOR_THREAD_STACK_SIZE / sizeof(ULONG)];
static ULONG button_thread_stack[BUTTON_THREAD_STACK_SIZE / sizeof(ULONG)];
static ULONG network_thread_stack[NETWORK_THREAD_STACK_SIZE / sizeof(ULONG)];

// Mutexes
static TX_MUTEX satellite_mutex;
static TX_MUTEX display_mutex;
static TX_MUTEX compass_mutex;

// Semaphore to wake display thread on button press
static TX_SEMAPHORE display_wake_sem;

// ============================================================================
// Satellite Tracking State
// ============================================================================

static SatelliteState satellites[NUM_SATELLITES];
static ObserverLocation observer;

// Display state
static volatile int current_display_sat = 0;

// Compass state
static volatile float compass_heading = 0.0f;
static float mag_min[3] = {32767.0f, 32767.0f, 32767.0f};
static float mag_max[3] = {-32768.0f, -32768.0f, -32768.0f};

// Time state
static volatile bool time_initialized = false;
static volatile bool network_ready = false;

// Button state
static bool last_button_a = false;
static bool last_button_b = false;

// ============================================================================
// Helper Functions
// ============================================================================

static time_t get_current_time(void)
{
    if (!time_initialized) return 0;
    return sntp_time_get();
}

static void format_duration(int seconds, char *buf, int buf_size)
{
    if (seconds < 0) seconds = 0;
    if (seconds >= 3600) {
        int h = seconds / 3600;
        int m = (seconds % 3600) / 60;
        snprintf(buf, buf_size, "%dh%02dm", h, m);
    } else if (seconds >= 60) {
        int m = seconds / 60;
        int s = seconds % 60;
        snprintf(buf, buf_size, "%dm%02ds", m, s);
    } else {
        snprintf(buf, buf_size, "%ds", seconds);
    }
}

// ============================================================================
// Network Thread - WiFi and NTP initialization
// ============================================================================

static void network_thread_entry(ULONG parameter)
{
    UINT status;
    (void)parameter;

    printf("\r\n[Network] ThreadX thread started\r\n");

    // Initialize WiFi driver and NetX stack
    printf("[Network] Initializing WiFi: %s\r\n", WIFI_SSID);

    status = wwd_network_init(WIFI_SSID, WIFI_PASSWORD, WIFI_MODE);
    if (status != NX_SUCCESS)
    {
        printf("[Network] ERROR: WiFi init failed (0x%08x)\r\n", status);
        goto use_fallback_time;
    }

    printf("[Network] WiFi initialized, connecting...\r\n");

    // Try to connect to WiFi, DHCP, DNS, and sync NTP
    status = wwd_network_connect();
    if (status != NX_SUCCESS)
    {
        printf("[Network] ERROR: Network connect failed (0x%08x)\r\n", status);
        goto use_fallback_time;
    }

    printf("[Network] WiFi connected!\r\n");
    WIFI_LED_ON();

    // Verify NTP time is valid (should be > year 2020)
    {
        ULONG current_time = sntp_time_get();
        if (current_time > 1577836800)  // Jan 1, 2020
        {
            time_initialized = true;
            printf("[Network] NTP synced! Time: %lu\r\n", current_time);
        }
        else
        {
            printf("[Network] WARNING: NTP time invalid: %lu, using fallback\r\n", current_time);
            goto use_fallback_time;
        }
    }
    goto network_done;

use_fallback_time:
    printf("[Network] Using OFFLINE mode with fallback time\r\n");
    {
        // Set fallback time: Jan 27, 2026 12:00:00 UTC
        extern ULONG sntp_last_time;
        extern ULONG tx_last_ticks;
        sntp_last_time = 1769515200;  // Jan 27, 2026 12:00:00 UTC
        tx_last_ticks = tx_time_get();
        time_initialized = true;
        printf("[Network] Fallback time set: %lu\r\n", sntp_last_time);
    }

network_done:

    network_ready = true;
    AZURE_LED_ON();

    printf("[Network] Initialization complete\r\n");
}

// ============================================================================
// SGP4 Calculation Thread
// ============================================================================

static void sgp4_thread_entry(ULONG parameter)
{
    (void)parameter;
    time_t last_debug_time = 0;
    static time_t last_aos_calc[NUM_SATELLITES] = {0};

    printf("[SGP4] ThreadX thread started\r\n");

    // Wait for network to be ready
    while (!network_ready)
    {
        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND / 10);
    }

    printf("[SGP4] Beginning satellite calculations\r\n");

    while (1)
    {
        time_t now = get_current_time();
        if (now == 0)
        {
            tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND);
            continue;
        }

        // Debug output every 10 seconds
        bool do_debug = (now - last_debug_time >= 10);
        if (do_debug)
        {
            last_debug_time = now;
            printf("\r\n=== Time: %ld ===\r\n", (long)now);
            printf("Observer: Lat=%d Lon=%d\r\n", (int)observer.latitude, (int)observer.longitude);
        }

        // Process each satellite individually, releasing mutex between calculations
        // This allows display thread to update responsively
        for (int i = 0; i < NUM_SATELLITES; i++)
        {
            // Get TLE data (brief lock)
            tx_mutex_get(&satellite_mutex, TX_WAIT_FOREVER);
            TLEData tle_copy = satellites[i].tle;
            double downlink = satellites[i].downlinkFreqHz;
            bool was_visible = satellites[i].isVisible;
            time_t old_los = satellites[i].nextLOS;
            time_t old_aos = satellites[i].nextAOS;
            tx_mutex_put(&satellite_mutex);

            // Calculate position (no lock held - this is the slow part)
            SatellitePosition pos;
            if (sgp4_propagate(&tle_copy, now, &pos) != 0)
            {
                if (do_debug) printf("[SGP4] Error for sat %d\r\n", i);
                continue;
            }

            float az, el, rng;
            calculateTopocentricPosition(&pos, &observer, &az, &el, &rng);

            float doppler = calculateDopplerShift(&pos, &observer, downlink);
            double rx_freq = getReceiveFrequency(downlink, doppler);

            bool is_visible = (el > (float)MIN_ELEVATION_DEG);

            float sig_strength = 0.0f;
            time_t next_aos = old_aos;
            time_t next_los = old_los;

            if (is_visible)
            {
                float elev_factor = sinf(el * (float)M_PI / 180.0f);
                float range_factor = 1000.0f / (rng + 500.0f);
                sig_strength = elev_factor * range_factor;
                if (sig_strength > 1.0f) sig_strength = 1.0f;

                // Calculate LOS if needed (slow - done without mutex)
                if (!was_visible || old_los == 0 || old_los < now)
                {
                    next_los = findNextLOS(&tle_copy, &observer, now, MIN_ELEVATION_DEG, 1800);
                }
                next_aos = 0;
            }
            else
            {
                // Calculate AOS if needed (slow - done without mutex)
                if (now - last_aos_calc[i] >= 60 || old_aos < now)
                {
                    last_aos_calc[i] = now;
                    next_aos = findNextAOS(&tle_copy, &observer, now, MIN_ELEVATION_DEG, 7200);
                }
                next_los = 0;
            }

            // Debug output
            if (do_debug)
            {
                tx_mutex_get(&satellite_mutex, TX_WAIT_FOREVER);
                printf("[%s] Az=%d El=%d Rng=%d %s\r\n",
                       satellites[i].name, (int)az, (int)el, (int)rng,
                       is_visible ? "VIS" : "---");
                tx_mutex_put(&satellite_mutex);
            }

            // Update shared data (brief lock)
            tx_mutex_get(&satellite_mutex, TX_WAIT_FOREVER);
            satellites[i].position = pos;
            satellites[i].azimuth = az;
            satellites[i].elevation = el;
            satellites[i].range = rng;
            satellites[i].dopplerShift = doppler;
            satellites[i].rxFrequency = rx_freq;
            satellites[i].isVisible = is_visible;
            satellites[i].signalStrength = sig_strength;
            satellites[i].nextAOS = next_aos;
            satellites[i].nextLOS = next_los;
            tx_mutex_put(&satellite_mutex);

            // Yield to let other threads run
            tx_thread_relinquish();
        }

        // Find best visible satellite for LED (brief lock)
        tx_mutex_get(&satellite_mutex, TX_WAIT_FOREVER);
        int best_sat = -1;
        float best_strength = 0.0f;
        float best_doppler = 0.0f;
        double best_downlink = 0.0;

        for (int i = 0; i < NUM_SATELLITES; i++)
        {
            if (satellites[i].isVisible && satellites[i].signalStrength > best_strength)
            {
                best_strength = satellites[i].signalStrength;
                best_doppler = satellites[i].dopplerShift;
                best_downlink = satellites[i].downlinkFreqHz;
                best_sat = i;
            }
        }
        tx_mutex_put(&satellite_mutex);

        // Update RGB LED based on Doppler shift (no lock needed)
        if (best_sat < 0)
        {
            RGB_LED_SET_R(0);
            RGB_LED_SET_G(0);
            RGB_LED_SET_B(0);
        }
        else
        {
            float max_doppler = estimateMaxDoppler(best_downlink, 400.0);
            float norm_doppler = best_doppler / max_doppler;
            if (norm_doppler > 1.0f) norm_doppler = 1.0f;
            if (norm_doppler < -1.0f) norm_doppler = -1.0f;

            uint32_t r, g, b;
            if (norm_doppler > 0.1f)
            {
                // Approaching: BLUE
                float t = (norm_doppler - 0.1f) / 0.9f;
                r = 0;
                g = (uint32_t)(2047 * (1.0f - t));
                b = (uint32_t)(2047 * t);
            }
            else if (norm_doppler < -0.1f)
            {
                // Receding: RED
                float t = (-norm_doppler - 0.1f) / 0.9f;
                r = (uint32_t)(2047 * t);
                g = (uint32_t)(2047 * (1.0f - t));
                b = 0;
            }
            else
            {
                // At closest approach: GREEN
                r = 0;
                g = 2047;
                b = 0;
            }

            // Apply intensity based on signal strength
            r = (uint32_t)(r * best_strength);
            g = (uint32_t)(g * best_strength);
            b = (uint32_t)(b * best_strength);

            RGB_LED_SET_R(r);
            RGB_LED_SET_G(g);
            RGB_LED_SET_B(b);
        }

        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND);  // Update every second
    }
}

// ============================================================================
// Display Thread
// ============================================================================

static void display_thread_entry(ULONG parameter)
{
    (void)parameter;
    char line[32];
    char time_buf[12];

    printf("[Display] ThreadX thread started\r\n");

    // Wait for network
    while (!network_ready)
    {
        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND / 10);
    }

    printf("[Display] Beginning display updates\r\n");

    while (1)
    {
        time_t now = get_current_time();

        // Get current satellite index
        tx_mutex_get(&display_mutex, TX_WAIT_FOREVER);
        int sat_idx = current_display_sat;
        tx_mutex_put(&display_mutex);

        // Get satellite data copy
        tx_mutex_get(&satellite_mutex, TX_WAIT_FOREVER);
        SatelliteState sat = satellites[sat_idx];
        tx_mutex_put(&satellite_mutex);

        // Clear screen and draw
        ssd1306_Fill(Black);

        // Line 0: Satellite name in LARGE font (Font_11x18)
        ssd1306_SetCursor(0, 0);
        ssd1306_WriteString(sat.name, Font_11x18, White);

        // Add status indicator: LOS countdown if visible, AOS countdown if not
        if (sat.isVisible && sat.nextLOS > now)
        {
            // Show LOS countdown for visible satellites
            snprintf(line, sizeof(line), "LOS:");
            ssd1306_SetCursor(70, 0);
            ssd1306_WriteString(line, Font_6x8, White);
            format_duration((int)(sat.nextLOS - now), time_buf, sizeof(time_buf));
            ssd1306_SetCursor(94, 0);
            ssd1306_WriteString(time_buf, Font_6x8, White);
        }
        else if (!sat.isVisible && sat.nextAOS > now)
        {
            // Show AOS countdown for non-visible satellites
            snprintf(line, sizeof(line), "AOS:");
            ssd1306_SetCursor(70, 0);
            ssd1306_WriteString(line, Font_6x8, White);
            format_duration((int)(sat.nextAOS - now), time_buf, sizeof(time_buf));
            ssd1306_SetCursor(94, 0);
            ssd1306_WriteString(time_buf, Font_6x8, White);
        }
        else if (sat.isVisible)
        {
            ssd1306_SetCursor(80, 5);
            ssd1306_WriteString("*VIS*", Font_6x8, White);
        }

        // Line 1: Azimuth / Elevation (small font, Y=20 after large title)
        snprintf(line, sizeof(line), "Az:%d El:%d Rng:%dkm",
                 (int)sat.azimuth, (int)sat.elevation, (int)sat.range);
        ssd1306_SetCursor(0, 20);
        ssd1306_WriteString(line, Font_6x8, White);

        // Line 2: Receive frequency
        int rx_mhz_int = (int)(sat.rxFrequency / 1000000.0);
        int rx_khz_frac = (int)((sat.rxFrequency / 1000.0) - (rx_mhz_int * 1000));
        snprintf(line, sizeof(line), "Rx: %d.%03d MHz", rx_mhz_int, rx_khz_frac < 0 ? -rx_khz_frac : rx_khz_frac);
        ssd1306_SetCursor(0, 30);
        ssd1306_WriteString(line, Font_6x8, White);

        // Line 3: Doppler shift
        int dop_int = (int)sat.dopplerShift;
        snprintf(line, sizeof(line), "Doppler: %+d Hz", dop_int);
        ssd1306_SetCursor(0, 40);
        ssd1306_WriteString(line, Font_6x8, White);

        // Line 4: Compass heading
        tx_mutex_get(&compass_mutex, TX_WAIT_FOREVER);
        int heading_deg = (int)compass_heading;
        float heading_f = compass_heading;
        tx_mutex_put(&compass_mutex);
        snprintf(line, sizeof(line), "Hdg:%d", heading_deg);
        ssd1306_SetCursor(0, 50);
        ssd1306_WriteString(line, Font_6x8, White);

        // Bottom: ThreadX indicator
        ssd1306_SetCursor(48, 56);
        ssd1306_WriteString("ThreadX", Font_6x8, White);

        // Draw direction arrow in bottom-right corner
        // Arrow shows relative bearing: which way to turn to face satellite
        {
            const int arrow_cx = 118;  // Arrow center X (bottom-right)
            const int arrow_cy = 54;   // Arrow center Y (bottom area)
            const int arrow_r = 8;     // Arrow radius

            // Calculate relative bearing (direction to turn)
            float rel_bearing = sat.azimuth - heading_f;
            while (rel_bearing < 0) rel_bearing += 360.0f;
            while (rel_bearing >= 360.0f) rel_bearing -= 360.0f;

            // Convert to radians (0° = up/north on screen)
            float angle_rad = rel_bearing * (float)M_PI / 180.0f;

            // Arrow tip
            int tip_x = arrow_cx + (int)(sinf(angle_rad) * arrow_r);
            int tip_y = arrow_cy - (int)(cosf(angle_rad) * arrow_r);

            // Arrow base (opposite side)
            int base_x = arrow_cx - (int)(sinf(angle_rad) * (arrow_r - 3));
            int base_y = arrow_cy + (int)(cosf(angle_rad) * (arrow_r - 3));

            // Arrow wings (perpendicular to direction)
            float wing_angle = angle_rad + (float)M_PI * 0.75f;
            int wing1_x = tip_x + (int)(sinf(wing_angle) * 4);
            int wing1_y = tip_y - (int)(cosf(wing_angle) * 4);
            wing_angle = angle_rad - (float)M_PI * 0.75f;
            int wing2_x = tip_x + (int)(sinf(wing_angle) * 4);
            int wing2_y = tip_y - (int)(cosf(wing_angle) * 4);

            // Draw arrow: line from base to tip, plus two wing lines
            ssd1306_Line(base_x, base_y, tip_x, tip_y, White);
            ssd1306_Line(tip_x, tip_y, wing1_x, wing1_y, White);
            ssd1306_Line(tip_x, tip_y, wing2_x, wing2_y, White);

            // Small circle around arrow
            ssd1306_DrawCircle(arrow_cx, arrow_cy, arrow_r + 1, White);
        }

        ssd1306_UpdateScreen();

        // Wait for button signal or timeout (4Hz normal update rate)
        // Semaphore allows immediate wake on button press
        tx_semaphore_get(&display_wake_sem, TX_TIMER_TICKS_PER_SECOND / 4);
    }
}

// ============================================================================
// Sensor Thread (Magnetometer/Compass)
// ============================================================================

static void sensor_thread_entry(ULONG parameter)
{
    (void)parameter;

    printf("[Sensor] ThreadX thread started\r\n");

    while (1)
    {
        lis2mdl_data_t mag_data = lis2mdl_data_read();

        // Update calibration
        for (int i = 0; i < 3; i++)
        {
            if (mag_data.magnetic_mG[i] < mag_min[i]) mag_min[i] = mag_data.magnetic_mG[i];
            if (mag_data.magnetic_mG[i] > mag_max[i]) mag_max[i] = mag_data.magnetic_mG[i];
        }

        // Calculate heading
        float mx = mag_data.magnetic_mG[0] - (mag_min[0] + mag_max[0]) / 2.0f;
        float my = mag_data.magnetic_mG[1] - (mag_min[1] + mag_max[1]) / 2.0f;

        float heading = atan2f(my, mx) * 180.0f / (float)M_PI + (float)MAG_DECLINATION;
        while (heading < 0) heading += 360.0f;
        while (heading >= 360.0f) heading -= 360.0f;

        tx_mutex_get(&compass_mutex, TX_WAIT_FOREVER);
        compass_heading = heading;
        tx_mutex_put(&compass_mutex);

        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND / 10);  // 10 Hz sensor update
    }
}

// ============================================================================
// Button Thread
// ============================================================================

static void button_thread_entry(ULONG parameter)
{
    (void)parameter;

    printf("[Button] ThreadX thread started\r\n");

    while (1)
    {
        // Button A - cycle satellites
        bool button_a = BUTTON_A_IS_PRESSED;
        if (button_a && !last_button_a)
        {
            tx_mutex_get(&display_mutex, TX_WAIT_FOREVER);
            current_display_sat = (current_display_sat + 1) % NUM_SATELLITES;
            tx_mutex_put(&display_mutex);
            printf("[Button A] Satellite %d\r\n", current_display_sat);
            // Wake display thread immediately
            tx_semaphore_put(&display_wake_sem);
        }
        last_button_a = button_a;

        // Button B - find next visible satellite
        bool button_b = BUTTON_B_IS_PRESSED;
        if (button_b && !last_button_b)
        {
            // Search for a visible satellite starting from current + 1
            tx_mutex_get(&satellite_mutex, TX_WAIT_FOREVER);
            tx_mutex_get(&display_mutex, TX_WAIT_FOREVER);

            int start = current_display_sat;
            int found = -1;
            int best_invisible = -1;
            time_t best_aos = 0x7FFFFFFF;

            // First pass: look for visible satellites
            for (int i = 0; i < NUM_SATELLITES; i++)
            {
                int idx = (start + 1 + i) % NUM_SATELLITES;
                if (satellites[idx].isVisible)
                {
                    found = idx;
                    break;
                }
                // Track the satellite with soonest AOS
                if (satellites[idx].nextAOS > 0 && satellites[idx].nextAOS < best_aos)
                {
                    best_aos = satellites[idx].nextAOS;
                    best_invisible = idx;
                }
            }

            // If no visible found, go to soonest AOS
            if (found < 0 && best_invisible >= 0)
            {
                found = best_invisible;
                printf("[Button B] No visible sat, next AOS: %s\r\n", satellites[found].name);
            }
            else if (found >= 0)
            {
                printf("[Button B] Found visible: %s\r\n", satellites[found].name);
            }

            if (found >= 0)
            {
                current_display_sat = found;
            }

            tx_mutex_put(&display_mutex);
            tx_mutex_put(&satellite_mutex);
            // Wake display thread immediately
            tx_semaphore_put(&display_wake_sem);
        }
        last_button_b = button_b;

        tx_thread_sleep(TX_TIMER_TICKS_PER_SECOND / 20);  // 20 Hz button polling
    }
}

// ============================================================================
// ThreadX Application Define - Called by tx_kernel_enter()
// ============================================================================

void tx_application_define(void *first_unused_memory)
{
    UINT status;
    (void)first_unused_memory;

    printf("\r\n");
    printf("========================================\r\n");
    printf("  Satellite Tracker - Eclipse ThreadX\r\n");
    printf("========================================\r\n");
    printf("\r\n");

    systick_interval_set(TX_TIMER_TICKS_PER_SECOND);

    // Initialize observer location
    observer.latitude = OBSERVER_LAT;
    observer.longitude = OBSERVER_LON;
    observer.altitude = OBSERVER_ALT;
    // Print observer location using integer formatting (more reliable on embedded)
    printf("Observer: Lat=%d.%04d Lon=%d.%04d Alt=%dm\r\n",
           (int)observer.latitude, (int)((observer.latitude - (int)observer.latitude) * 10000),
           (int)observer.longitude, (int)((observer.longitude - (int)observer.longitude) * 10000),
           (int)observer.altitude);

    // Initialize satellites
    initSatellites(satellites);
    printf("Satellites initialized\r\n");

    // Create mutexes
    printf("Creating ThreadX mutexes...\r\n");

    status = tx_mutex_create(&satellite_mutex, "Satellite Mutex", TX_NO_INHERIT);
    if (status != TX_SUCCESS)
    {
        printf("ERROR: Failed to create satellite mutex\r\n");
        return;
    }

    status = tx_mutex_create(&display_mutex, "Display Mutex", TX_NO_INHERIT);
    if (status != TX_SUCCESS)
    {
        printf("ERROR: Failed to create display mutex\r\n");
        return;
    }

    status = tx_mutex_create(&compass_mutex, "Compass Mutex", TX_NO_INHERIT);
    if (status != TX_SUCCESS)
    {
        printf("ERROR: Failed to create compass mutex\r\n");
        return;
    }

    printf("Mutexes created OK\r\n");

    // Create semaphore for display wake signaling
    status = tx_semaphore_create(&display_wake_sem, "Display Wake Sem", 0);
    if (status != TX_SUCCESS)
    {
        printf("ERROR: Failed to create display wake semaphore\r\n");
        return;
    }
    printf("Semaphore created OK\r\n");

    // Create threads
    printf("Creating ThreadX threads...\r\n");

    // Network thread (highest priority - runs first)
    status = tx_thread_create(&network_thread,
        "Network Thread",
        network_thread_entry,
        0,
        network_thread_stack,
        NETWORK_THREAD_STACK_SIZE,
        NETWORK_THREAD_PRIORITY,
        NETWORK_THREAD_PRIORITY,
        TX_NO_TIME_SLICE,
        TX_AUTO_START);
    if (status != TX_SUCCESS)
    {
        printf("ERROR: Failed to create network thread\r\n");
        return;
    }
    printf("  Network thread created (priority %d)\r\n", NETWORK_THREAD_PRIORITY);

    // Button thread
    status = tx_thread_create(&button_thread,
        "Button Thread",
        button_thread_entry,
        0,
        button_thread_stack,
        BUTTON_THREAD_STACK_SIZE,
        BUTTON_THREAD_PRIORITY,
        BUTTON_THREAD_PRIORITY,
        TX_NO_TIME_SLICE,
        TX_AUTO_START);
    if (status != TX_SUCCESS)
    {
        printf("ERROR: Failed to create button thread\r\n");
        return;
    }
    printf("  Button thread created (priority %d)\r\n", BUTTON_THREAD_PRIORITY);

    // SGP4 calculation thread
    status = tx_thread_create(&sgp4_thread,
        "SGP4 Thread",
        sgp4_thread_entry,
        0,
        sgp4_thread_stack,
        SGP4_THREAD_STACK_SIZE,
        SGP4_THREAD_PRIORITY,
        SGP4_THREAD_PRIORITY,
        TX_NO_TIME_SLICE,
        TX_AUTO_START);
    if (status != TX_SUCCESS)
    {
        printf("ERROR: Failed to create SGP4 thread\r\n");
        return;
    }
    printf("  SGP4 thread created (priority %d)\r\n", SGP4_THREAD_PRIORITY);

    // Display thread
    status = tx_thread_create(&display_thread,
        "Display Thread",
        display_thread_entry,
        0,
        display_thread_stack,
        DISPLAY_THREAD_STACK_SIZE,
        DISPLAY_THREAD_PRIORITY,
        DISPLAY_THREAD_PRIORITY,
        TX_NO_TIME_SLICE,
        TX_AUTO_START);
    if (status != TX_SUCCESS)
    {
        printf("ERROR: Failed to create display thread\r\n");
        return;
    }
    printf("  Display thread created (priority %d)\r\n", DISPLAY_THREAD_PRIORITY);

    // Sensor thread
    status = tx_thread_create(&sensor_thread,
        "Sensor Thread",
        sensor_thread_entry,
        0,
        sensor_thread_stack,
        SENSOR_THREAD_STACK_SIZE,
        SENSOR_THREAD_PRIORITY,
        SENSOR_THREAD_PRIORITY,
        TX_NO_TIME_SLICE,
        TX_AUTO_START);
    if (status != TX_SUCCESS)
    {
        printf("ERROR: Failed to create sensor thread\r\n");
        return;
    }
    printf("  Sensor thread created (priority %d)\r\n", SENSOR_THREAD_PRIORITY);

    printf("\r\nAll threads created successfully!\r\n");
    printf("Button A = cycle satellite, Button B = find visible/soonest\r\n\r\n");
}

// ============================================================================
// Main Entry Point
// ============================================================================

int main(void)
{
    // Initialize board hardware
    board_init();

    printf("\r\n=== Satellite Tracker v1.0 (Eclipse ThreadX) ===\r\n");
    printf("Board initialized\r\n");

    // Enter ThreadX kernel - never returns
    tx_kernel_enter();

    return 0;
}
