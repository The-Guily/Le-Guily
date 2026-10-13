/*
 * ============================================================================
 *  Le-Guily - Robot auto-équilibré à deux roues
 *  CESI A4 - Projet SPI
 * ============================================================================
 *
 *  Fichier : ble.c
 *  Rôle    : Bluetooth
 *
 *  Auteurs : Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois
 *
 * ============================================================================
 */

#include "ble.h"
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>

static const struct bt_data ad[] = {
	BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
	BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME,
		sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

static void adv_start(struct k_work *work)
{
	int err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad), NULL, 0);

	if (err) {
		printk("BLE: advertising erreur %d\n", err);
		return;
	}
	printk("BLE: advertising \"%s\"\n", CONFIG_BT_DEVICE_NAME);
}

static K_WORK_DEFINE(adv_work, adv_start);

static void connected(struct bt_conn *conn, uint8_t err)
{
	if (err) {
		printk("BLE: connexion echouee (err 0x%02x)\n", err);
		return;
	}
	printk("BLE: connecte\n");
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
	printk("BLE: deconnecte (raison 0x%02x)\n", reason);
}

static void recycled(void)
{
	k_work_submit(&adv_work);
}

BT_CONN_CB_DEFINE(conn_callbacks) = {
	.connected = connected,
	.disconnected = disconnected,
	.recycled = recycled,
};

#define LG_SVC_UUID  BT_UUID_128_ENCODE(0x4c470001, 0x0000, 0x1000, 0x8000, 0x00805f9b34fb)
#define LG_TELE_UUID BT_UUID_128_ENCODE(0x4c470002, 0x0000, 0x1000, 0x8000, 0x00805f9b34fb)
#define LG_CMD_UUID  BT_UUID_128_ENCODE(0x4c470003, 0x0000, 0x1000, 0x8000, 0x00805f9b34fb)

static const struct bt_uuid_128 svc_uuid  = BT_UUID_INIT_128(LG_SVC_UUID);
static const struct bt_uuid_128 tele_uuid = BT_UUID_INIT_128(LG_TELE_UUID);
static const struct bt_uuid_128 cmd_uuid  = BT_UUID_INIT_128(LG_CMD_UUID);

/* Appelée quand le PC écrit dans "Commande" */
static ssize_t write_cmd(struct bt_conn *conn, const struct bt_gatt_attr *attr,
			 const void *buf, uint16_t len, uint16_t offset, uint8_t flags)
{
	const uint8_t *data = buf;

	printk("BLE: commande recue, %u octet(s), premier = %u\n", len, data[0]);
	/* TODO : transmettre la commande au module concerné */
	return len;
}

BT_GATT_SERVICE_DEFINE(lg_svc,
	BT_GATT_PRIMARY_SERVICE(&svc_uuid),
	BT_GATT_CHARACTERISTIC(&tele_uuid.uuid, BT_GATT_CHRC_NOTIFY,
			       BT_GATT_PERM_NONE, NULL, NULL, NULL),
	BT_GATT_CCC(NULL, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
	BT_GATT_CHARACTERISTIC(&cmd_uuid.uuid,
			       BT_GATT_CHRC_WRITE | BT_GATT_CHRC_WRITE_WITHOUT_RESP,
			       BT_GATT_PERM_WRITE, NULL, write_cmd, NULL),
);

int ble_send(const void *data, uint16_t len)
{
	return bt_gatt_notify(NULL, &lg_svc.attrs[2], data, len);
}


int ble_init(void)
{
	int err = bt_enable(NULL);

	if (err) {
		printk("BLE: bt_enable erreur %d\n", err);
		return err;
	}

	k_work_submit(&adv_work);
	return 0;
}
