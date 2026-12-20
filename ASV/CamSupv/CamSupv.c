#include "CamSupv.h"
#include "Rte.h"
#include <stdio.h>

Neo_StatusType CamSupv_SelectProfile(const char *name)
{
    const Neo_ProfileType *profile = Neo_ProfileFind(name);
    if (profile == NULL_PTR || profile->id == NEO_PROFILE_PHOTO) return NEO_E_PARAM;
    /* The pipeline atomically admits one operation; no duplicate app state machine. */
    return Rte_CameraRequestProfile(profile->id);
}

Neo_StatusType CamSupv_Photo(Neo_FrameType *frame)
{
    if (frame == NULL_PTR) return NEO_E_PARAM;
    return Rte_CameraPhoto(frame);
}

Neo_StatusType CamSupv_ProfileJson(char *text, uint32 capacity, uint32 *length)
{
    if (text == NULL_PTR || capacity == 0 || length == NULL_PTR) return NEO_E_PARAM;
    Neo_PipelineStatsType stats;
    Neo_StatusType result = Rte_CameraStats(&stats);
    if (result != NEO_OK) return result;
    const Neo_ProfileType *active = Neo_ProfileGet(stats.active_profile);
    const Neo_ProfileType *requested = Neo_ProfileGet(stats.requested_profile);
    static const char *states[] = {"stopped", "running", "switching", "photo", "error", "stopping"};
    const char *state = (unsigned)stats.state < sizeof(states)/sizeof(states[0]) ? states[stats.state] : "error";
    int used = snprintf(text, capacity,
        "{\"active\":\"%s\",\"requested\":\"%s\",\"state\":\"%s\",\"epoch\":%lu,"
        "\"last_error\":%u,\"restore_error\":%u,\"profiles\":[",
        active ? active->name : "unknown", requested ? requested->name : "unknown", state,
        (unsigned long)stats.epoch, (unsigned)stats.last_error, (unsigned)stats.restore_error);
    if (used < 0 || (uint32)used >= capacity) return NEO_E_TOO_LARGE;
    for (unsigned i = 0; i < NEO_PROFILE_COUNT; ++i) {
        const Neo_ProfileType *profile = Neo_ProfileGet((Neo_ProfileIdType)i);
        int added = snprintf(text + used, capacity - (uint32)used,
            "%s{\"id\":\"%s\",\"width\":%u,\"height\":%u,\"jpeg_quality\":%u,"
            "\"target_fps\":%u,\"performance_validated\":%s,\"photo_only\":%s}",
            i ? "," : "", profile->name, profile->width, profile->height,
            profile->jpeg_quality, profile->target_fps,
            profile->performance_validated ? "true" : "false",
            profile->id == NEO_PROFILE_PHOTO ? "true" : "false");
        if (added < 0 || (uint32)added >= capacity - (uint32)used) return NEO_E_TOO_LARGE;
        used += added;
    }
    int added = snprintf(text + used, capacity - (uint32)used, "]}");
    if (added < 0 || (uint32)added >= capacity - (uint32)used) return NEO_E_TOO_LARGE;
    *length = (uint32)(used + added);
    return NEO_OK;
}

/** @brief   TRACE[NEOCAM-SWS-CamApp-005], TRACE[SRS_NeoCam_00003]
 *  @details Measures a text without reading far past the longest length accepted.
 *  @param[in] text  Null-terminated text.
 *  @param[in] limit Longest length accepted.
 *  @return  Length of the text, or limit + 1 when it is longer than limit.
 */
static uint32 text_length(const char *text, uint32 limit)
{
    uint32 length = 0U;
    while (length <= limit && text[length] != '\0') ++length;
    return length;
}

/** @brief   TRACE[NEOCAM-SWS-CamApp-005], TRACE[SRS_NeoCam_00003], TRACE[SRS_NeoCam_00010]
 *  @details Implements the contract documented in CamSupv.h.
 */
Neo_StatusType CamSupv_JoinNetwork(const char *ssid, const char *password)
{
    if (ssid == NULL_PTR || password == NULL_PTR) return NEO_E_PARAM;
    /* Refuse what no WPA2 or WPA3 personal network can use before anything is stored. */
    uint32 ssid_length = text_length(ssid, NEO_NETWORK_SSID_MAX_LENGTH);
    uint32 password_length = text_length(password, NEO_NETWORK_PASSWORD_MAX_LENGTH);
    if (ssid_length == 0U || ssid_length > NEO_NETWORK_SSID_MAX_LENGTH ||
        password_length < 8U || password_length > NEO_NETWORK_PASSWORD_MAX_LENGTH) return NEO_E_PARAM;
    return Rte_NetworkJoin(ssid, password);
}

/** @brief   TRACE[NEOCAM-SWS-CamApp-005], TRACE[SRS_NeoCam_00006]
 *  @details Implements the contract documented in CamSupv.h.
 */
Neo_StatusType CamSupv_ForgetNetwork(void)
{
    return Rte_NetworkForget();
}

/** @brief   TRACE[NEOCAM-SWS-CamApp-005], TRACE[SRS_NeoCam_00005], TRACE[SRS_NeoCam_00007]
 *  @details Implements the contract documented in CamSupv.h.
 */
Neo_StatusType CamSupv_NetworkJson(char *text, uint32 capacity, uint32 *length)
{
    if (text == NULL_PTR || capacity == 0 || length == NULL_PTR) return NEO_E_PARAM;
    Neo_NetworkStatusType status;
    Neo_StatusType result = Rte_NetworkStatus(&status);
    if (result != NEO_OK) return result;
    static const char *states[] = {"not_configured", "connecting", "connected"};
    static const char *failures[] = {"none", "not_found", "auth", "other"};
    /* A network name is free text chosen by its owner: escape it for JSON. UTF-8 passes. */
    char name[NEO_NETWORK_SSID_MAX_LENGTH * 6U + 1U];
    uint32 used = 0U;
    for (uint32 index = 0U; index < NEO_NETWORK_SSID_MAX_LENGTH && status.ssid[index] != '\0'; ++index) {
        unsigned char value = (unsigned char)status.ssid[index];
        if (value == '"' || value == '\\') {
            name[used++] = '\\';
            name[used++] = (char)value;
        } else if (value < 0x20U || value == 0x7FU) {
            used += (uint32)snprintf(name + used, 7U, "\\u%04x", (unsigned)value);
        } else {
            name[used++] = (char)value;
        }
    }
    name[used] = '\0';
    char address[16] = "";
    if (status.state == NEO_NETWORK_CONNECTED) {
        (void)snprintf(address, sizeof(address), "%u.%u.%u.%u", (unsigned)status.address[0],
                       (unsigned)status.address[1], (unsigned)status.address[2], (unsigned)status.address[3]);
    }
    int size = snprintf(text, capacity,
        "{\"state\":\"%s\",\"ssid\":\"%s\",\"address\":\"%s\",\"failure\":\"%s\"}",
        (unsigned)status.state < sizeof(states) / sizeof(states[0]) ? states[status.state] : "not_configured",
        name, address,
        (unsigned)status.failure < sizeof(failures) / sizeof(failures[0]) ? failures[status.failure] : "other");
    if (size < 0 || (uint32)size >= capacity) return NEO_E_TOO_LARGE;
    *length = (uint32)size;
    return NEO_OK;
}
