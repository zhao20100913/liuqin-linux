/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef __DSI_CMD_BATCH_H__
#define __DSI_CMD_BATCH_H__

/* OEM broadcast DMA flushes after crossing 240 bytes, or at a table boundary.
 * The complete transaction must fit the controller's 512-byte broadcast limit.
 * Prevalidate the entire group before any command can reach the peripheral.
 */
static int dsi_cmd_batch_validate(const struct mipi_dsi_msg *msgs, size_t count,
				  size_t capacity)
{
	size_t i, used = 0;
	int payload = 0;

	if (!msgs || !count || count > 256 || !capacity)
		return -EINVAL;
	for (i = 0; i < count; i++) {
		const struct mipi_dsi_msg *msg = &msgs[i];
		size_t bytes;

		if (msg->type != MIPI_DSI_DCS_LONG_WRITE || !msg->tx_buf ||
		    !msg->tx_len || msg->tx_len > 0xffff || msg->rx_buf ||
		    msg->rx_len || msg->channel > 3 ||
		    msg->flags & ~MIPI_DSI_MSG_USE_LPM ||
		    msg->channel != msgs[0].channel || msg->flags != msgs[0].flags)
			return -EINVAL;
		bytes = ALIGN(msg->tx_len + 4, 4);
		if (bytes > capacity || bytes > 512 ||
		    used + bytes > capacity || used + bytes > 512)
			return -EMSGSIZE;
		used += bytes;
		payload += msg->tx_len;
		if (used > 240 || i + 1 == count)
			used = 0;
	}
	return payload;
}

/* Only called after validation, with the same immutable message array. */
static int dsi_cmd_batch_pack(const struct mipi_dsi_msg *msgs, size_t count,
			      size_t start, u8 *data, size_t *next)
{
	size_t i, used = 0;

	for (i = start; i < count; i++) {
		const struct mipi_dsi_msg *msg = &msgs[i];
		size_t bytes = ALIGN(msg->tx_len + 4, 4);
		bool last = used + bytes > 240 || i + 1 == count;
		u8 *packet = data + used;

		packet[0] = msg->tx_len & 0xff;
		packet[1] = msg->tx_len >> 8;
		packet[2] = msg->type | (msg->channel << 6);
		packet[3] = BIT(6) | (last ? BIT(7) : 0);
		memcpy(packet + 4, msg->tx_buf, msg->tx_len);
		memset(packet + 4 + msg->tx_len, 0xff, bytes - 4 - msg->tx_len);
		used += bytes;
		if (last)
			break;
	}
	*next = i + 1;
	return used;
}
#endif
