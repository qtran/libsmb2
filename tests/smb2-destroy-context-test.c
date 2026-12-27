/* -*-  mode:c; tab-width:8; c-basic-offset:8; indent-tabs-mode:nil;  -*- */
/*
 * Destroying a context calls the callback of every pending request with
 * SMB2_STATUS_SHUTDOWN and without a reply. The callbacks of fstat and of
 * change notify must report that as one error and not read the reply.
 * Needs no server: the requests stay queued.
 */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "smb2.h"
#include "libsmb2.h"
#include "libsmb2-raw.h"

struct result {
        int calls;
        int status;
        void *data;
};

static void
count_cb(struct smb2_context *smb2, int status, void *command_data,
         void *cb_data)
{
        struct result *result = cb_data;

        result->calls++;
        result->status = status;
        result->data = command_data;
}

static int
check(const char *name, const struct result *result)
{
        if (result->calls == 1 && result->status < 0 && result->data == NULL) {
                printf("%s: ok\n", name);
                return 0;
        }
        printf("%s: FAILED, %d calls, status %d\n", name, result->calls,
               result->status);
        return 1;
}

int
main(int argc, char *argv[])
{
        struct result fstat_result = {0, 0, NULL};
        struct result notify_result = {0, 0, NULL};
        struct smb2_context *smb2;
        struct smb2_stat_64 st;
        smb2_file_id id;
        int failed = 0;

        memset(id, 1, sizeof(id));

        smb2 = smb2_init_context();
        if (smb2 == NULL ||
            smb2_fstat_async(smb2, smb2_fh_from_file_id(smb2, &id), &st,
                             count_cb, &fstat_result) != 0) {
                printf("failed to queue fstat\n");
                return 10;
        }
        smb2_destroy_context(smb2);
        failed += check("fstat", &fstat_result);

        smb2 = smb2_init_context();
        if (smb2 == NULL ||
            smb2_notify_change_filehandle_async(smb2,
                             smb2_fh_from_file_id(smb2, &id), 0,
                             SMB2_CHANGE_NOTIFY_FILE_NOTIFY_CHANGE_FILE_NAME,
                             0, count_cb, &notify_result) != 0) {
                printf("failed to queue change notify\n");
                return 10;
        }
        smb2_destroy_context(smb2);
        failed += check("change notify", &notify_result);

        return failed ? 1 : 0;
}
