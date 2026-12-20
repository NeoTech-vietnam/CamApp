#ifndef CAMSUPV_H
#define CAMSUPV_H
#include "Neo_CameraTypes.h"
Neo_StatusType CamSupv_SelectProfile(const char *name);
Neo_StatusType CamSupv_Photo(Neo_FrameType *frame);
Neo_StatusType CamSupv_ProfileJson(char *text, uint32 capacity, uint32 *length);

/** @brief   TRACE[NEOCAM-SWS-CamApp-005], TRACE[SRS_NeoCam_00003], TRACE[SRS_NeoCam_00010]
 *  @details Checks a request to join an external network and forwards it to the Wi-Fi
 *           stack. The camera joins the network next to its own access point, so a phone
 *           on that network sees the camera and keeps its Internet access.
 *  @param[in] ssid     Null-terminated network name, 1 to 32 bytes.
 *  @param[in] password Null-terminated passphrase, 8 to 63 characters; only valid during
 *             the call.
 *  @return  NEO_OK when the network was stored and joining started; NEO_E_PARAM for a
 *           null pointer or a name or passphrase no WPA2 or WPA3 personal network can
 *           use; otherwise the status of the Wi-Fi stack.
 */
Neo_StatusType CamSupv_JoinNetwork(const char *ssid, const char *password);

/** @brief   TRACE[NEOCAM-SWS-CamApp-005], TRACE[SRS_NeoCam_00006]
 *  @details Makes the camera forget the external network and leave it.
 *  @return  NEO_OK, also when no network was stored; otherwise the status of the Wi-Fi stack.
 */
Neo_StatusType CamSupv_ForgetNetwork(void);

/** @brief   TRACE[NEOCAM-SWS-CamApp-005], TRACE[SRS_NeoCam_00005], TRACE[SRS_NeoCam_00007]
 *  @details Reports the external network link as JSON:
 *           {"state":"...","ssid":"...","address":"...","failure":"..."}. The network name
 *           is escaped; the address is empty unless connected. Never the passphrase.
 *  @param[out] text     Buffer for the JSON text.
 *  @param[in]  capacity Size of the buffer in bytes.
 *  @param[out] length   Number of bytes written, without the terminator.
 *  @return  NEO_OK; NEO_E_PARAM for a null pointer or an empty buffer; NEO_E_TOO_LARGE
 *           when the text does not fit; otherwise the status of the Wi-Fi stack.
 */
Neo_StatusType CamSupv_NetworkJson(char *text, uint32 capacity, uint32 *length);
#endif
