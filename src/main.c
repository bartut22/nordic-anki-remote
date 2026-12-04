/* Bluetooth transport for the four-button Study Remote. */
#include <errno.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/printk.h>
#include <zephyr/settings/settings.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/hci.h>
#include <bluetooth/services/hids.h>
#include <dk_buttons_and_leds.h>
#include "controls.h"

#define REPORT_SIZE 8
BT_HIDS_DEF(hids, 1, REPORT_SIZE);
K_MUTEX_DEFINE(link_lock);
static struct bt_conn *link;
static atomic_t boot_mode;
static atomic_t overflow;
static atomic_t link_epoch;
struct button_event { uint32_t mask, time; };
K_MSGQ_DEFINE(events, sizeof(struct button_event), 32, 4);

static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR),
    BT_DATA_BYTES(BT_DATA_GAP_APPEARANCE, 0xc1, 0x03),
    BT_DATA_BYTES(BT_DATA_UUID16_ALL, BT_UUID_16_ENCODE(BT_UUID_HIDS_VAL)),
};
static const struct bt_data sd[] = {
    BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME,
            sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};
static const uint8_t report_map[] = {
    0x05,0x01, 0x09,0x06, 0xa1,0x01, /* keyboard application */
    0x05,0x07, 0x19,0xe0, 0x29,0xe7, 0x15,0x00, 0x25,0x01,
    0x75,0x01, 0x95,0x08, 0x81,0x02, /* modifier bits */
    0x95,0x01, 0x75,0x08, 0x81,0x01, /* reserved */
    0x95,0x06, 0x75,0x08, 0x15,0x00, 0x25,0x65,
    0x05,0x07, 0x19,0x00, 0x29,0x65, 0x81,0x00, /* six key usages */
    0x95,0x05, 0x75,0x01, 0x05,0x08, 0x19,0x01, 0x29,0x05,
    0x91,0x02, 0x95,0x01, 0x75,0x03, 0x91,0x01, /* host LEDs */
    0xc0
};

static struct bt_conn *get_link(void)
{
    k_mutex_lock(&link_lock, K_FOREVER);
    struct bt_conn *c = link ? bt_conn_ref(link) : NULL;
    k_mutex_unlock(&link_lock);
    return c;
}

