/***************************************************************************//**
 * @file
 * @brief Watchdog Manager Service API
 *******************************************************************************
 * # License
 * <b>Copyright 2026 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: Zlib
 *
 * The licensor of this software is Silicon Laboratories Inc.
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 *
 ******************************************************************************/

#ifndef SL_WATCHDOG_MANAGER_H
#define SL_WATCHDOG_MANAGER_H

#include "sl_status.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/***************************************************************************//**
 * @addtogroup watchdog_manager Watchdog Manager
 * @{
 *
 * @brief Watchdog Manager Service
 *
 * @details
 * The Watchdog Manager provides a software watchdog system that allows
 * monitoring multiple periodic code execution streams. It manages a hardware
 * watchdog peripheral and provides multiple virtual software watchdogs that can be
 * created, fed, enabled, and disabled independently.
 *
 * The hardware watchdog is only fed when all enabled software watchdogs have
 * been fed, ensuring that if any monitored code path fails to execute
 * periodically, the system will reset.
 *
 * Key features:
 * - Multiple software watchdogs (up to 32)
 * - Dynamic creation and deletion of software watchdogs
 * - Individual enable/disable control
 * - Stops counting in all sleep modes (EM1/EM2/EM3)
 * - Debug support to identify which watchdog caused a reset
 *
 * UID allocation:
 * - 0x0000-0x00FF: Reserved for customer use.
 * - 0x0100-0x011F: Reserved for Wi-Fi SDK watchdogs.
 * - 0x0120-0xFFFFFFFE: Available for application or service watchdogs.
 * - 0xFFFFFFFF: Reserved for the platform default watchdog.
 *
 * Usage:
 * 1. Call sl_watchdog_manager_init() early in initialization
 * 2. Create software watchdogs with sl_watchdog_manager_create()
 * 3. Call sl_watchdog_manager_start() when ready to enable protection
 * 4. Regularly feed each software watchdog with sl_watchdog_manager_feed()
 *
 ******************************************************************************/

/// @brief Handle for software watchdog instances (bit position 0-31, max 32 watchdogs).
/// Valid values: 0 to 31, where each position corresponds to one watchdog instance.
typedef uint32_t sl_watchdog_handle_t;

/// Hardware watchdog clock source.
/// Default at init is @c SL_WATCHDOG_MANAGER_DEFAULT_CLOCK_SOURCE
typedef enum {
  SL_WATCHDOG_MANAGER_CLOCK_SOURCE_HCLKDIV1024 = 0, ///< HCLK divided by 1024.
  SL_WATCHDOG_MANAGER_CLOCK_SOURCE_LFRCO,           ///< Low-frequency RC oscillator.
  SL_WATCHDOG_MANAGER_CLOCK_SOURCE_LFXO,            ///< Low-frequency crystal oscillator.
  SL_WATCHDOG_MANAGER_CLOCK_SOURCE_ULFRCO,          ///< Ultra-low-frequency RC oscillator.
} sl_watchdog_manager_clock_source_t;

/// Context passed to the starve callback when the hardware watchdog is about
/// to expire.
typedef struct {
  sl_watchdog_handle_t faulty_handle; ///< First unfed enabled SW watchdog (lowest handle), or UINT32_MAX.
  uint32_t watchdog_uid;              ///< UID of @p faulty_handle, or 0 if unknown.
  uint32_t unfed_mask;                ///< Bitmask of all enabled-but-unfed SW watchdogs (bit N = handle N).
  uint32_t enabled_mask;              ///< Bitmask of enabled SW watchdogs at warning time.
} sl_watchdog_manager_starve_context_t;

/// Starve callback invoked from the WDOG warning interrupt before timeout reset.
typedef void (*sl_watchdog_manager_starve_callback_t)(
  const sl_watchdog_manager_starve_context_t *context);

/// First UID reserved for Wi-Fi SDK watchdogs.
#define SL_WATCHDOG_MANAGER_WIFI_SDK_UID_START  0x0100u

/// Last UID reserved for Wi-Fi SDK watchdogs.
#define SL_WATCHDOG_MANAGER_WIFI_SDK_UID_END    0x011Fu

/// UID reserved for the platform default watchdog (do not use for application watchdogs).
#define SL_WATCHDOG_MANAGER_PLATFORM_DEFAULT_UID  0xFFFFFFFFu

/**
 * @name Deprecated timeout period names
 * SiSDK 2026.6 names for @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD, deprecated as
 * of SiSDK 2026.12. These names described the timeout in CPU cycles (for
 * example, @c _256M was 256M CPU cycles, ~6.8 s at 38.4 MHz). The current
 * names give the number of WDOG clock periods before timeout (for example,
 * @c _256K is 262145 periods, ~8 s at 32.768 kHz). Each deprecated name maps
 * to the current name with the same PERSEL value, so the timeout does not
 * change. Projects generated with SiSDK 2026.6 keep building without changes.
 * @{
 */
// Each name is guarded because an old sl_watchdog_manager_config.h defines it
// with a numeric value.
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_9K
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_9.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_9K    SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_9
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_17K
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_17.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_17K   SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_17
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_33K
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_33.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_33K   SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_33
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_65K
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_65.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_65K   SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_65
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_129K
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_129.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_129K  SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_129
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_257K
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_257.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_257K  SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_257
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_513K
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_513.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_513K  SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_513
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_1M
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_1K.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_1M    SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_1K
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_2M
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_2K.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_2M    SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_2K
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_4M
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_4K.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_4M    SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_4K
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_8M
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_8K.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_8M    SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_8K
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_16M
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_16K.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_16M   SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_16K
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_32M
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_32K.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_32M   SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_32K
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_64M
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_64K.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_64M   SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_64K
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_128M
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_128K.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_128M  SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_128K
#endif
#ifndef SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_256M
/// @deprecated As of SiSDK 2026.12. Use @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_256K.
#define SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_256M  SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_256K
#endif
/** @} */

/***************************************************************************//**
 * @brief Initializes watchdog manager.
 *
 * @details
 * This function must be called before any other watchdog manager function.
 * It initializes the internal state and configures the hardware watchdog
 * peripheral but does not start it yet.
 *
 * @note When returning from this function, the hardware watchdog will not be
 *       started yet. Call sl_watchdog_manager_start() to start it.
 *
 * @note This function is typically called automatically via system
 *       initialization hooks.
 ******************************************************************************/
void sl_watchdog_manager_init(void);

/***************************************************************************//**
 * @brief Starts watchdog manager.
 *
 * @details
 * This function starts the hardware watchdog timer. After calling this
 * function, the software watchdogs must be fed regularly to prevent a system
 * reset.
 *
 * @note Calling this function will start the hardware watchdog. By default,
 *       this is called late in initialization, but can be called earlier to
 *       protect the initialization phase.
 *
 * @note This function is typically called automatically via system
 *       initialization hooks.
 ******************************************************************************/
void sl_watchdog_manager_start(void);

/***************************************************************************//**
 * @brief Creates a software watchdog.
 *
 * @details
 * Creates a new software watchdog instance and returns a handle to it.
 * The watchdog is created in the enabled state and must be fed regularly
 * to prevent a system reset.
 *
 * The watchdog_uid parameter provides a unique identifier for debugging
 * purposes. If a reset occurs due to watchdog expiration, this UID can help
 * identify which watchdog was not fed.
 *
 * @param[out] handle     Pointer to receive the handle to the created software
 *                        watchdog. Must not be NULL.
 * @param[in]  watchdog_uid Software watchdog unique identifier for debugging.
 *                        Use values 0x0120-0xFFFFFFFE for application
 *                        watchdogs. 0x0000-0x00FF are reserved for customer
 *                        use, 0x0100-0x011F are reserved for Wi-Fi SDK
 *                        watchdogs, and 0xFFFFFFFF is reserved for the
 *                        platform default watchdog.
 *
 * @return SL_STATUS_OK if successful.
 * @return SL_STATUS_NULL_POINTER if handle is NULL.
 * @return SL_STATUS_NO_MORE_RESOURCE if maximum number of watchdogs (32) has
 *         been reached.
 * @return SL_STATUS_NOT_INITIALIZED if sl_watchdog_manager_init() has not
 *         been called.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_create(sl_watchdog_handle_t *handle,
                                       uint32_t watchdog_uid);

/***************************************************************************//**
 * @brief Deletes a software watchdog.
 *
 * @details
 * Deletes a software watchdog instance and frees its handle for reuse.
 * After deletion, the handle is no longer valid and should not be used.
 *
 * @param[in] handle      Pointer to the handle of the software watchdog to
 *                        delete. Must not be NULL. The handle will be set to an
 *                        invalid value (e.g. UINT32_MAX) after deletion.
 *
 * @return SL_STATUS_OK if successful.
 * @return SL_STATUS_NULL_POINTER if handle is NULL.
 * @return SL_STATUS_INVALID_HANDLE if the handle is invalid or already deleted.
 * @return SL_STATUS_NOT_INITIALIZED if sl_watchdog_manager_init() has not
 *         been called.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_delete(sl_watchdog_handle_t *handle);

/***************************************************************************//**
 * @brief Feeds a software watchdog.
 *
 * @details
 * Marks the software watchdog as fed for the current period. When all enabled
 * software watchdogs have been fed, the hardware watchdog is automatically fed.
 *
 * This function should be called periodically from the code path being
 * monitored. The period must be shorter than the configured hardware watchdog
 * timeout.
 *
 * @param[in] handle      Pointer to the handle of the software watchdog to
 *                        feed. Must not be NULL.
 *
 * @return SL_STATUS_OK if successful.
 * @return SL_STATUS_NULL_POINTER if handle is NULL.
 * @return SL_STATUS_INVALID_HANDLE if the handle is invalid.
 * @return SL_STATUS_NOT_INITIALIZED if sl_watchdog_manager_init() has not
 *         been called.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_feed(sl_watchdog_handle_t *handle);

/***************************************************************************//**
 * @brief Disables a software watchdog.
 *
 * @details
 * Disables a software watchdog. A disabled watchdog does not need to be fed
 * to prevent a system reset. The watchdog remains allocated and can be
 * re-enabled later with sl_watchdog_manager_enable().
 *
 * This is useful for temporarily disabling monitoring of a code path, for
 * example during calibration or other long operations.
 *
 * @param[in] handle      Pointer to the handle of the software watchdog to
 *                        disable. Must not be NULL.
 *
 * @return SL_STATUS_OK if successful.
 * @return SL_STATUS_NULL_POINTER if handle is NULL.
 * @return SL_STATUS_INVALID_HANDLE if the handle is invalid.
 * @return SL_STATUS_NOT_INITIALIZED if sl_watchdog_manager_init() has not
 *         been called.
 *
 * @note A disabled software watchdog doesn't need to be fed to prevent a
 *       system reset.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_disable(sl_watchdog_handle_t *handle);

/***************************************************************************//**
 * @brief Checks if a software watchdog is enabled.
 *
 * @details
 * Queries whether a software watchdog is currently enabled or disabled.
 *
 * @param[in]  handle     Pointer to the handle of the software watchdog to
 *                        query. Must not be NULL.
 * @param[out] is_enabled Pointer to variable that will receive the state of
 *                        the software watchdog. True if enabled, false if
 *                        disabled. Must not be NULL.
 *
 * @return SL_STATUS_OK if successful.
 * @return SL_STATUS_NULL_POINTER if handle or is_enabled is NULL.
 * @return SL_STATUS_INVALID_HANDLE if the handle is invalid.
 * @return SL_STATUS_NOT_INITIALIZED if sl_watchdog_manager_init() has not
 *         been called.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_is_enabled(sl_watchdog_handle_t *handle,
                                           bool *is_enabled);

/***************************************************************************//**
 * @brief Enables a software watchdog.
 *
 * @details
 * Enables a previously disabled software watchdog. Once enabled, the watchdog
 * must be fed regularly to prevent a system reset.
 *
 * @param[in] handle      Pointer to the handle of the software watchdog to
 *                        enable. Must not be NULL.
 *
 * @return SL_STATUS_OK if successful.
 * @return SL_STATUS_NULL_POINTER if handle is NULL.
 * @return SL_STATUS_INVALID_HANDLE if the handle is invalid.
 * @return SL_STATUS_NOT_INITIALIZED if sl_watchdog_manager_init() has not
 *         been called.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_enable(sl_watchdog_handle_t *handle);

/***************************************************************************//**
 * @brief Forces a hardware watchdog feed regardless of software watchdogs.
 *
 * @details
 * Forces an immediate feed of the hardware watchdog, bypassing the normal
 * check that all enabled software watchdogs have been fed.
 *
 * This is useful during initialization when software watchdogs may not all be
 * created yet, or during long operations where normal feeding is not possible.
 *
 * @return SL_STATUS_OK if successful.
 * @return SL_STATUS_NOT_INITIALIZED if sl_watchdog_manager_init() has not
 *         been called.
 *
 * @note Force feeding the watchdog can be useful during initialization or
 *       during long operations. Use with caution as it bypasses the normal
 *       watchdog protection mechanism.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_force_feed(void);

/***************************************************************************//**
 * @brief Gets the UID of a software watchdog.
 *
 * @details
 * Returns the UID passed to sl_watchdog_manager_create() for @p handle. This
 * is intended for mapping bits of
 * @ref sl_watchdog_manager_starve_context_t::unfed_mask or
 * sl_watchdog_manager_get_unfed_mask() back to meaningful identifiers.
 *
 * @param[in]  handle       Pointer to the handle of the software watchdog to
 *                          query. Must not be NULL.
 * @param[out] watchdog_uid Pointer to variable that will receive the UID.
 *                          Must not be NULL.
 *
 * @return SL_STATUS_OK if successful.
 * @return SL_STATUS_NULL_POINTER if handle or watchdog_uid is NULL.
 * @return SL_STATUS_INVALID_HANDLE if the handle is invalid.
 * @return SL_STATUS_NOT_INITIALIZED if sl_watchdog_manager_init() has not
 *         been called.
 *
 * @note Safe to call from the starve callback (interrupt context).
 ******************************************************************************/
sl_status_t sl_watchdog_manager_get_uid(const sl_watchdog_handle_t *handle,
                                        uint32_t *watchdog_uid);

/***************************************************************************//**
 * @brief Gets the bitmask of enabled software watchdogs not yet fed.
 *
 * @details
 * Returns @c enabled_mask & ~fed_mask for the current hardware watchdog period.
 * Bit N set means handle N is enabled and has not been fed since the hardware
 * watchdog was last fed.
 *
 * When every enabled watchdog has been fed, the fed mask is cleared to start
 * the next period, so this function then reports every enabled watchdog as
 * unfed again. A value of 0 means no software watchdog is enabled.
 *
 * @param[out] unfed_mask Pointer to variable that will receive the mask.
 *                        Must not be NULL.
 *
 * @return SL_STATUS_OK if successful.
 * @return SL_STATUS_NULL_POINTER if unfed_mask is NULL.
 * @return SL_STATUS_NOT_INITIALIZED if sl_watchdog_manager_init() has not
 *         been called.
 *
 * @note Safe to call from the starve callback (interrupt context).
 ******************************************************************************/
sl_status_t sl_watchdog_manager_get_unfed_mask(uint32_t *unfed_mask);

/***************************************************************************//**
 * @brief Gets the hardware watchdog timeout period index.
 *
 * @param[out] period Current hardware PERSEL index (0-15). Must not be NULL.
 *                    This is not a duration in milliseconds; the real timeout
 *                    depends on the selected clock source and its frequency.
 *
 * @return SL_STATUS_OK on success.
 * @return SL_STATUS_NULL_POINTER if @p period is NULL.
 * @return SL_STATUS_NOT_INITIALIZED if the hardware watchdog is not initialized.
 *
 * @note Use the @c SL_WATCHDOG_MANAGER_TIMEOUT_PERIOD_* macros from
 *       @c sl_watchdog_manager_config.h for readable PERSEL values.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_get_timeout_period(uint8_t *period);

/***************************************************************************//**
 * @brief Sets the hardware watchdog timeout period index.
 *
 * @details Safely reconfigures the hardware watchdog:
 *          disable → apply PERSEL → feed → restore previous running state.
 *          When @ref SL_WATCHDOG_MANAGER_LOCK is enabled, returns
 *          @ref SL_STATUS_PERMISSION without changing hardware. On failure,
 *          attempts to restore the previous configuration and running state.
 *
 * @param[in] period Hardware PERSEL index to apply (0-15). This is not a
 *                   duration in milliseconds; the real timeout depends on the
 *                   selected clock source and its frequency.
 *
 * @return SL_STATUS_OK on success.
 * @return SL_STATUS_INVALID_PARAMETER if @p period is greater than 15.
 * @return SL_STATUS_NOT_INITIALIZED if the watchdog manager is not initialized.
 * @return SL_STATUS_PERMISSION if @ref SL_WATCHDOG_MANAGER_LOCK is enabled.
 * @return Error code returned by the hardware watchdog implementation.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_set_timeout_period(uint8_t period);

/***************************************************************************//**
 * @brief Gets the hardware watchdog CMU clock source.
 *
 * @param[out] clock_source Current clock source selection. Must not be NULL.
 *
 * @return SL_STATUS_OK on success.
 * @return SL_STATUS_NULL_POINTER if @p clock_source is NULL.
 * @return SL_STATUS_NOT_INITIALIZED if the hardware watchdog is not initialized.
 * @return SL_STATUS_NOT_SUPPORTED if the device has no WDOG CLKSEL register.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_get_clock_source(
  sl_watchdog_manager_clock_source_t *clock_source);

/***************************************************************************//**
 * @brief Sets the hardware watchdog CMU clock source.
 *
 * @details Safely reconfigures the hardware watchdog:
 *          disable → apply clock source → feed → restore previous running state.
 *          When @ref SL_WATCHDOG_MANAGER_LOCK is enabled, returns
 *          @ref SL_STATUS_PERMISSION without changing hardware. On failure,
 *          attempts to restore the previous configuration and running state.
 *          Changing the clock source changes the real timeout duration for the
 *          same PERSEL index. LFXO is supported only when
 *          SL_CLOCK_MANAGER_LFXO_EN is enabled in the project Clock Manager
 *          configuration.
 *
 * @param[in] clock_source Clock source to select.
 *
 * @return SL_STATUS_OK on success.
 * @return SL_STATUS_INVALID_PARAMETER if @p clock_source is invalid.
 * @return SL_STATUS_NOT_INITIALIZED if the watchdog manager is not initialized.
 * @return SL_STATUS_PERMISSION if @ref SL_WATCHDOG_MANAGER_LOCK is enabled.
 * @return SL_STATUS_NOT_SUPPORTED if the device has no CLKSEL register or the
 *         clock source is not supported (for example LFXO when disabled).
 * @return Error code returned by the hardware watchdog implementation.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_set_clock_source(
  sl_watchdog_manager_clock_source_t clock_source);

/***************************************************************************//**
 * @brief Retrieves the software watchdog that caused a reset.
 *
 * @details
 * After a reset caused by watchdog expiration, this function can be called to
 * retrieve the handle of the first software watchdog that was not fed.
 *
 * This function uses no_init variables to preserve state across resets. It
 * must be called before sl_watchdog_manager_init() to retrieve the information
 * from the previous reset.
 *
 * The function works by comparing the faulty handle from the previous reset
 * with newly created watchdogs. When a match is found during
 * sl_watchdog_manager_create(), a debug message is logged with the watchdog
 * UID. Use sl_watchdog_manager_retrieve_faulty_uid() to read the UID directly
 * without relying on handle recreation.
 *
 * @param[out] handle     Pointer to variable that will receive the handle of
 *                        the first faulty watchdog. Must not be NULL.
 *
 * @return SL_STATUS_OK if successful and a faulty watchdog was found.
 * @return SL_STATUS_NULL_POINTER if handle is NULL.
 * @return SL_STATUS_NOT_AVAILABLE if the reset was not caused by a watchdog.
 * @return SL_STATUS_INVALID_STATE if this function is called after
 *         sl_watchdog_manager_init().
 *
 * @note This function MUST be called before sl_watchdog_manager_init() to
 *       retrieve information from the previous reset.
 *
 * @note This function reads but does not clear the EMU reset-cause register.
 *       The application (or another service) is responsible for calling
 *       sl_hal_emu_clear_reset_cause() when the reset cause has been consumed.
 *
 * @note Due to dynamic handle allocation, false positives may occur if handles
 *       are reused across resets. This is acceptable for debugging purposes.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_retrieve_faulty(sl_watchdog_handle_t *handle);

/***************************************************************************//**
 * @brief Retrieve the UID of the watchdog that caused a reset.
 *
 * @details
 * After a reset caused by watchdog expiration, this function can be called to
 * retrieve the UID of the first software watchdog that was not fed.
 *
 * This function uses the same no_init state as
 * sl_watchdog_manager_retrieve_faulty() and must be called before
 * sl_watchdog_manager_init().
 *
 * @param[out] watchdog_uid Pointer to variable that will receive the UID of
 *                          the first faulty watchdog. Must not be NULL.
 *
 * @return SL_STATUS_OK if successful and a faulty watchdog was found.
 * @return SL_STATUS_NULL_POINTER if watchdog_uid is NULL.
 * @return SL_STATUS_NOT_AVAILABLE if the reset was not caused by a watchdog.
 * @return SL_STATUS_INVALID_STATE if this function is called after
 *         sl_watchdog_manager_init().
 *
 * @note This function MUST be called before sl_watchdog_manager_init() to
 *       retrieve information from the previous reset.
 *
 * @note This function reads but does not clear the EMU reset-cause register.
 *       The application (or another service) is responsible for calling
 *       sl_hal_emu_clear_reset_cause() when the reset cause has been consumed.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_retrieve_faulty_uid(uint32_t *watchdog_uid);

/***************************************************************************//**
 * @brief Retrieve the bitmask of all unfed watchdogs recorded before a reset.
 *
 * @details
 * After a reset caused by watchdog expiration, this function returns the last
 * recorded @c enabled_mask & ~fed_mask snapshot (bit N = handle N). Unlike
 * sl_watchdog_manager_retrieve_faulty(), which only reports the lowest unfed
 * handle, this exposes every software watchdog that was starving.
 *
 * This function uses the same no_init state as
 * sl_watchdog_manager_retrieve_faulty() and must be called before
 * sl_watchdog_manager_init().
 *
 * @param[out] unfed_mask Pointer to variable that will receive the mask.
 *                        Must not be NULL.
 *
 * @return SL_STATUS_OK if successful and a faulty watchdog was found.
 * @return SL_STATUS_NULL_POINTER if unfed_mask is NULL.
 * @return SL_STATUS_NOT_AVAILABLE if the reset was not caused by a watchdog.
 * @return SL_STATUS_INVALID_STATE if this function is called after
 *         sl_watchdog_manager_init().
 *
 * @note This function MUST be called before sl_watchdog_manager_init() to
 *       retrieve information from the previous reset.
 *
 * @note This function reads but does not clear the EMU reset-cause register.
 *       The application (or another service) is responsible for calling
 *       sl_hal_emu_clear_reset_cause() when the reset cause has been consumed.
 *
 * @note Handles are allocated dynamically; the mask is only meaningful if
 *       watchdogs are recreated in the same order after reset.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_retrieve_faulty_mask(uint32_t *unfed_mask);

/***************************************************************************//**
 * @brief Registers a callback for hardware watchdog starvation.
 *
 * @details
 * When @ref SL_WATCHDOG_MANAGER_WARNING_TIME is not
 * @c SL_WATCHDOG_MANAGER_WARNING_DISABLE and a callback is registered, the
 * service enables the WDOG warning interrupt. The callback is invoked from the
 * WDOG IRQ when the warning period elapses (before the hardware timeout reset).
 *
 * Use @ref SL_WATCHDOG_MANAGER_RESET_DISABLE together with this callback when
 * the application must react without a hard reset (for example log state,
 * notify upper layers, or feed selectively).
 *
 * @param[in] callback Starve callback, or NULL to unregister.
 *
 * @return SL_STATUS_OK if successful.
 * @return SL_STATUS_NOT_SUPPORTED if the device has no WDOG warning interrupt.
 *
 * @note The callback runs in interrupt context. Keep it minimal; do not block.
 * @note Register before @ref sl_watchdog_manager_start(), or call again after
 *       start to enable the warning interrupt immediately.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_set_starve_callback(
  sl_watchdog_manager_starve_callback_t callback);

#if defined(SL_CATALOG_FREERTOS_KERNEL_PRESENT) || defined(SL_CATALOG_MICRIUMOS_KERNEL_PRESENT)
/***************************************************************************//**
 * @brief Optional application hook invoked after the platform idle feed.
 *
 * @details
 * - **FreeRTOS:** When @c configUSE_IDLE_HOOK is @c 1, @c vApplicationIdleHook()
 *   feeds the platform default watchdog, then calls this user idle hook function.
 * - **Micrium OS:** @c OSIdleEnterHook() feeds the platform default watchdog,
 *   then calls this user idle hook function.
 *
 * To add application-specific idle work, provide a strong implementation of
 * @c sl_watchdog_manager_user_idle_hook() in application code; the
 * linker will replace this weak default implementation with a strong one.

 * @note Do not block. Do not call APIs that might block. Same constraints as
 *       the RTOS idle hook that invokes this callback.
 ******************************************************************************/
void sl_watchdog_manager_user_idle_hook(void);
#endif

/***************************************************************************//**
 * @brief Enable reset on timeout.
 *
 * @details
 * Enables the reset on timeout feature of the hardware watchdog. This function
 * will disable the watchdog, enable the reset on timeout, and then re-enable
 * the watchdog.
 *
 * @return SL_STATUS_OK if successful.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_enable_reset(void);

/***************************************************************************//**
 * @brief Disable reset on timeout.
 *
 * @details
 * Disables the reset on timeout feature of the hardware watchdog. This function
 * will disable the watchdog, disable the reset on timeout, and then re-enable
 * the watchdog.
 *
 * @return SL_STATUS_OK if successful.
 ******************************************************************************/
sl_status_t sl_watchdog_manager_disable_reset(void);

/** @} (end addtogroup watchdog_manager) */

#ifdef __cplusplus
}
#endif

#endif /* SL_WATCHDOG_MANAGER_H */
