/* Cetus application: Qt-style event loop, timers and clipboard. */
#ifndef CETUS_APPLICATION_H_INCLUDED
#define CETUS_APPLICATION_H_INCLUDED

#include "cetus/cetus.h"
#include "cetus/object.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CtApplicationImpl* CtApplication;
typedef CtObject CtTimer; /* a timer is a CtObject emitting CT_SIGNAL_TIMEOUT */

typedef void (*CtFrameCallback)(void* user);

CT_API CtApplication ct_app_create(int argc, char** argv, const char* name);
CT_API void          ct_app_destroy(CtApplication app);
CT_API CtApplication ct_app_instance(void);
CT_API const char*   ct_app_name(CtApplication app);
CT_API int           ct_app_argc(CtApplication app);
CT_API const char*   ct_app_arg(CtApplication app, int index);

CT_API void ct_app_add_window(CtApplication app, CtWindow window);
CT_API void ct_app_remove_window(CtApplication app, CtWindow window);
CT_API void ct_app_set_frame_callback(CtApplication app, CtFrameCallback callback, void* user);

CT_API void ct_app_process_events(CtApplication app);
CT_API int  ct_app_exec(CtApplication app);
CT_API void ct_app_quit(CtApplication app);
CT_API int  ct_app_is_running(CtApplication app);

CT_API CtTimer ct_timer_create(CtApplication app, uint32_t intervalMs);
CT_API void    ct_timer_destroy(CtTimer timer);
CT_API void    ct_timer_start(CtTimer timer);
CT_API void    ct_timer_stop(CtTimer timer);
CT_API int     ct_timer_is_active(CtTimer timer);
CT_API int     ct_timer_connect(CtTimer timer, CtSlot slot, void* user);

CT_API void        ct_app_set_clipboard(CtApplication app, const char* text);
CT_API const char* ct_app_clipboard(CtApplication app);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_APPLICATION_H_INCLUDED */
