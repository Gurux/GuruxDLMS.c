/*
 * --------------------------------------------------------------------------
 * Gurux Ltd
 *
 * Copyright (c) Gurux Ltd.
 *
 * This file is part of Gurux Device Framework.
 *
 * Commit: $Format:%H$
 * Date:   $Format:%cI$
 *
 * This software is available under either of the following licenses:
 *
 * 1. GNU General Public License, version 2 only (GPL-2.0-only).
 *    See the LICENSE file included with this distribution.
 *
 * 2. A commercial license granted by Gurux Ltd under a separate written
 *    agreement. Use under this option requires a valid commercial license
 *    and is governed by the terms of that agreement.
 *
 * If you have not obtained a commercial license from Gurux Ltd,
 * use of this software is governed by GPL-2.0-only.
 *
 * Commercial licensing: https://www.gurux.fi/
 *
 * SPDX-License-Identifier: GPL-2.0-only OR LicenseRef-Gurux-Commercial
 * --------------------------------------------------------------------------
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/communication.h"
#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#endif

#define BAD_CERT DLMS_ERROR_CODE_INVALID_PARAMETER

typedef struct {
    gxByteBuffer der, serial, issuer;
} Certificate;

static int action(connection* con, gxSecuritySetup* setup, int index, gxByteBuffer* value, gxByteBuffer* result)
{
    message messages;
    gxReplyData reply;
    int ret;
    mes_init(&messages);
    reply_init(&reply);
    ret = cl_method2(&con->settings, &setup->base, (unsigned char)index, value->data, value->size, &messages);
    if (!ret) ret = com_readDataBlock(con, &messages, &reply);
    if (!ret && result)
    {
        // Method responses retain their A-XDR encoding in reply.data.
        ret = cosem_getOctetString(&reply.data, result);
        if (!ret && !result->size) ret = BAD_CERT;
    }
    mes_clear(&messages);
    reply_clear(&reply);
    if (ret) fprintf(stderr, "Security Setup method %d failed (%d).\n", index, ret);
    return ret;
}

static int readField(FILE* file, gxByteBuffer* field)
{
    unsigned char length[2];
    unsigned int n;
    if (fread(length, 1, 2, file) != 2) return BAD_CERT;
    n = length[0] + 256u * length[1];
    if (!n || n > 8192 || bb_capacity(field, n) || fread(field->data, 1, n, file) != n) return BAD_CERT;
    field->size = n;
    return 0;
}

// Only the public titles, CSRs and signed certificates cross the helper boundary.
static int signRequests(gxSecuritySetup* setup, gxByteBuffer csr[2], Certificate certs[4])
{
    int i, ret = BAD_CERT;
    FILE* file;
#ifdef _WIN32
    char temp[MAX_PATH], path[MAX_PATH], script[MAX_PATH + 40], arg[MAX_PATH + 4];
    char* slash;
    DWORD size = GetModuleFileNameA(NULL, temp, MAX_PATH);
    if (!size || size >= MAX_PATH || !(slash = strrchr(temp, '\\'))) return BAD_CERT;
    *slash = 0;
    snprintf(script, sizeof(script), "\"%s\\GuruxCertificates.ps1\"", temp);
    size = GetTempPathA(MAX_PATH, temp);
    if (!size || size >= MAX_PATH || !GetTempFileNameA(temp, "gxc", 0, path)) return BAD_CERT;
    snprintf(arg, sizeof(arg), "\"%s\"", path);
    file = fopen(path, "wb");
#else
    char path[] = "/tmp/gxcsr-XXXXXX", script[4096];
    int status, fd;
    pid_t pid;
    ssize_t n = readlink("/proc/self/exe", script, sizeof(script) - 32);
    if (n <= 0 || n >= (ssize_t)sizeof(script) - 32) return BAD_CERT;
    script[n] = 0;
    strcpy(strrchr(script, '/') + 1, "GuruxCertificates.ps1");
    fd = mkstemp(path);
    if (fd < 0) return BAD_CERT;
    file = fdopen(fd, "wb");
    if (!file) close(fd);
#endif
    if (!file || fwrite(setup->clientSystemTitle.data, 1, 8, file) != 8 ||
        fwrite(setup->serverSystemTitle.data, 1, 8, file) != 8) goto done;
    for (i = 0; i != 2; ++i)
    {
        unsigned int len = csr[i].size;
        if (len > 65535 || fputc(len & 255, file) == EOF || fputc(len >> 8, file) == EOF ||
            fwrite(csr[i].data, 1, len, file) != len) goto done;
    }
    i = fclose(file);
    file = NULL;
    if (i) goto done;
#ifdef _WIN32
    if (_spawnlp(_P_WAIT, "pwsh.exe", "pwsh.exe", "-NoProfile", "-NonInteractive", "-File", script, arg, NULL) != 0)
        goto done;
#else
    pid = fork();
    if (pid == 0)
    {
        execlp("pwsh", "pwsh", "-NoProfile", "-NonInteractive", "-File", script, path, (char*)NULL);
        _exit(127);
    }
    if (pid < 0 || waitpid(pid, &status, 0) < 0 || !WIFEXITED(status) || WEXITSTATUS(status)) goto done;
#endif
    file = fopen(path, "rb");
    if (!file) goto done;
    for (i = 0; i != 4; ++i)
        if (readField(file, &certs[i].der) || readField(file, &certs[i].serial) ||
            readField(file, &certs[i].issuer)) goto done;
    ret = 0;
done:
    if (file) fclose(file);
    remove(path);
    return ret;
}

static int octets(gxByteBuffer* value, gxByteBuffer* bytes)
{
    return bb_setUInt8(value, DLMS_DATA_TYPE_OCTET_STRING) ||
        hlp_setObjectCount(bytes->size, value) || bb_set(value, bytes->data, bytes->size);
}

static int transfer(connection* con, gxSecuritySetup* setup, Certificate* cert, int index, int mode)
{
    gxByteBuffer value, exported;
    unsigned char id[] = {2, 2, 22, 0, 2, 3, 22, 0, 22, 0};
    int ret;
    bb_init(&value);
    bb_init(&exported);
    if (mode == 0)
    {
        ret = octets(&value, &cert->der);
        if (!ret) ret = action(con, setup, 6, &value, NULL);
    }
    else
    {
        if (mode == 1) // entity, type, system title
        {
            id[7] = index < 2;
            id[9] = index % 2;
            ret = bb_set(&value, id, sizeof(id)) ||
                octets(&value, index < 2 ? &setup->clientSystemTitle : &setup->serverSystemTitle);
        }
        else // DER serial number and issuer
        {
            id[3] = 1;
            id[5] = 2;
            ret = bb_set(&value, id, 6) || octets(&value, &cert->serial) || octets(&value, &cert->issuer);
        }
        if (!ret) ret = action(con, setup, 7, &value, &exported);
        if (!ret && (exported.size != cert->der.size || memcmp(exported.data, cert->der.data, exported.size))) ret = BAD_CERT;
    }
    bb_clear(&value);
    bb_clear(&exported);
    return ret;
}

int com_generateCertificates(connection* con, const char* name)
{
    unsigned char ln[6], type[] = { DLMS_DATA_TYPE_ENUM, 0 };
    gxSecuritySetup setup;
    gxByteBuffer csr[2] = {0}, parameter;
    Certificate certs[4] = {0};
    int i, mode, ret;
    if (con->settings.authentication < DLMS_AUTHENTICATION_LOW || hlp_setLogicalName(ln, name)) return BAD_CERT;
    if ((ret = INIT_OBJECT(setup, DLMS_OBJECT_TYPE_SECURITY_SETUP, ln)) != 0) return ret;
    setup.base.version = 1;
    bb_attach(&parameter, type, 2, 2);
    for (i = 3; !ret && i <= 5; ++i) ret = com_read(con, BASE(setup), (unsigned char)i);
    if (!ret && (setup.securitySuite != 1 || setup.clientSystemTitle.size != 8 ||
        setup.serverSystemTitle.size != 8)) ret = BAD_CERT;
    for (i = 0; !ret && i < 2; ++i)
    {
        type[1] = (unsigned char)i;
        ret = action(con, &setup, 4, &parameter, NULL);
    }
    for (i = 0; !ret && i < 2; ++i)
    {
        type[1] = (unsigned char)i;
        ret = action(con, &setup, 5, &parameter, &csr[i]);
    }
    if (!ret) ret = signRequests(&setup, csr, certs);
    for (mode = 0; !ret && mode < 3; ++mode)
        for (i = 0; !ret && i < 4; ++i) ret = transfer(con, &setup, &certs[i], i, mode);
    for (i = 0; i < 2; ++i) bb_clear(&csr[i]);
    for (i = 0; i < 4; ++i)
    {
        bb_clear(&certs[i].der);
        bb_clear(&certs[i].issuer);
        bb_clear(&certs[i].serial);
    }
    obj_clear(BASE(setup));
    if (!ret) puts("Four certificates imported and verified.");
    return ret;
}
