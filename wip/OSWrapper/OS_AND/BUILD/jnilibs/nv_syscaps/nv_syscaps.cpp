// OSWrapper/OS_AND/BUILD/jnilibs/nv_syscaps/nv_syscaps.cpp: part of the Code/Android/OSWrapperInt.cpp unity build (see its first comment).
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <android/log.h>
#include <stdlib.h>
#include <unistd.h>
#include <zlib.h>
#include <stdio.h>
#include <string.h>
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_syscaps/nv_syscaps.h"

typedef khronos_uint64_t EGLuint64NV;
typedef EGLuint64NV (*PFNEGLGETSYSTEMTIMEFREQUENCYNVPROC)();
typedef EGLuint64NV (*PFNEGLGETSYSTEMTIMENVPROC)();

char separators[6] = {' ', '\t', '\n', '\r', ',', '\0'};

bool charIsSeparator(char c)
{
    for (int i = 0; i < (int)sizeof(separators); i++)
        if (c == separators[i])
            return true;
    return false;
}

static char foundToken[128];

const char *findDataNextToken(const char *data)
{
    while (charIsSeparator(*data))
        data++;
    int len = 0;
    while (!charIsSeparator(data[len]))
        len++;
    strncpy(foundToken, data, len);
    foundToken[len] = '\0';
    return foundToken;
}

// The line table puts the outer loop test at 115, the first-character compare at 118, the inner loop's "*c" test at
// 121, "*f == *c" at 123 (its *f is loaded first), the shared increment at 126 (the second of the two increments, at
// depth 5: inside the if) and a test of str[0] at 134 (column 8: an "if (" at depth 3) that the original still makes
// after a mismatch. A check of "*c" alone there folds away (clang knows *c != 0 after a mismatch), so the line-134
// test reads str itself; the "!*c" return before it leaves no code of its own (threaded into the loop's exits).
const char *findDataMatch(const char *data, const char *str)
{
    const char *d, *c, *f;
    d = data;
    while (*d)
    {
        if (*d == *str)
        {
            c = str;
            f = d;
            while (*c)
            {
                if (*f == *c)
                {
                    f++;
                    c++;
                }
                else
                    break;
            }
            if (!*c)
                return d;

            if (!*str)
                return d;
            d = f;
        }
        d++;
    }
    return NULL;
}

const char *findDataString(const char *data, const char *str, int maxlen)
{
    const char *start = data;
    const char *outstr = NULL;
    int dlen = 0;
    int slen = strlen(str);
    char nc;

    // returns the last match found when the next one would pass maxlen (the original's behaviour)
    while (dlen + slen <= maxlen)
    {
        outstr = strstr(start, str);
        if (!outstr)
            break;
        if (outstr == data || charIsSeparator(outstr[-1]))
        {
            nc = outstr[slen];
            if (charIsSeparator(nc))
                return outstr;
        }
        start = outstr + slen;
        dlen = start - data;
    }
    return outstr;
}

static char findStringTempData[4096];

const char *findDataStringEOL(const char *data, const char *str)
{
    int len = 0;
    while (data[len] != '\0' && data[len] != '\n' && data[len] != '\r')
        len++;
    strncpy(findStringTempData, data, len);
    findStringTempData[len] = '\0';
    return findDataString(findStringTempData, str, len);
}

int readDataFile(const char *fname, char *outbuf, size_t buflen)
{
    if (!fname || !outbuf || !buflen)
        return -1;
    FILE *f = fopen(fname, "r");
    if (!f)
        return -1;
    int count = fread(outbuf, 1, buflen, f);
    fclose(f);
    outbuf[buflen - 1] = '\0';
    return count;
}

static void logExtensionsStrings(const char *exts)
{
    if (!exts)
        return;
    char buffer[4096];
    const char *tok = exts;
    int len = 0;
    while (tok[len])
    {
        if (charIsSeparator(tok[len++]))
        {
            const char *start = tok;
            tok += len;
            if (len > 0)
            {
                strncpy(buffer, start, len);
                buffer[len] = '\0';
                __android_log_print(ANDROID_LOG_VERBOSE, "nv_syscaps", "..> %s", buffer);
            }
            len = 0;
        }
    }
    if (len > 0)
    {
        strncpy(buffer, tok, len);
        buffer[len] = '\0';
        __android_log_print(ANDROID_LOG_VERBOSE, "nv_syscaps", "..> %s", buffer);
    }
}

