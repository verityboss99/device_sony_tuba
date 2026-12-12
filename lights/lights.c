/*
 * Copyright (C) 2014 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "lights"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <hardware/lights.h>
#include <log/log.h>

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static struct light_state_t g_notification;
static struct light_state_t g_attention;
static struct light_state_t g_battery;

static const char *const LCD_FILE = "/sys/class/leds/lcd-backlight/brightness";

static int write_int(const char *path, int value)
{
    char buffer[20];
    int len = snprintf(buffer, sizeof(buffer), "%d\n", value);
    int fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        int error = errno;
        ALOGE("failed to open %s: %s", path, strerror(error));
        return -error;
    }

    ssize_t written = write(fd, buffer, len);
    int error = (written == len) ? 0 : (written < 0 ? errno : EIO);
    close(fd);
    if (error != 0)
        ALOGE("failed to write %s: %s", path, strerror(error));
    return -error;
}

static int write_channel(const char *channel, const char *attribute, int value)
{
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/leds/%s/%s", channel, attribute);
    return write_int(path, value);
}

static int is_lit(const struct light_state_t *state)
{
    return state->color & 0x00ffffff;
}

static int rgb_to_brightness(const struct light_state_t *state)
{
    int color = state->color & 0x00ffffff;
    return ((77 * ((color >> 16) & 0xff)) +
            (150 * ((color >> 8) & 0xff)) +
            (29 * (color & 0xff))) >> 8;
}

static int set_light_backlight(struct light_device_t *dev __unused,
                               const struct light_state_t *state)
{
    int brightness = rgb_to_brightness(state);
    pthread_mutex_lock(&g_lock);
    int err = write_int(LCD_FILE, brightness);
    pthread_mutex_unlock(&g_lock);
    return err;
}

static int set_rgb_channel(const char *channel, int value, int on_ms, int off_ms)
{
    // Sony's driver keeps these attributes present even without an LED trigger.
    // Configure the channel before writing blink=1 to start hardware pulsing.
    int error = write_channel(channel, "blink", 0);
    if (error != 0)
        return error;

    if (value == 0 || on_ms <= 0 || off_ms <= 0)
        return write_channel(channel, "brightness", value);

    error = write_channel(channel, "brightness", 0);
    if (error == 0)
        error = write_channel(channel, "blink_brightness", value);
    if (error == 0)
        error = write_channel(channel, "delay_on", on_ms);
    if (error == 0)
        error = write_channel(channel, "delay_off", off_ms);
    if (error == 0)
        error = write_channel(channel, "blink", 1);
    return error;
}

static int handle_speaker_light_locked(void)
{
    const struct light_state_t *state = &g_battery;
    if (is_lit(&g_notification))
        state = &g_notification;
    else if (is_lit(&g_attention))
        state = &g_attention;

    int on_ms = 0;
    int off_ms = 0;
    if (state->flashMode == LIGHT_FLASH_TIMED) {
        on_ms = state->flashOnMS;
        off_ms = state->flashOffMS;
    }

    const unsigned int color = state->color;
    int red = set_rgb_channel("red", (color >> 16) & 0xff, on_ms, off_ms);
    int green = set_rgb_channel("green", (color >> 8) & 0xff, on_ms, off_ms);
    int blue = set_rgb_channel("blue", color & 0xff, on_ms, off_ms);
    if (red != 0)
        return red;
    return green != 0 ? green : blue;
}

static int set_light_battery(struct light_device_t *dev __unused,
                             const struct light_state_t *state)
{
    pthread_mutex_lock(&g_lock);
    g_battery = *state;
    int error = handle_speaker_light_locked();
    pthread_mutex_unlock(&g_lock);
    return error;
}

static int set_light_notifications(struct light_device_t *dev __unused,
                                   const struct light_state_t *state)
{
    pthread_mutex_lock(&g_lock);
    g_notification = *state;
    int error = handle_speaker_light_locked();
    pthread_mutex_unlock(&g_lock);
    return error;
}

static int set_light_attention(struct light_device_t *dev __unused,
                               const struct light_state_t *state)
{
    pthread_mutex_lock(&g_lock);
    g_attention = *state;
    if (state->flashMode == LIGHT_FLASH_NONE)
        g_attention.color = 0;
    int error = handle_speaker_light_locked();
    pthread_mutex_unlock(&g_lock);
    return error;
}

static int close_lights(struct light_device_t *dev)
{
    free(dev);
    return 0;
}

static int open_lights(const struct hw_module_t *module, const char *name,
                       struct hw_device_t **device)
{
    int (*set_light)(struct light_device_t *dev, const struct light_state_t *state);

    if (strcmp(LIGHT_ID_BACKLIGHT, name) == 0) {
        set_light = set_light_backlight;
    } else if (strcmp(LIGHT_ID_BATTERY, name) == 0) {
        set_light = set_light_battery;
    } else if (strcmp(LIGHT_ID_NOTIFICATIONS, name) == 0) {
        set_light = set_light_notifications;
    } else if (strcmp(LIGHT_ID_ATTENTION, name) == 0) {
        set_light = set_light_attention;
    } else {
        return -EINVAL;
    }

    struct light_device_t *dev = calloc(1, sizeof(struct light_device_t));
    if (!dev)
        return -ENOMEM;

    dev->common.tag = HARDWARE_DEVICE_TAG;
    dev->common.version = 0;
    dev->common.module = (struct hw_module_t *)module;
    dev->common.close = (int (*)(struct hw_device_t *))close_lights;
    dev->set_light = set_light;

    *device = (struct hw_device_t *)dev;
    return 0;
}

static struct hw_module_methods_t lights_module_methods = {
    .open = open_lights,
};

struct hw_module_t HAL_MODULE_INFO_SYM = {
    .tag = HARDWARE_MODULE_TAG,
    .module_api_version = 1,
    .id = LIGHTS_HARDWARE_MODULE_ID,
    .name = "MT6755 Lights HAL",
    .author = "LineageOS",
    .methods = &lights_module_methods,
};
