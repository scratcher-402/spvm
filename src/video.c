#include <unistd.h>
#include <stdlib.h>
#include <inttypes.h>
#include <stdio.h>
#include <assert.h>
#include <sys/ioctl.h>

#include "../include/video.h"
#include "../lib/spdebug.h"

static VideoError video_get_terminal_size(uint32_t* x_res, uint32_t* y_res) {
    struct winsize ws;
    int result = ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws);
    $errno;

    if (result) {
        $err("[video_get_terminal_size] Error while getting terminal size. Result code: %d. Falling back to default value (80x24)", result);

        return VIDEO_ERR_SYSTEM;
    } else {
        uint32_t xs = ws.ws_col / 2;
        uint32_t ys = ws.ws_row;

        if (xs > VIDEO_MAX_X_RES) {
            $warn("Your screen width (%lu) is larger than maximum value (%d). Video output will be cropped.", ws.ws_col / 2, VIDEO_MAX_X_RES);
            xs = VIDEO_MAX_X_RES;
        }

        if (ys > VIDEO_MAX_Y_RES) {
            $warn("Your screen height (%lu) is larger than maximum value (%d). Video output will be cropped.", ws.ws_row, VIDEO_MAX_Y_RES);
            ys = VIDEO_MAX_Y_RES;
        }

        *x_res = xs;
        *y_res = ys;

        return VIDEO_OK;
    }
}

VideoError video_init(VideoOutput** vp, uint32_t x_res, uint32_t y_res) {
    assert(vp != NULL);

    if (*vp != NULL) {
        $warn("[video_init] Pointer to VideoOutput is not null. You may have been overwritten an existing video output structure.");
    }

    VideoOutput* video = calloc(1, sizeof(VideoOutput));
    if (!video) {
        $err("[video_init] Couldn't allocate memory for video output structure.");
        return VIDEO_ERR_SYSTEM;
    }

    if (!isatty(STDOUT_FILENO)) return VIDEO_ERR_NO_TTY;

    VideoError err = VIDEO_OK;
    err = video_get_terminal_size(&video->x_res, &video->y_res);
    if (err) return err;

    if (x_res != 0) {
        if (x_res > video->x_res) {
            $err("[video_init] Provided x_res is larger than your screen width");
            return VIDEO_ERR_INVALID_RESOLUTION;
        }
        if (x_res > VIDEO_MAX_X_RES) {
            $err("[video_init] Provided x_res is larger than maximum value (%d)", VIDEO_MAX_X_RES);
            return VIDEO_ERR_INVALID_RESOLUTION;
        }
        video->x_res = x_res;
    }

    if (y_res != 0) {
        if (y_res > video->y_res) {
            $err("[video_init] Provided y_res is larger than your screen height");
            return VIDEO_ERR_INVALID_RESOLUTION;
        }
        if (y_res > VIDEO_MAX_Y_RES) {
            $err("[video_init] Provided y_res is larger than maximum value (%d)", VIDEO_MAX_Y_RES);
            return VIDEO_ERR_INVALID_RESOLUTION;
        }
        video->y_res = y_res;
    }

    uint8_t* video_memory = calloc(video->x_res * video->y_res, VIDEO_PIXEL_SIZE);
    if (!video_memory) {
        $err("[video_init] Couldn't allocate memory for video memory.");
        return VIDEO_ERR_SYSTEM;
    }
    video->video_memory = video_memory;
    video->video_memory_size = video->x_res * video->y_res * VIDEO_PIXEL_SIZE;

    video->pix_fmt = PIXEL_FMT_RGB24;

    *vp = video;

    return VIDEO_OK;
}

static inline void video_draw_pixel(PixelFormat format, uint8_t* pixel) {
    switch (format) {
        case PIXEL_FMT_RGB24:
            printf("\e[48;2;%" PRIu8 ";%" PRIu8 ";%" PRIu8 "m", pixel[0], pixel[1], pixel[2]);
            break;

        case PIXEL_FMT_COLOR8:
            printf("\e[48;5;%" PRIu8 "m", pixel[0]);
            break;

        case PIXEL_FMT_GRAY8:
            printf("\e[48;2;%" PRIu8 ";%" PRIu8 ";%" PRIu8 "m", pixel[0], pixel[0], pixel[0]);
            break;
    }

    printf("  \e[0m");
}

VideoError video_update_stage(VideoOutput* video) {
    assert(video != NULL);

    printf("\e[%dF", video->y_res);
    printf("\e[?2026h"); // Enable buffering in terminal

    for (uint32_t y = 0; y < video->y_res; y++) {
        for (uint32_t x = 0; x < video->x_res; x++) {
            uint8_t* pixel = &video->video_memory[VIDEO_PIXEL_SIZE * (y * video->x_res + x)];
            video_draw_pixel(video->pix_fmt, pixel);
        }
        putchar('\n');
    }

    printf("\e[?2026l"); // Disable buffering in terminal

    return VIDEO_OK;
}

void video_free(VideoOutput** vp) {
    assert(vp != NULL);

    VideoOutput* video = *vp;
    if (video == NULL) return;

    free(video->video_memory);

    free(video);
    *vp = NULL;
}
