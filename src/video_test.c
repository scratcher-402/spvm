#include "../include/video.h"

int main() {
    VideoOutput* video = NULL;
    video_init(&video, 0, 0);

    video->pix_fmt = PIXEL_FMT_GRAY8;

    for (uint32_t y = 0; y < video->y_res; y++) {
        for (uint32_t x = 0; x < video->x_res; x++) {
            uint8_t red = (x + y) & 0xff;
            uint8_t green = (x + y) & 0xff;
            uint8_t blue = (x + y) & 0xff;

            video->video_memory[VIDEO_PIXEL_SIZE * (y * video->x_res + x)] = red;
        }
    }

    video_update_stage(video);

    video_free(&video);
}