// TODO: same size as the original, three spots left:
// - the two /proc/config.gz counters get each other's registers: only declaring conf_arch_tegra_count first fixes it
//   (tried: condition order, += bool, both strstr before the increments, tmpbuf before/after), but the DWARF has
//   conf_tegra_count on the line before, so that would be a FAKEMATCH. Dropping the hasArchTegra/hasTegra locals
//   (testing strstr directly) also fixes it, so their debug values steer it, but the DWARF lists both (517, 521, no
//   location, the strstr inlined at 517). Tried without effect: "= strstr(...)" (implicit), "!= 0", "!!strstr",
//   "NULL != strstr", const bool, "== true", "!= false", "? true : false", "+= b ? 1 : 0", ++x, x = x + 1, braces,
//   unsigned counters, initialising the counters after tmpbuf, "NULL != gzgets" (513:18 fits it), for (;;) + break;
//   the config line test is one "if (tmpbuf[0] != '#' && strstr(tmpbuf, "=y"))" (515:8, with the '#' compare at
//   515:25, the "&&" column);
// - the two pointer increments in the inlined findDataNextToken(findDataNextToken(...)) loops come out in the other
//   order (writing findDataNextToken with its DWARF locals s/outstr changes nothing);
// - "if (mts)" is a cbz where the original has cmp/beq (see NVEventGetNextEvent's note in nv_event.cpp).
void nvGetSystemCapabilities(NvSysCaps *syscaps, bool getGLESFeatures)
{
    char databuf[4096];
    int dataLen;
    const GLubyte *tmps;
    const char *exts;
    const char *offs;
    int cpuCount;

    if (!syscaps)
        return;
    memset(syscaps, 0, sizeof(NvSysCaps));

    if (getGLESFeatures)
    {
        EGLDisplay disp = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        __android_log_print(ANDROID_LOG_VERBOSE, "nv_syscaps", "!!> EGL_EXTENSIONS:\n");
        logExtensionsStrings(eglQueryString(disp, EGL_EXTENSIONS));
        __android_log_print(ANDROID_LOG_VERBOSE, "nv_syscaps", "!!> GL_EXTENSIONS:\n");
        exts = (const char *)glGetString(GL_EXTENSIONS);
        logExtensionsStrings(exts);

        tmps = glGetString(GL_VENDOR);
        strncpy(syscaps->gl_vendor, (const char *)tmps, 255);
        syscaps->gl_vendor[255] = '\0';
        tmps = glGetString(GL_RENDERER);
        strncpy(syscaps->gl_renderer, (const char *)tmps, 255);
        syscaps->gl_renderer[255] = '\0';
        tmps = glGetString(GL_VERSION);
        strncpy(syscaps->gl_version, (const char *)tmps, 255);
        syscaps->gl_version[255] = '\0';

        PFNEGLGETSYSTEMTIMEFREQUENCYNVPROC m_eglGetSystemTimeFrequencyNVProc =
            (PFNEGLGETSYSTEMTIMEFREQUENCYNVPROC)eglGetProcAddress("eglGetSystemTimeFrequencyNV");
        PFNEGLGETSYSTEMTIMENVPROC m_eglGetSystemTimeNVProc =
            (PFNEGLGETSYSTEMTIMENVPROC)eglGetProcAddress("eglGetSystemTimeNV");
        if (m_eglGetSystemTimeFrequencyNVProc && m_eglGetSystemTimeNVProc)
        {
            EGLuint64NV m_eglSystemTimeFrequency = m_eglGetSystemTimeFrequencyNVProc();
            if (m_eglSystemTimeFrequency)
            {
                EGLuint64NV time1, time2;
                time1 = m_eglGetSystemTimeNVProc();
                usleep(2000);
                time2 = m_eglGetSystemTimeNVProc();
                if (time1 != time2)
                    syscaps->has_nvtime = 1;
            }
        }

        if (strstr(exts, "GL_EXT_texture_compression_s3tc"))
            syscaps->has_s3tc = 1;
        if (strstr(exts, "GL_NV_depth_nonlinear"))
            syscaps->has_nlz = 1;
        if (strstr(exts, "GL_NV_coverage_sample"))
            syscaps->has_csaa = 1;
        if (strstr(exts, "GL_IMG_texture_compression_pvrtc"))
            syscaps->has_pvrtc = 1;
        if (strstr(exts, "GL_AMD_compressed_ATC_texture"))
            syscaps->has_atitc = 1;
    }

    dataLen = readDataFile("/sys/devices/system/cpu/present", databuf, sizeof(databuf));
    if (dataLen > 1 && dataLen < 16)
    {
        const char *findstr = findDataNextToken(databuf);
        int fcount = 1;
        if (strlen(findstr) != 1)
        {
            cpuCount = atoi(findstr + 2) + 1;
            fcount = cpuCount > 1 ? cpuCount : 1;
        }
        syscaps->cpu_num_cores = fcount;
    }

    dataLen = readDataFile("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq", databuf, sizeof(databuf));
    if (dataLen > 3 && dataLen < 16)
    {
        int mhz = atoi(databuf);
        syscaps->cpu_max_mhz = (mhz < 1000) ? 0 : mhz / 1000;
    }

    dataLen = readDataFile("/proc/cpuinfo", databuf, sizeof(databuf));
    if (dataLen > 10)
    {
        char arch[32];
        char part[32];
        const char *features = findDataString(databuf, "Features", dataLen);
        if (features)
        {
            syscaps->cpu_has_neon = findDataStringEOL(features, "neon") != NULL;
            if (findDataStringEOL(features, "vfpv4"))
                syscaps->cpu_vfp_version = 4;
            else if (findDataStringEOL(features, "vfpv3"))
                syscaps->cpu_vfp_version = 3;
        }

        const char *findstr = findDataString(databuf, "CPU architecture", dataLen);
        const char *tmparch = findDataNextToken(findDataNextToken(findstr + 16));
        strcpy(arch, tmparch);
        findstr = findDataString(databuf, "CPU part", dataLen);
        const char *tmppart = findDataNextToken(findDataNextToken(findstr + 8));
        strcpy(part, tmppart);
        if (arch[0] && part[0])
        {
            syscaps->cpu_arch_version = strtol(arch, NULL, 0);
            syscaps->cpu_part_version = strtol(part, NULL, 0);
        }
    }

    dataLen = readDataFile("/proc/meminfo", databuf, sizeof(databuf));
    if (dataLen > 10)
    {
        const char *mts = findDataString(databuf, "MemTotal:", dataLen);
        if (mts)
        {
            const char *tok = findDataNextToken(mts + 9);
            syscaps->mem_total_mb = atoi(tok) / 1024;
        }
    }

    gzFile kernelConfig = gzopen("/proc/config.gz", "r");
    if (kernelConfig)
    {
        int conf_tegra_count = 0;
        int conf_arch_tegra_count = 0;
        char tmpbuf[512];
        while (gzgets(kernelConfig, tmpbuf, sizeof(tmpbuf)))
        {
            if (tmpbuf[0] != '#' && strstr(tmpbuf, "=y"))
            {
                bool hasArchTegra = strstr(tmpbuf, "CONFIG_ARCH_TEGRA") != NULL;
                if (hasArchTegra)
                    conf_arch_tegra_count++;
                bool hasTegra = strstr(tmpbuf, "CONFIG_TEGRA") != NULL;
                if (hasTegra)
                    conf_tegra_count++;
            }
        }
        if (conf_arch_tegra_count > 0 && conf_tegra_count > 2)
            syscaps->cpu_is_tegra = 1;
        gzclose(kernelConfig);
    }

    if (syscaps->cpu_is_tegra)
    {
        if (syscaps->cpu_has_neon)
            syscaps->cpu_is_t3plus = 1;
        if (syscaps->cpu_vfp_version > 3 || (syscaps->cpu_part_version & 0xff) > 9 || syscaps->cpu_arch_version >= 8)
            syscaps->cpu_is_tng = 1;
    }

    dataLen = readDataFile("/sys/devices/platform/tegra-nvmap/misc/nvmap/heap-generic-0/total_size", databuf,
                           sizeof(databuf));
    if (dataLen < 0)
        dataLen = readDataFile("/sys/devices/virtual/misc/nvmap/heap-generic-0/total_size", databuf, sizeof(databuf));
    if (dataLen > 3 && dataLen < 16)
    {
        int size = atoi(databuf);
        syscaps->gpu_mem_total_mb = (size < 0x100000) ? 0 : size / 0x100000;
    }

    dataLen =
        readDataFile("/sys/devices/platform/tegra-nvmap/misc/nvmap/heap-generic-0/free_size", databuf, sizeof(databuf));
    if (dataLen < 0)
        dataLen = readDataFile("/sys/devices/virtual/misc/nvmap/heap-generic-0/free_size", databuf, sizeof(databuf));
    if (dataLen > 3 && dataLen < 16)
    {
        int size = atoi(databuf);
        syscaps->gpu_mem_free_mb = (size < 0x100000) ? 0 : size / 0x100000;
    }
}
