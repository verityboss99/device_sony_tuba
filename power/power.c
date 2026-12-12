/*
 * Copyright (C) 2019 The LineageOS Project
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

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#define LOG_TAG "PowerHAL_MT6755"
#include <utils/Log.h>

#include <hardware/hardware.h>
#include <hardware/power.h>

#define INTERACTIVE_DIR "/sys/devices/system/cpu/cpufreq/interactive/"
#define BOOSTPULSE_PATH INTERACTIVE_DIR "boostpulse"
#define GO_HISPEED_LOAD_PATH INTERACTIVE_DIR "go_hispeed_load"
#define HISPEED_FREQ_PATH INTERACTIVE_DIR "hispeed_freq"
#define IO_IS_BUSY_PATH INTERACTIVE_DIR "io_is_busy"
#define TIMER_RATE_PATH INTERACTIVE_DIR "timer_rate"

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int low_power = 0;
static int is_interactive = 1;

static void sysfs_write(const char *path, const char *s)
{
    int fd = open(path, O_WRONLY | O_NONBLOCK);
    if (fd < 0) {
        ALOGV("Failed to open %s: %s", path, strerror(errno));
        return;
    }

    ssize_t len = (ssize_t)strlen(s);
    if (write(fd, s, len) < 0) {
        ALOGV("Failed to write %s: %s", path, strerror(errno));
    }
    close(fd);
}

static void apply_interactive_profile_locked(void)
{
    if (!is_interactive) {
        sysfs_write(TIMER_RATE_PATH, "50000");
        sysfs_write(HISPEED_FREQ_PATH, "598000");
        sysfs_write(IO_IS_BUSY_PATH, "0");
    } else if (low_power) {
        sysfs_write(TIMER_RATE_PATH, "40000");
        sysfs_write(HISPEED_FREQ_PATH, "689000");
        sysfs_write(GO_HISPEED_LOAD_PATH, "95");
        sysfs_write(IO_IS_BUSY_PATH, "0");
    } else {
        sysfs_write(TIMER_RATE_PATH, "20000");
        sysfs_write(HISPEED_FREQ_PATH, "1014000");
        sysfs_write(GO_HISPEED_LOAD_PATH, "85");
        sysfs_write(IO_IS_BUSY_PATH, "1");
    }
}

static void power_init(struct power_module *module __unused)
{
    pthread_mutex_lock(&lock);
    apply_interactive_profile_locked();
    pthread_mutex_unlock(&lock);
}

static void power_set_interactive(struct power_module *module __unused, int on)
{
    pthread_mutex_lock(&lock);
    is_interactive = on ? 1 : 0;
    apply_interactive_profile_locked();
    pthread_mutex_unlock(&lock);
}

static void power_hint(struct power_module *module __unused, power_hint_t hint, void *data)
{
    switch (hint) {
    case POWER_HINT_INTERACTION:
    case POWER_HINT_LAUNCH:
        pthread_mutex_lock(&lock);
        if (is_interactive && !low_power) {
            sysfs_write(BOOSTPULSE_PATH, "1");
        }
        pthread_mutex_unlock(&lock);
        break;
    case POWER_HINT_LOW_POWER:
        pthread_mutex_lock(&lock);
        low_power = (data != NULL && *(const int *)data != 0) ? 1 : 0;
        apply_interactive_profile_locked();
        pthread_mutex_unlock(&lock);
        break;
    default:
        break;
    }
}

static struct hw_module_methods_t power_module_methods = {
    .open = NULL,
};

struct power_module HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = POWER_MODULE_API_VERSION_0_2,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = POWER_HARDWARE_MODULE_ID,
        .name = "MT6755 Power HAL",
        .author = "LineageOS",
        .methods = &power_module_methods,
    },
    .init = power_init,
    .setInteractive = power_set_interactive,
    .powerHint = power_hint,
    .setFeature = NULL,
    .get_number_of_platform_modes = NULL,
    .get_voter_list = NULL,
    .get_platform_low_power_stats = NULL,
};
