/* SPDX-License-Identifier: MIT */

/* The music on its way to the output. The host has no call for it, so this
 * reads the firmware's AudioOutputQueue in RAM and never writes there: a ring
 * of 16-bit stereo frames that the player fills up to three quarters of a
 * second before they are heard. Game sounds are added after it.
 *
 * The queue has no running count, so each call adds what the write position
 * moved since the last one. That works while calls come faster than the ring
 * goes round. After a longer gap, or when a song picked by hand empties the
 * queue, the count goes on from there with `restarts` raised. A seek leaves
 * the queue to play out. */

#include "eapp.h"
#include "eapp_libc.h"
#include "osos-2.0.5.h"

/* Where the two objects are; the host test puts its own here. */
#ifndef EAPP_MUSIC_QUEUE
#define EAPP_MUSIC_QUEUE ADDR_AudioOutputQueue
#define EAPP_MUSIC_MIXER ADDR_AudioMixer
#define EAPP_MUSIC_AT(address) ((const void *)(address))
#define EAPP_MUSIC_RAM(address) ((address) >= DRAM_BASE && (address) < DRAM_END)
#endif

#define FRAME_BYTES 4
#define RING_MIN 0x1000
#define RING_MAX 0x100000
/* What the output takes at once, above what the clock accounts for. */
#define TAKEN_AT_ONCE 0x4000

static uint32_t word(uintptr_t object, uint32_t offset)
{
    return *(const volatile uint32_t *)(object + offset);
}

struct queue {
    uint32_t start, bytes, write, queued, rate;
};

/* The queue as it is now; 0 when it holds nothing this code understands. */
static int read_queue(struct queue *queue)
{
    const uintptr_t object = (uintptr_t)EAPP_MUSIC_QUEUE;
    unsigned tries = 4;
    do { /* the player writes from a task of its own */
        queue->write = word(object, AudioOutputQueue_committed_write);
        queue->queued = word(object, AudioOutputQueue_queued_bytes);
        if (!tries--)
            return 0;
    } while (queue->write != word(object, AudioOutputQueue_committed_write) ||
             queue->queued != word(object, AudioOutputQueue_queued_bytes));
    queue->start = word(object, AudioOutputQueue_ring_start);
    const uint32_t end = word(object, AudioOutputQueue_ring_end);
    queue->bytes = end - queue->start;
    queue->rate = word((uintptr_t)EAPP_MUSIC_MIXER, AudioMixer_output_rate);
    return EAPP_MUSIC_RAM(queue->start) && EAPP_MUSIC_RAM(end - 1) && end > queue->start &&
           queue->bytes >= RING_MIN && queue->bytes <= RING_MAX && queue->write >= queue->start &&
           queue->write <= end && queue->queued <= queue->bytes && queue->rate >= 8000 &&
           queue->rate <= 48000 &&
           !((queue->start | queue->bytes | queue->write | queue->queued) % FRAME_BYTES);
}

/* The last call's queue, and the frames counted up to its write position. */
static struct queue last;
static uint32_t last_ms, written, restarts;

/* Counts on to `now`; 0 when the frames in between are not known. */
static int follow(const struct queue *now, uint32_t ms)
{
    const uint32_t passed = ms - last_ms;
    if (now->start != last.start || now->bytes != last.bytes || now->rate != last.rate)
        return 0;
    const uint32_t ring_ms = now->bytes / FRAME_BYTES * 1000 / now->rate;
    if (passed >= ring_ms)
        return 0;
    const uint32_t added = (now->write + now->bytes - last.write) % now->bytes;
    /* More left than was there, or than the output can have played, means
     * the queue was emptied and filled again. */
    if (last.queued + added < now->queued)
        return 0;
    const uint32_t taken = last.queued + added - now->queued;
    if (taken > passed * now->rate / 1000 * FRAME_BYTES + TAKEN_AT_ONCE)
        return 0;
    written += added / FRAME_BYTES;
    return 1;
}

int eapp_music_output(struct eapp_music_output *output)
{
    struct queue now;
    const uint32_t ms = eapp_ticks_ms();
    memset(output, 0, sizeof *output);
    if (!read_queue(&now)) {
        last.bytes = 0;
        return 0;
    }
    if (!follow(&now, ms)) {
        written += now.queued / FRAME_BYTES;
        ++restarts;
    }
    last = now;
    last_ms = ms;
    output->rate = now.rate;
    output->written = written;
    output->next = written - now.queued / FRAME_BYTES;
    output->delay = AudioOutput_BufferFrames * AudioOutput_BufferCount;
    output->restarts = restarts;
    return 1;
}

uint32_t eapp_music_samples(uint32_t from, int16_t *out, uint32_t frames)
{
    const uint32_t behind = written - from; /* how far before the newest */
    if (!last.bytes || !behind || behind > last.queued / FRAME_BYTES)
        return 0;
    if (frames > behind)
        frames = behind;
    uint32_t at = (last.write - last.start + last.bytes - behind * FRAME_BYTES) % last.bytes;
    const uint32_t first = (last.bytes - at) / FRAME_BYTES < frames
                               ? (last.bytes - at) / FRAME_BYTES
                               : frames;
    memcpy(out, EAPP_MUSIC_AT(last.start + at), first * FRAME_BYTES);
    memcpy(out + first * 2, EAPP_MUSIC_AT(last.start), (frames - first) * FRAME_BYTES);
    return frames;
}
