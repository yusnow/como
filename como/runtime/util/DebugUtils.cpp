//=========================================================================
// Copyright (C) 2024 The C++ Component Model(COMO) Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//=========================================================================

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>
#include "comoobj.h"
#include "util/comolog.h"
#include "DebugUtils.h"

namespace como {

int DebugUtils::HexDump(char *bufStr, int bufSize, void *addr, int len)
{
    unsigned char buff[17] = {0};   // with len == 0 it is printed as it is
    unsigned char *pc = (unsigned char*)addr;
    int  posBuf;
    int  i;

    posBuf = 0;
    bufSize--;          // for tail '\0'

    // Process every byte in the data.
    for (i = 0;  i < len;  i++) {
        // Multiple of 16 means new line (with line offset).

        if ((i % 16) == 0) {
            // Just don't print ASCII for the zeroth line.
            if (i != 0) {
                if (posBuf + 18 < bufSize) {
                // buff Maximum 16 characters, and 2 blanks
                    posBuf += sprintf(&bufStr[posBuf], "  %s\n", buff);
                }
                else {
                    break;
                }
            }

            // Output the offset.
            if (posBuf + 7 < bufSize) {
            // %04x, and 3 blanks
                posBuf += sprintf(&bufStr[posBuf], "  %04x ", i);
            }
            else {
                break;
            }
        }

        // Now the hex code for the specific character.
        if (posBuf + 3 < bufSize) {
            posBuf += sprintf(&bufStr[posBuf], " %02x", pc[i]);
        }
        else {
            break;
        }

        // And store a printable ASCII character for later.
        if ((pc[i] < 0x20) || (pc[i] > 0x7e)) {
            buff[i % 16] = '.';
        }
        else {
            buff[i % 16] = pc[i];
        }

        buff[(i % 16) + 1] = '\0';
    }

    // Pad out last line if not exactly 16 characters.
    while ((i % 16) != 0) {
        if (posBuf + 3 < bufSize) {
            posBuf += sprintf(&bufStr[posBuf], "   ");
            i++;
        }
        else {
            break;
        }
    }

    // And print the final ASCII bit.
    if (posBuf + strlen((const char*)buff) + 2 < bufSize) {
        posBuf += sprintf(&bufStr[posBuf], "  %s\n", buff);
    }

    return posBuf;
}

void DebugUtils::AutoPtrInspect(void *autoPtr, void *AuptrMPtr, char *logTAG,
                                const char *file, const char *func, int line)
{
    if (nullptr == logTAG) {
        logTAG = (char*)"";
    }

    Logger::D(logTAG, "AutoPtr: %p , AutoPtr->mPtr: %p , File: %s , "
                      "Function: %s , Line: %d",
                   autoPtr, AuptrMPtr, file, func, line);
}

void DebugUtils::AutoPtrRefBaseInspect(void *autoPtr, IInterface *intf,
               const char *logTAG, const char *file, const char *func, int line)
{
    if (nullptr == logTAG) {
        logTAG = (char*)"";
    }

    Logger::D(logTAG, "AutoPtr: %p , RefBase: %p , File: %s , "
                      "Function: %s , Line: %d",
                     autoPtr, Object::IntfToRefBasePtr(intf), file, func, line);
}

static void ParseLine(char *line, LinuxMemInfo *memInfo)
{
    char key[32];
    long value;

    /**
     * Two things may be written here, and whether they were is what sscanf
     * answers with. On a line with nothing to say there is no key and there is
     * no value, and they were then looked at as though there were: strlen()
     * went looking through a place nobody had put a zero byte in, and
     * key[strlen(key) - 1] wrote wherever the length it found said - which with
     * a length of none is short of the key rather than in it.
     */
    if (2 != sscanf(line, "%31s %ld", key, &value)) {
        return;
    }

    // remove ':'
    key[strlen(key) - 1] = '\0';

    if (strcmp(key, "MemTotal") == 0) {
        memInfo->memTotal = value;
    }
    else if (strcmp(key, "MemFree") == 0) {
        memInfo->memFree = value;
    }
    else if (strcmp(key, "MemAvailable") == 0) {
        memInfo->memAvailable = value;
    }
    else if (strcmp(key, "Buffers") == 0) {
        memInfo->buffers = value;
    }
    else if (strcmp(key, "Cached") == 0) {
        memInfo->cached = value;
    }
    else if (strcmp(key, "SwapTotal") == 0) {
        memInfo->swapTotal = value;
    }
    else if (strcmp(key, "SwapFree") == 0) {
        memInfo->swapFree = value;
    }
}

/**
 * GetMemoryInfo
 */
void DebugUtils::GetMemoryInfo(LinuxMemInfo& memInfo)
{
    /**
     * Every figure in it is one the file has a line for, and those it has none
     * for it does not write - so a caller whose own was not already filled in
     * read them as whatever it happened to have there, or, worse, as what the
     * last file read left in them. None is what they stand for before this file
     * is read, whatever it then has to say.
     */
    memset(&memInfo, 0, sizeof(memInfo));

    FILE* file = fopen("/proc/meminfo", "r");

    if (nullptr == file) {
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), file)) {
        ParseLine(line, &memInfo);
    }

    fclose(file);
}

