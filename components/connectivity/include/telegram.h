#pragma once
#include "notify_result.h"

/* Stores the bot token and chat id (copied; empty values leave Telegram unconfigured). */
void telegram_init(const char *bot_token, const char *chat_id);

/* One delivery attempt over HTTPS with certificate verification.
 * Retries are decided by the caller. Not thread-safe: call from one task only.
 * subject is unused for Telegram. */
notify_result_t telegram_send(const char *subject, const char *body);