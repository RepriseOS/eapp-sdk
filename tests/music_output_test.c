/* SPDX-License-Identifier: GPL-3.0-only */

/* The music's samples from a stand-in for the firmware's queue: frames are
 * counted across the ring's end, copied from the right place, and counted
 * anew after a flush, a long gap or another rate; objects that make no sense
 * give no music. */

/* The source below declares memcpy itself; no fortified macro may be in its way. */
#undef _FORTIFY_SOURCE
#define _FORTIFY_SOURCE 0
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* The queue holds 32-bit addresses, so the ring has a made-up one. */
static uint32_t fake_queue[128], fake_mixer[64];
static int ram_ok = 1;
#define EAPP_MUSIC_QUEUE fake_queue
#define EAPP_MUSIC_MIXER fake_mixer
#define EAPP_MUSIC_RAM(address) ((void)(address), ram_ok)
#define RING 0x20000
static uint8_t *ring;

#define EAPP_MUSIC_AT(address) ((const void *)(ring + ((address) - 0x10000000)))
#include "../runtime/music_output.c"

static uint32_t clock_ms;
uint32_t eapp_ticks_ms(void)
{
    return clock_ms;
}

#define FIELD(object, name) object[(name) / 4]
static uint32_t made; /* the number of the next frame, as its samples */

static void add(uint32_t frames)
{
    uint32_t at = FIELD(fake_queue, AudioOutputQueue_committed_write) - 0x10000000;
    for (uint32_t i = 0; i < frames; i++, made++, at = (at + 4) % RING)
        memcpy(ring + at, (int16_t[]){(int16_t)made, (int16_t)(made >> 16)}, 4);
    FIELD(fake_queue, AudioOutputQueue_committed_write) = at + 0x10000000;
    FIELD(fake_queue, AudioOutputQueue_queued_bytes) += frames * 4;
}

static void play(uint32_t frames)
{
    assert(FIELD(fake_queue, AudioOutputQueue_queued_bytes) >= frames * 4);
    FIELD(fake_queue, AudioOutputQueue_queued_bytes) -= frames * 4;
}

static void flush(void)
{
    FIELD(fake_queue, AudioOutputQueue_committed_write) = 0x10000000;
    FIELD(fake_queue, AudioOutputQueue_queued_bytes) = 0;
}

int main(void)
{
    static uint8_t bytes[RING];
    static int16_t pcm[RING / 2];
    struct eapp_music_output output;
    ring = bytes;

    /* Nothing there yet, as before the first song. */
    assert(!eapp_music_output(&output) && !output.rate);
    assert(eapp_music_samples(0, pcm, 16) == 0);

    FIELD(fake_queue, AudioOutputQueue_ring_start) = 0x10000000;
    FIELD(fake_queue, AudioOutputQueue_ring_end) = 0x10000000 + RING;
    FIELD(fake_mixer, AudioMixer_output_rate) = 44100;
    flush();
    add(20000);
    assert(eapp_music_output(&output));
    assert(output.rate == 44100 && output.written == 20000 && output.next == 0);
    const uint32_t first = output.restarts;

    /* Many times round the ring: every frame once and in order. */
    assert(eapp_music_samples(0, pcm, 30000) == 20000);
    uint32_t next = 20000;
    for (int i = 0; i < 400; i++) {
        clock_ms += 33;
        play(1455);
        add(i % 3 ? 1455 : 1000);
        if (i % 3 == 2)
            add(455);
        assert(eapp_music_output(&output) && output.restarts == first);
        assert(output.written == made);
        assert(output.next == made - FIELD(fake_queue, AudioOutputQueue_queued_bytes) / 4);
        for (uint32_t got; (got = eapp_music_samples(next, pcm, 700)); next += got)
            for (uint32_t k = 0; k < got; k++)
                assert((uint16_t)pcm[k * 2] == (uint16_t)(next + k) &&
                       (uint16_t)pcm[k * 2 + 1] == (uint16_t)((next + k) >> 16));
        assert(next == output.written);
    }
    /* Frames that were heard, or are still to come, are not there. */
    assert(eapp_music_samples(output.next - 1, pcm, 1) == 0);
    assert(eapp_music_samples(output.written, pcm, 1) == 0);

    /* Paused: nothing moves, however long, as long as calls go on. */
    for (int i = 0; i < 100; i++) {
        const uint32_t before = output.next;
        clock_ms += 33;
        assert(eapp_music_output(&output) && output.next == before && output.restarts == first);
    }

    /* A song picked by hand empties the queue. */
    clock_ms += 33;
    flush();
    add(300);
    assert(eapp_music_output(&output) && output.restarts == first + 1);
    assert(output.written - output.next == 300);
    assert(eapp_music_samples(output.next, pcm, 9999) == 300);
    assert((uint16_t)pcm[0] == (uint16_t)(made - 300));

    /* A gap longer than the ring, then another rate. */
    clock_ms += 900;
    play(300);
    add(5000);
    assert(eapp_music_output(&output) && output.restarts == first + 2);
    FIELD(fake_mixer, AudioMixer_output_rate) = 48000;
    assert(eapp_music_output(&output) && output.restarts == first + 3 && output.rate == 48000);

    /* Values no queue has. */
    uint32_t good[128];
    memcpy(good, fake_queue, sizeof good);
    const struct {
        uint32_t offset, value;
    } bad[] = {
        {AudioOutputQueue_ring_start, 0},
        {AudioOutputQueue_ring_end, 0x0fff0000},
        {AudioOutputQueue_ring_end, 0x7fffffff},
        {AudioOutputQueue_committed_write, 0x0ffffffc},
        {AudioOutputQueue_committed_write, 0x10000002},
        {AudioOutputQueue_queued_bytes, RING + 4},
    };
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        fake_queue[bad[i].offset / 4] = bad[i].value;
        assert(!eapp_music_output(&output));
        assert(eapp_music_samples(output.next, pcm, 1) == 0);
        memcpy(fake_queue, good, sizeof good);
    }
    ram_ok = 0;
    assert(!eapp_music_output(&output));
    ram_ok = 1;
    FIELD(fake_mixer, AudioMixer_output_rate) = 0;
    assert(!eapp_music_output(&output));
    puts("music output checks passed");
    return 0;
}
