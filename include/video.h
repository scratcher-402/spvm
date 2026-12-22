#include <stdint.h>
#include <stddef.h>

typedef enum {
    PIXEL_FMT_GRAY8 = 0,
    PIXEL_FMT_COLOR8 = 1,
    PIXEL_FMT_RGB24 = 2,
} PixelFormat;

#define VIDEO_PIXEL_FMT_COUNT 3

typedef enum {
    VIDEO_OK = 0,
    VIDEO_ERR_NO_TTY,
    VIDEO_ERR_SYSTEM,
    VIDEO_ERR_INVALID_RESOLUTION,
} VideoError;

#define VIDEO_MAX_X_RES 320
#define VIDEO_MAX_Y_RES 240
#define VIDEO_PIXEL_SIZE 4
#define VIDEO_MEMORY_SIZE (VIDEO_MAX_X_RES * VIDEO_MAX_Y_RES * VIDEO_PIXEL_SIZE)

typedef struct {
    uint32_t x_res;
    uint32_t y_res;
    uint8_t* video_memory;
    size_t video_memory_size;
    PixelFormat pix_fmt;
} VideoOutput;

VideoError video_init(VideoOutput** vp, uint32_t x_res, uint32_t y_res);

VideoError video_update_stage(VideoOutput* video);

void video_free(VideoOutput** vp);