static void connected(struct bt_conn *c, uint8_t err)
{
    if (err) { printk("Connect failed: %u\n", err); return; }
    atomic_clear(&boot_mode);
    int rc = bt_hids_connected(&hids, c);
    if (rc) {
        printk("HID connection failed: %d\n", rc);
        bt_conn_disconnect(c, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
        return;
    }
    k_mutex_lock(&link_lock, K_FOREVER);
    link = bt_conn_ref(c);
    atomic_inc(&link_epoch);
    k_mutex_unlock(&link_lock);
    printk("Connected; waiting for encrypted HID subscription\n");
}

static void disconnected(struct bt_conn *c, uint8_t reason)
{
    k_mutex_lock(&link_lock, K_FOREVER);
    struct bt_conn *old = link == c ? link : NULL;
    if (old) {
        link = NULL;
        atomic_inc(&link_epoch);
    }
    k_mutex_unlock(&link_lock);
    if (old) {
        bt_hids_disconnected(&hids, c);
        bt_conn_unref(old);
    }
    printk("Disconnected: %u\n", reason);
}
BT_CONN_CB_DEFINE(callbacks) = {
    .connected = connected, .disconnected = disconnected,
};

static void protocol_changed(enum bt_hids_pm_evt evt, struct bt_conn *c)
{
    ARG_UNUSED(c);
    if (evt == BT_HIDS_PM_EVT_BOOT_MODE_ENTERED) atomic_set(&boot_mode, 1);
    if (evt == BT_HIDS_PM_EVT_REPORT_MODE_ENTERED) atomic_clear(&boot_mode);
}

static int init_hid(void)
{
    struct bt_hids_init_param p = {0};
    p.rep_map.data = report_map;
    p.rep_map.size = sizeof(report_map);
    p.info.bcd_hid = 0x0111;
    p.info.flags = BT_HIDS_NORMALLY_CONNECTABLE;
    p.is_kb = true;
    p.pm_evt_handler = protocol_changed;
    p.inp_rep_group_init.cnt = 1;
    p.inp_rep_group_init.reports[0].size = REPORT_SIZE;
    p.inp_rep_group_init.reports[0].id = 0;
    p.outp_rep_group_init.cnt = 1;
    p.outp_rep_group_init.reports[0].size = 1;
    p.outp_rep_group_init.reports[0].id = 0;
    return bt_hids_init(&hids, &p);
}

static void advertise(void)
{
    const struct bt_le_adv_param *p = BT_LE_ADV_PARAM(
        BT_LE_ADV_OPT_CONN, BT_GAP_ADV_FAST_INT_MIN_2,
        BT_GAP_ADV_FAST_INT_MAX_2, NULL);
    int rc = bt_le_adv_start(p, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
    if (rc && rc != -EALREADY && rc != -ENOMEM)
        printk("Advertising retry: %d\n", rc);
}

static void buttons_changed(uint32_t mask, uint32_t changed)
{
    ARG_UNUSED(changed);
    struct button_event e = { mask, k_uptime_get_32() };
    if (k_msgq_put(&events, &e, K_NO_WAIT)) atomic_set(&overflow, 1);
}

/* Send one physical keystroke. Never queue commands across a connection.
 * A failed release triggers retries and, if necessary, a disconnect.
 */
static int send_report(struct bt_conn *c, bool boot, uint8_t *report)
{
    return boot ? bt_hids_boot_kb_inp_rep_send(&hids, c, report, REPORT_SIZE, NULL)
                : bt_hids_inp_rep_send(&hids, c, 0, report, REPORT_SIZE, NULL);
}
static void send_key(struct result r, atomic_val_t epoch)
{
    struct bt_conn *c = get_link();
    if (!c) return;
    if (epoch != atomic_get(&link_epoch) || bt_conn_get_security(c) < BT_SECURITY_L2) {
        bt_conn_unref(c);
        return;
    }
    bool boot = atomic_get(&boot_mode);
    uint8_t down[REPORT_SIZE] = {r.modifier, 0, r.key};
    uint8_t up[REPORT_SIZE] = {0};
    int rc = send_report(c, boot, down);
    if (!rc) {
        k_sleep(K_MSEC(35));
        for (unsigned i = 0; i < 5; i++) {
            rc = send_report(c, boot, up);
            if (!rc || epoch != atomic_get(&link_epoch)) break;
            k_sleep(K_MSEC(30));
        }
        if (rc && epoch == atomic_get(&link_epoch)) {
            printk("Release failed; disconnecting: %d\n", rc);
            bt_conn_disconnect(c, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
        }
    } else {
        printk("Key dropped: %d\n", rc);
    }
    bt_conn_unref(c);
}

static void forget_bonds(void)
{
    bt_le_adv_stop();
    struct bt_conn *c = get_link();
    if (c) {
        bt_conn_disconnect(c, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
        bt_conn_unref(c);
    }
    int rc = bt_unpair(BT_ID_DEFAULT, BT_ADDR_LE_ANY);
    printk("Clear bonds: %d\n", rc);
}

static void leds(const struct controls *s, uint32_t now, uint32_t profile_until)
{
    struct bt_conn *c = get_link();
    bool ready = c && bt_conn_get_security(c) >= BT_SECURITY_L2;
    uint32_t mask = s->mode == STUDY ? DK_LED1_MSK : DK_LED2_MSK;
    if (ready || (now / 500u) % 2u) mask |= DK_LED4_MSK;
    if ((int32_t)(profile_until - now) > 0) {
        uint32_t phase = (3000u - (profile_until - now)) % 1000u;
        if (phase < ((uint32_t)s->host + 1u) * 200u && (phase / 100u) % 2u == 0)
            mask |= DK_LED3_MSK;
    }
    dk_set_leds(mask);
    if (c) bt_conn_unref(c);
}

int main(void)
{
    int rc = dk_leds_init();
    if (!rc) rc = dk_buttons_init(buttons_changed);
    if (!rc) rc = init_hid();
    if (!rc) rc = bt_enable(NULL);
    if (!rc) rc = settings_load();
    if (rc) { printk("Initialization failed: %d\n", rc); return rc; }

    struct controls s = {.mode = STUDY, .host = WINDOWS};
    uint32_t now = k_uptime_get_32();
    s.mask = dk_get_buttons() & 15u;
    s.blocked = s.mask != 0;
    s.since = now;
    k_msgq_purge(&events);
    atomic_val_t epoch = atomic_get(&link_epoch);
    uint32_t last_adv = now - 1000u, profile_until = now;
    for (;;) {
        struct button_event e;
        int got = k_msgq_get(&events, &e, K_MSEC(50));
        now = k_uptime_get_32();
        atomic_val_t current_epoch = atomic_get(&link_epoch);
        if (atomic_cas(&overflow, 1, 0) || current_epoch != epoch) {
            /* Lost input or a new host: suppress any in-flight gesture. */
            epoch = current_epoch;
            k_msgq_purge(&events);
            s.mask = dk_get_buttons() & 15u;
            s.since = now;
            s.blocked = s.mask != 0;
            continue;
        }
        struct result r = got == 0 ? controls_step(&s, e.mask, e.time)
                                   : controls_step(&s, s.mask, now);
        switch (r.action) {
        case KEY: send_key(r, epoch); break;
        case HOST_CHANGED:
            profile_until = now + 3000u;
            printk("Host profile: %d\n", s.host);
            break;
        case MODE_CHANGED: printk("Mode: %d\n", s.mode); break;
        case FORGET_BONDS: forget_bonds(); break;
        default: break;
        }
        if (now - last_adv >= 1000u) {
            struct bt_conn *c = get_link();
            if (c) bt_conn_unref(c);
            else advertise();
            last_adv = now;
        }
        leds(&s, now, profile_until);
    }
}