/**
 * GetCpuUsage
 */
float DebugUtils::GetCpuUsage()
{
    FILE *file;
    long user, nice, system, idle, iowait, irq, softirq;
    long total, active;

    /**
     * see http://www.linuxhowtos.org/manpages/5/proc.htm
     */
    file = fopen("/proc/stat", "r");
    if (nullptr == file) {
        return -1.0f;
    }

    int iRet = fscanf(file, "cpu %ld %ld %ld %ld %ld %ld %ld",
                         &user, &nice, &system, &idle, &iowait, &irq, &softirq);
    // 7 = The number of arguments passed to function fscanf
    if (iRet != 7) {
        fclose(file);
        return -2.0f;
    }

    fclose(file);

    total = user + nice + system + idle + iowait + irq + softirq;
    active = total - idle;

    return static_cast<float>(active) / static_cast<float>(total) * 100.0f;
}

/**
 * GetDiskUsage("/")
 */
float DebugUtils::GetDiskUsage(const char *disk)
{
    struct statvfs diskData;

    /**
     * What it was asked to write, statvfs writes only when it has an answer
     * about the disk: failing on one there is no such file for, it answers -1
     * and leaves the struct exactly as this stack left it. Which is what was
     * then divided by, nobody having asked.
     *
     * Measured: asked about "/" and then asked about a disk that is not there,
     * what came back was not answered differently - the second asking found the
     * figures the first had left behind it in that place, and reckoned a share
     * out of them (root's 0.823847, both times).
     *
     * So the answer is asked, and a disk there is nothing to say about is said
     * the way the failure next door is said.
     */
    if (0 != statvfs(disk, &diskData)) {
        return -1.0f;
    }

    long total = diskData.f_blocks;
    long free = diskData.f_bfree;
    long diff = total - free;

    if (0 == total) {
        /** Share of nothing is not something this can be asked to say. */
        return -1.0f;
    }

    return static_cast<float>(diff) / total;
}

} // namespace como

#if 0
int main() {
    while (1) {
        float cpuUsage = getCpuUsage();
        if (cpuUsage >= 0) {
            printf("CPU Usage: %.2f%%\n", cpuUsage);
        }
        sleep(1); // Update once per second
    }
    return 0;
}
#endif

#if 0
int main() {
    como::LinuxMemInfo memInfo;
    como::DebugUtils::GetMemoryInfo(memInfo);

    printf("MemTotal:    %ld kB\n", memInfo.memTotal);
    printf("MemFree:     %ld kB\n", memInfo.memFree);
    printf("MemAvailable: %ld kB\n", memInfo.memAvailable);
    printf("Buffers:     %ld kB\n", memInfo.buffers);
    printf("Cached:      %ld kB\n", memInfo.cached);
    printf("SwapTotal:   %ld kB\n", memInfo.swapTotal);
    printf("SwapFree:    %ld kB\n", memInfo.swapFree);

    return 0;
}
#endif

#if 0
int main()
{
    const char *str = "// Pad out last line if not exactly 16 characters.// Pad "
    "out last line if not exactly 16 characters.// Pad out last line if not "
    "exactly 16 characters. \t\n\r// Pad out last line if not exactly 16 characters.";

    char bufStr[4096];
    int i = como::DebugUtils::HexDump(bufStr, 4096, (void*)str, strlen(str));
    printf("%d\n%s", i, bufStr);
}
#endif
