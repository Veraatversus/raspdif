#define _GNU_SOURCE
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/types.h>

#include "bcm283x.h"
#include "bcm_host.h"
#include "bcm283x_dma.h"
#include "bcm283x_pcm.h"
#include "spdif.h"
#include "memory.h"
#include "types.h"
#include "unity.h"

#define BENCH_BUFFER_SIZE (1024 * 1024)  // 1MB Testpuffer
#define BENCH_ITERATIONS 1000
#define NSEC_PER_SEC 1000000000LL

// Struktur für Benchmark-Ergebnisse
typedef struct {
    const char* name;
    double avg_time_ns;
    double min_time_ns;
    double max_time_ns;
    double throughput_mbps;
} benchmark_result_t;

// Hilfsfunktion zur Zeitmessung
static inline int64_t timespec_to_ns(const struct timespec* ts) {
    return ts->tv_sec * NSEC_PER_SEC + ts->tv_nsec;
}

static void run_benchmark(const char* name, void (*func)(void* data), void* data, benchmark_result_t* result) {
    struct timespec start, end;
    int64_t total_time = 0;
    int64_t min_time = INT64_MAX;
    int64_t max_time = 0;

    printf("Running benchmark: %s\n", name);

    // Warmup
    for (int i = 0; i < 10; i++) {
        func(data);
    }

    // Hauptmessung
    for (int i = 0; i < BENCH_ITERATIONS; i++) {
        clock_gettime(CLOCK_MONOTONIC, &start);
        func(data);
        clock_gettime(CLOCK_MONOTONIC, &end);

        int64_t duration = timespec_to_ns(&end) - timespec_to_ns(&start);
        total_time += duration;
        min_time = duration < min_time ? duration : min_time;
        max_time = duration > max_time ? duration : max_time;
    }

    // Ergebnisse berechnen
    result->name = name;
    result->avg_time_ns = (double)total_time / BENCH_ITERATIONS;
    result->min_time_ns = (double)min_time;
    result->max_time_ns = (double)max_time;
    result->throughput_mbps = (BENCH_BUFFER_SIZE * 8.0 * BENCH_ITERATIONS) / 
                             (total_time / 1000.0);  // Mbit/s

    printf("%s Results:\n", name);
    printf("  Avg Time: %.2f ns\n", result->avg_time_ns);
    printf("  Min Time: %.2f ns\n", result->min_time_ns);
    printf("  Max Time: %.2f ns\n", result->max_time_ns);
    printf("  Throughput: %.2f Mbit/s\n", result->throughput_mbps);
}

// Testdaten und Funktionen
static uint8_t* test_buffer;
static uint8_t* output_buffer;
static dma_control_block_t* dma_cb;
static memory_physical_t dma_buffers;

// DMA-Transfer-Benchmark
static void bench_dma_transfer(void* data) {
    (void)data;  // Ungenutzt
    
    // DMA-Transfer starten
    bcm283x_dma_set_control_block(dma_channel_0, dma_cb);
    bcm283x_dma_enable(dma_channel_0, true);
    
    // Auf Abschluss warten
    while (bcm283x_dma_active(dma_channel_0)) {
        usleep(10);
    }
}

// SPDIF-Encoding-Benchmark
static void bench_spdif_encode(void* data) {
    (void)data;  // Ungenutzt
    
    // SPDIF-Frames aus PCM-Daten erzeugen
    for (size_t i = 0; i < BENCH_BUFFER_SIZE; i += 4) {
        uint32_t pcm_sample = *(uint32_t*)(test_buffer + i);
        *(uint32_t*)(output_buffer + i) = spdif_encode_frame(pcm_sample);
    }
}

// PCM-Sampling-Rate-Umrechnung Benchmark
static void bench_pcm_rate_calc(void* data) {
    (void)data;  // Ungenutzt
    
    // Verschiedene Sampling-Raten durchlaufen
    static const uint32_t rates[] = {
        44100, 48000, 88200, 96000, 176400, 192000
    };
    
    for (size_t i = 0; i < sizeof(rates)/sizeof(rates[0]); i++) {
        PCM_SetSampleRate(rates[i]);
    }
}

void setUp(void) {
    // Testpuffer allozieren
    test_buffer = aligned_alloc(4096, BENCH_BUFFER_SIZE);
    output_buffer = aligned_alloc(4096, BENCH_BUFFER_SIZE);
    
    // Mit Testdaten füllen
    for (size_t i = 0; i < BENCH_BUFFER_SIZE; i++) {
        test_buffer[i] = (uint8_t)i;
    }
    
    // DMA-Strukturen initialisieren
    dma_buffers = memory_allocate_physical(BENCH_BUFFER_SIZE * 2 + 
                                         sizeof(dma_control_block_t));
    dma_cb = memory_map_physical(dma_buffers.address, 
                                sizeof(dma_control_block_t));
                                
    // DMA-Control-Block konfigurieren
    memset(dma_cb, 0, sizeof(dma_control_block_t));
    dma_cb->transfer_information.SRC_INC = 1;
    dma_cb->transfer_information.DEST_INC = 1;
    dma_cb->transfer_information.SRC_WIDTH = DMA_WIDTH_32BIT;
    dma_cb->transfer_information.DEST_WIDTH = DMA_WIDTH_32BIT;
    dma_cb->source_address = dma_buffers.address + sizeof(dma_control_block_t);
    dma_cb->destination_address = dma_cb->source_address + BENCH_BUFFER_SIZE;
    dma_cb->transfer_length.XLENGTH = BENCH_BUFFER_SIZE;
}

void tearDown(void) {
    free(test_buffer);
    free(output_buffer);
    munmap(dma_cb, sizeof(dma_control_block_t));
    memory_release_physical(&dma_buffers);
}

void test_Performance(void) {
    benchmark_result_t results[3];
    
    // Benchmarks ausführen
    run_benchmark("DMA Transfer", bench_dma_transfer, NULL, &results[0]);
    run_benchmark("SPDIF Encode", bench_spdif_encode, NULL, &results[1]);
    run_benchmark("PCM Rate Calculation", bench_pcm_rate_calc, NULL, &results[2]);
    
    // Minimale Leistungsanforderungen prüfen
    TEST_ASSERT_MESSAGE(results[0].throughput_mbps > 100.0,
        "DMA transfer throughput below 100 Mbit/s");
    TEST_ASSERT_MESSAGE(results[1].avg_time_ns < 1000.0,
        "SPDIF encoding too slow (>1µs per frame)");
    TEST_ASSERT_MESSAGE(results[2].avg_time_ns < 10000.0,
        "PCM rate calculation too slow (>10µs per change)");
}

int main(void) {
    if (geteuid() != 0) {
        printf("Tests müssen als Root ausgeführt werden\n");
        return 77;
    }

    if (!bcm_host_is_model_pi4()) {
        printf("Tests müssen auf einem Raspberry Pi 4 ausgeführt werden\n");
        return 77;
    }

    // BCM-Peripherie initialisieren
    void* bcm = memory_map_physical(bcm_host_get_peripheral_address(), 
                                  bcm_host_get_peripheral_size());
    if (!bcm) {
        printf("Konnte BCM-Peripherie nicht mappen\n");
        return 1;
    }

    bcm283x_dma_init(bcm + DMA_BASE_OFFSET);
    bcm283x_pcm_init(bcm + PCM_BASE_OFFSET);

    UNITY_BEGIN();
    RUN_TEST(test_Performance);
    munmap(bcm, bcm_host_get_peripheral_size());
    
    return UNITY_END();
}