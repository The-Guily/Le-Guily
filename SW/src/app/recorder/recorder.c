#include "recorder.h"
#include "robot_config.h"
#include "priorities.h"
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <string.h>
#include <zephyr/storage/flash_map.h>
#include <stdio.h>
#include <zephyr/drivers/uart.h>

LOG_MODULE_REGISTER(recorder, LOG_LEVEL_INF);

#define DATALOG_CAPACITY (DATALOG_SECONDS * 1000 / CONTROL_PERIOD_MS)

#define SAVE_PAGE_SIZE 4096U       // taille d'une page de flash
#define SAVE_MAGIC     0x4C47444CU // signature : une copie complète est présente
#define SAVE_SIZE      (SAVE_PAGE_SIZE + ROUND_UP(DATALOG_CAPACITY * sizeof(struct datalog_entry), SAVE_PAGE_SIZE))

BUILD_ASSERT(SAVE_SIZE <= DT_REG_SIZE(DT_NODELABEL(slot1_partition)), "enregistrement trop grand pour la flash");

/** Page de garde : tout ce qu'il faut pour relire l'essai plus tard. */
struct save_header {
    uint32_t magic;
    uint32_t count;
    uint32_t stop_mode; // robot_mode_t
    float filter_alpha;
    float speed_kp;
    float speed_ki;
    float speed_kd;
    float max_angle;
    float angle_kp;
    float angle_ki;
    float angle_kd;
    float max_cmd;
};

BUILD_ASSERT(sizeof(struct save_header) % 8 == 0, "la flash s'ecrit par blocs de 8 octets");

static struct datalog_entry entries[DATALOG_CAPACITY];

static datalog_t recording = {.entries = entries, .capacity = DATALOG_CAPACITY};

K_SEM_DEFINE(save_request, 0, 1);
static atomic_t busy;
static const struct device *const console = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
static robot_mode_t last_stop_mode;

void recorder_add(const struct datalog_entry *entry) {

    datalog_add(&recording, entry);
}

bool recorder_is_busy(void) {

    return atomic_get(&busy) != 0;
}

void recorder_save(robot_mode_t stop_mode) {

    last_stop_mode = stop_mode;
    atomic_set(&busy, 1);
    k_sem_give(&save_request);
}

static int save_to_flash(void) {

    const struct flash_area *area;
    int err = flash_area_open(PARTITION_ID(slot1_partition), &area);

    if (err != 0) {
        return err;
    }

    err = flash_area_erase(area, 0, SAVE_SIZE);

    // deux lignes à la fois : 40 octets, un multiple de 8
    for (uint32_t i = 0; err == 0 && i < recording.count; i += 2) {

        struct datalog_entry pair[2];
        memset(pair, 0, sizeof(pair));

        datalog_get(&recording, i, &pair[0]);
        datalog_get(&recording, i + 1, &pair[1]); // reste à zéro si elle n'existe pas

        err = flash_area_write(area, SAVE_PAGE_SIZE + i * sizeof(struct datalog_entry), pair, sizeof(pair));
    }

    // page de garde en dernier : elle prouve que la copie est complète
    if (err == 0) {
        struct save_header header = {
            .magic = SAVE_MAGIC,
            .count = recording.count,
            .stop_mode = last_stop_mode,
            .filter_alpha = FILTER_ALPHA,
            .speed_kp = SPEED_KP,
            .speed_ki = SPEED_KI,
            .speed_kd = SPEED_KD,
            .max_angle = MAX_ANGLE,
            .angle_kp = ANGLE_KP,
            .angle_ki = ANGLE_KI,
            .angle_kd = ANGLE_KD,
            .max_cmd = MAX_CMD,
        };
        err = flash_area_write(area, 0, &header, sizeof(header));
    }

    flash_area_close(area);
    return err;
}

static void send_line(const char *text) {

    while (*text != '\0') {
        uart_poll_out(console, *text);
        text++;
    }
    k_msleep(2); // laisse l'USB se vider, sinon il jette des octets
}

static void send_uint(const char *name, uint32_t value) {

    char line[48];
    snprintf(line, sizeof(line), "#%s=%u\r\n", name, value);
    send_line(line);
}

static void send_float(const char *name, float value) {

    char line[48];
    snprintf(line, sizeof(line), "#%s=%.6f\r\n", name, (double)value);
    send_line(line);
}

/** Envoie en CSV l'essai enregistré en flash. */
static void dump_csv(void) {

    const struct flash_area *area;
    struct save_header header;

    if (flash_area_open(PARTITION_ID(slot1_partition), &area) != 0) {
        LOG_ERR("flash inaccessible");
        return;
    }

    int err = flash_area_read(area, 0, &header, sizeof(header));

    if (err != 0 || header.magic != SAVE_MAGIC || header.count > DATALOG_CAPACITY) {
        LOG_WRN("aucun essai enregistre");
        send_line("#DATALOG_EMPTY\r\n");
        flash_area_close(area);
        return;
    }

    send_line("#DATALOG_BEGIN\r\n");
    send_uint("lignes", header.count);
    send_uint("arret", header.stop_mode);
    send_float("filter_alpha", header.filter_alpha);
    send_float("speed_kp", header.speed_kp);
    send_float("speed_ki", header.speed_ki);
    send_float("speed_kd", header.speed_kd);
    send_float("max_angle", header.max_angle);
    send_float("angle_kp", header.angle_kp);
    send_float("angle_ki", header.angle_ki);
    send_float("angle_kd", header.angle_kd);
    send_float("max_cmd", header.max_cmd);
    send_line("temps_ms;angle_mrad;angle_voulu_mrad;vitesse_mm_s;commande_pour_mille\r\n");

    for (uint32_t i = 0; i < header.count; i++) {

        struct datalog_entry entry;
        char line[80];

        if (flash_area_read(area, SAVE_PAGE_SIZE + i * sizeof(entry), &entry, sizeof(entry)) != 0) {
            LOG_ERR("lecture interrompue a la ligne %u", i);
            flash_area_close(area);
            return;
        }

        snprintf(line, sizeof(line), "%u;%d;%d;%d;%d\r\n", entry.time_ms, (int)(entry.angle * 1000.0f), (int)(entry.target_angle * 1000.0f),
                 (int)(entry.speed * 1000.0f), (int)(entry.cmd * 10.0f));
        send_line(line);
    }
    send_line("#DATALOG_END\r\n");
    flash_area_close(area);
}

static void thread_recorder(void *p1, void *p2, void *p3) {

    while (1) {

        if (k_sem_take(&save_request, K_MSEC(100)) != 0) {

            unsigned char key;

            if (uart_poll_in(console, &key) == 0 && key == 'd') {
                dump_csv();
            }
            continue; // recommence la boucle
        }
        uint32_t begin_ms = k_uptime_get_32();
        int err = save_to_flash();

        if (err != 0) {
            LOG_ERR("copie en flash impossible (%d)", err);
        } else {
            LOG_INF("%u lignes copiees en %u ms", recording.count, k_uptime_get_32() - begin_ms);
        }

        atomic_set(&busy, 0);
    }
}

K_THREAD_DEFINE(thread_recorder_id, 2048, thread_recorder, NULL, NULL, NULL, PRIORITY_RECORDER, 0, 0);
