//=========================================================================
// Copyright (C) 2022 The C++ Component Model(COMO) Open Source Project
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

#include <stdio.h>
#include <unistd.h>
#include <sys/time.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include "CpuCoreUtils.h"

namespace como {

int CpuCoreUtils::SetThreadAffinity(pthread_t thread, int iCore)
{
    cpu_set_t cpuset;

    if (0 == thread) {
        thread = pthread_self();
    }

    CPU_ZERO(&cpuset);
    CPU_SET(iCore, &cpuset);

#if defined __GLIBC__ && defined __linux__
   return pthread_setaffinity_np(thread, sizeof(cpuset), &cpuset);
#else
   return sched_setaffinity(thread, sizeof(cpuset), &cpuset);
#endif
}

int CpuCoreUtils::SetProcessAffinity(pid_t pid, int iCore)
{
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(iCore, &cpuset);

    return sched_setaffinity(pid, sizeof(cpuset), &cpuset);
}

// proc - process information pseudo-file system, https://linux.die.net/man/5/proc

#define PROCESS_ITEM 14

/**
 * A field of /proc/<pid>/status, asked for by its name.
 *
 * Which line of that file a field stands on is not a thing that is the same
 * everywhere: it depends on the kernel, and on what the kernel was built with,
 * and the fields are not all of them written for every process. Counting lines
 * to the seventeenth of them is how a number that is not memory at all - a
 * thread group id, a flag - used to come back out of these two as though it
 * were kilobytes of it, and it is not only old kernels that put something else
 * there: the process this runs in now has VmSize on the nineteenth line and
 * VmRSS on the twenty-third.
 *
 * What is asked for is the name, and the number that stands behind it.
 *
 * The number is read as wide as it is written. What stands there is kilobytes
 * of a 64 bit address space, and that does not fit in an int: a process built
 * with the address sanitizer has twenty one terabytes of it, which is ten times
 * what an int counts to, and reading it through one gave the four hundred and
 * ten megabytes that 21475256536 happens to equal modulo 2^32. The answer was
 * then smaller than what the same process had resident, which is how this was
 * found.
 */
static bool ReadProcStatusField(
    /* [in] */ unsigned int pid,
    /* [in] */ const char* field,
    /* [out] */ unsigned long long& value)
{
    char file_name[64] = {0};
    snprintf(file_name, sizeof(file_name), "/proc/%u/status", pid);

    FILE* fd = fopen(file_name, "r");
    if (nullptr == fd) {
        return false;
    }

    char line_buff[512] = {0};
    const size_t len = strlen(field);
    bool found = false;

    while (nullptr != fgets(line_buff, sizeof(line_buff), fd)) {
        if (0 != strncmp(line_buff, field, len)) {
            continue;
        }

        /**
         * What stands behind the name is the number, and whether it was read is
         * what strtoull answers: a field that is there without a number behind
         * it is not one to hand out as though it had one. A sign is not part of
         * one either - these are counts, and a '-' in front of one would be
         * read as a number the width of the world.
         */
        const char* number = line_buff + len;
        while ((' ' == *number) || ('\t' == *number)) {
            number++;
        }

        char* end = nullptr;
        if ((*number < '0') || (*number > '9')) {
            break;
        }

        unsigned long long parsed = strtoull(number, &end, 10);
        if (end == number) {
            break;
        }

        value = parsed;
        found = true;
        break;
    }

    fclose(fd);
    return found;
}

typedef struct {
    unsigned long user;
    unsigned long nice;
    unsigned long system;
    unsigned long idle;
} TotalCpuOccupy;

typedef struct {
    unsigned int pid;
    unsigned long utime;    // user time
    unsigned long stime;    // kernel time
    unsigned long cutime;   // all user time
    unsigned long cstime;   // all dead time
} ProcCpuOccupy;

/**
 * Gets the pointer to the beginning of item n of a line written by /proc.
 *
 * The second item of a line of /proc/<pid>/stat is the name of the process,
 * and it is written between parentheses because it is the one item of the line
 * that may hold a space of its own: a name with seven spaces in it puts seven
 * more spaces in the line than there are items, and counting spaces counted
 * those too. Every number looked for after the name then came out of an item
 * seven places too early - for the CPU times these are looking for, that is
 * the terminal group id, the flags of the process and its page-fault counts
 * where four tick counts were read.
 *
 * So what is counted is items, not spaces: the name is walked over whole, and
 * what ends it is the LAST ')' in the line, because the name itself may hold
 * one (a process may be given any name it likes short of sixteen bytes) while
 * every item written after it is a number and none of them can. Where that
 * leaves this is one space past the name, and from there on each item ends at
 * its next space and the one after it begins behind that space.
 *
 * What is answered is nullptr when the line does not have that many items in
 * it: the loop then runs to the end of what there is, and what it would answer
 * is the place one past the last byte - which is the byte that ends the line,
 * and not the beginning of anything. Asking sscanf to read numbers there reads
 * none, and a caller that does not ask whether it read them is a caller that
 * uses what its own stack was holding.
 */
static const char* get_items(const char* buffer, unsigned int item)
{
    const char* p = buffer;

    /** Nothing is asked for item none of: there is no such beginning. */
    if (0 == item) {
        return nullptr;
    }

    /** Item one begins where the line does. */
    if (1 == item) {
        return p;
    }

    unsigned int behind = 1;

    const char* const openName = strchr(p, '(');
    if (nullptr != openName) {
        const char* const closeName = strrchr(openName, ')');
        if (nullptr != closeName) {
            if (2 == item) {
                return openName;
            }
            /** Behind us now are the pid and the name, not merely the pid. */
            p = closeName + 1;
            behind = 2;
        }
    }

    while (behind < item) {
        /** The item this stands on, up to the space that ends it. */
        while (('\0' != *p) && (' ' != *p)) {
            p++;
        }
        if ('\0' == *p) {
            return nullptr;
        }
        /** Behind that space and the item before it. */
        p++;
        behind++;
    }

    return p;
}

// Get total CPU time
unsigned long CpuCoreUtils::GetCpuTotalOccupy()
{
    FILE *fd;
    char buff[1024] = {0};
    TotalCpuOccupy t = {};

    fd = fopen("/proc/stat", "r");
    if (nullptr == fd) {
        return 0;
    }

    /**
     * The file is given back on every way out of here: a way out that leaves it
     * open leaves one of the process' places for an open file behind, and there
     * are only so many of those.
     */
    if (fgets(buff, sizeof(buff), fd) == nullptr) {
        fclose(fd);
        return 0;
    }

    char name[64] = {0};
    /**
     * Whether the four numbers were read is what sscanf answers, and it is
     * asked: a line that does not hold them - one that is not the line this
     * looks for, or is cut short - leaves t as it was made, and what is added
     * up below is not the time of anything.
     */
    if (5 != sscanf(buff, "%63s %lu %lu %lu %lu", name, &t.user, &t.nice,
                                                        &t.system, &t.idle)) {
        fclose(fd);
        return 0;
    }
    fclose(fd);

    return (t.user + t.nice + t.system + t.idle);
}

// Gets the CPU time of the process
unsigned long CpuCoreUtils::GetCpuProcOccupy(unsigned int pid) {

    char file_name[64] = {0};
    ProcCpuOccupy t = {};
    FILE *fd;
    char line_buff[1024] = {0};
    snprintf(file_name, sizeof(file_name), "/proc/%u/stat", pid);

    fd = fopen(file_name, "r");
    if (nullptr == fd) {
        return 0;
    }

    /**
     * The file is given back on every way out of here, and so is the answer of
     * nothing: see GetCpuTotalOccupy().
     */
    if (fgets(line_buff, sizeof(line_buff), fd) == nullptr) {
        fclose(fd);
        return 0;
    }

    const char *q = get_items(line_buff, PROCESS_ITEM);
/**
 * return ms
 *
 * utime %lu
 * Amount of time that this process has been scheduled in user mode, measured in
 * clock ticks (divide by sysconf(_SC_CLK_TCK)). This includes guest time,
 * guest_time (time spent running a virtual CPU, see below), so that applications
 * that are not aware of the guest time field do not lose that time from their
 * calculations.
 *
 * stime %lu
 * Amount of time that this process has been scheduled in kernel mode, measured
 * in clock ticks (divide by sysconf(_SC_CLK_TCK)).
 *
 * cutime %ld
 * Amount of time that this process's waited-for children have been scheduled in
 * user mode, measured in clock ticks (divide by sysconf(_SC_CLK_TCK)).
 * This includes guest time, cguest_time (time spent running a virtual CPU).
 *
 * cstime %ld
 * Amount of time that this process's waited-for children have been scheduled in
 * kernel mode, measured in clock ticks (divide by sysconf(_SC_CLK_TCK)).
*/
    /**
     * A line that does not have a fourteenth item in it gives nothing to read
     * the four numbers out of, and the four numbers are what is added up: what
     * sscanf answers is asked, and so is whether there was a place to read
     * them from at all.
     */
    if ((nullptr == q) ||
            (4 != sscanf(q, "%lu %lu %lu %lu", &t.utime, &t.stime,
                                                &t.cutime, &t.cstime))) {
        fclose(fd);
        return 0;
    }
    fclose(fd);

    return (t.utime + t.stime + t.cutime + t.cstime) * 1000 / sysconf(_SC_CLK_TCK);
}

// Get CPU usage
float CpuCoreUtils::GetProcCpuUsagePercent(unsigned int pid)
{
    unsigned long totalcputime1, totalcputime2;
    unsigned long procputime1, procputime2;

    totalcputime1 = GetCpuTotalOccupy();
    procputime1 = GetCpuProcOccupy(pid);

    usleep(200000);

    totalcputime2 = GetCpuTotalOccupy();
    procputime2 = GetCpuProcOccupy(pid);

    float pcpu = 0.0;
    /**
     * Both of these are asked of a clock that only ever goes forward, and both
     * are taken away unsigned: a later reading that is the smaller of the two
     * - the machine having slept, or the clock having been set - is a
     * difference of nearly everything an unsigned long can hold, and a percent
     * made of it is not a percent of anything. Which is the larger is asked
     * first.
     */
    if ((totalcputime2 > totalcputime1) && (procputime2 > procputime1)) {
        /**
         * These two are not in the same unit, and dividing one into the other
         * as they come means nothing. GetCpuProcOccupy() answers milliseconds -
         * ticks multiplied by a thousand over the clock's rate, see above -
         * while GetCpuTotalOccupy() answers the ticks of /proc/stat exactly as
         * it read them. At a hundred ticks a second, which is what this
         * machine's clock is, the difference was a factor of ten on every
         * answer: four percent of the machine reported as forty, and a process
         * like Servicemanager at rest reported a load it did not have.
         *
         * The machine's side is brought into milliseconds here, as the
         * process' side already was, because both are absolutes small enough
         * that multiplying them by a thousand is nowhere near their end.
         */
        const long ticksPerSecond = sysconf(_SC_CLK_TCK);
        const unsigned long machineMs = (ticksPerSecond > 0)
                ? (totalcputime2 - totalcputime1) * 1000 /
                  (unsigned long)ticksPerSecond
                : (totalcputime2 - totalcputime1);

        pcpu = 100.0 * (procputime2 - procputime1) / machineMs;
    }

    return pcpu;
}

// Get the memory occupied by the process
unsigned long long CpuCoreUtils::GetProcMem(unsigned int pid)
{
    unsigned long long vmrss = 0;
    if (! ReadProcStatusField(pid, "VmRSS:", vmrss)) {
        return 0;
    }

    return vmrss;
}

// Get virtual memory occupied by process
unsigned long long CpuCoreUtils::GetProcVirtualmem(unsigned int pid)
{
    unsigned long long vmsize = 0;
    if (! ReadProcStatusField(pid, "VmSize:", vmsize)) {
        return 0;
    }

    return vmsize;
}

/**
 * Whether this is the name of a program, and nothing else: letters, figures,
 * and the few that come between them.
 *
 * What the line below is handed to is a shell, and a shell does as it is asked:
 * a ';', a '|', a '$', a quote or a backtick behind a name is not part of a
 * name, it is a command of its own. Nor is any of them anything anybody needs
 * in order to ask after a program.
 */
static bool IsNameOfProgram(const char* name)
{
    if ((nullptr == name) || ('\0' == name[0])) {
        return false;
    }

    for (size_t i = 0;  '\0' != name[i];  i++) {
        const char c = name[i];

        if (! ((('a' <= c) && (c <= 'z')) || (('A' <= c) && (c <= 'Z')) ||
               (('0' <= c) && (c <= '9')) ||
               ('.' == c) || ('_' == c) || ('-' == c) || ('+' == c))) {
            return false;
        }
    }

    return true;
}

// Get Process ID by process_name
int CpuCoreUtils::GetPidByNameAndUser(const char* process_name, const char* user)
{
    /**
     * Two things about the line built here are not to be guessed at.
     *
     * One, it is handed to popen(), which is to say to a shell. A name of a
     * program is asked after by that name, and whatever else is in it is not
     * asked for here: it is not run.
     *
     * Two, how many characters it wanted was never asked of sprintf(), which was
     * told nothing about the size of what it was writing into; there were 512
     * bytes of this stack behind it. What is asked now is how many it needed,
     * and a line that does not fit in what there is is not run either.
     */
    if (! IsNameOfProgram(process_name)) {
        return 0;
    }

    if (nullptr == user) {
        user = getlogin();
    }
    if ((nullptr != user) && (! IsNameOfProgram(user))) {
        return 0;
    }

    char buff[512];
    int made = (nullptr == user) ?
                        snprintf(buff, sizeof(buff), "pgrep %s", process_name) :
                        snprintf(buff, sizeof(buff), "pgrep %s -u %s",
                                                            process_name, user);
    if ((made < 0) || (made >= (int)sizeof(buff))) {
        return 0;
    }

    FILE *pstr = popen(buff, "r");
    if (nullptr == pstr) {
        return 0;
    }

    memset(buff, 0, sizeof(buff));
    if (nullptr == fgets(buff, 512, pstr)) {
        pclose(pstr);
        return 0;
    }

    pclose(pstr);
    return atoi(buff);
}

} // namespace como

#if 0
#include <stdio.h>
#define handle_error_en(en, msg) \
       do { errno = en; perror(msg); exit(EXIT_FAILURE); } while (0)

int
main(int argc, char *argv[])
{
   int s;
   cpu_set_t cpuset;
   pthread_t thread;

   thread = pthread_self();

   /* Set affinity mask to include CPUs 0 to 7. */

   CPU_ZERO(&cpuset);
   for (int j = 0; j < 8; j++)
       CPU_SET(j, &cpuset);

   s = pthread_setaffinity_np(thread, sizeof(cpuset), &cpuset);
   if (s != 0)
       handle_error_en(s, "pthread_setaffinity_np");

   /* Check the actual affinity mask assigned to the thread. */

   s = pthread_getaffinity_np(thread, sizeof(cpuset), &cpuset);
   if (s != 0)
       handle_error_en(s, "pthread_getaffinity_np");

   printf("Set returned by pthread_getaffinity_np() contained:\n");
   for (int j = 0; j < CPU_SETSIZE; j++)
       if (CPU_ISSET(j, &cpuset))
           printf("    CPU %d\n", j);

   exit(EXIT_SUCCESS);
}
#endif

#if 0
int main(int argc, char *argv[])
{
    unsigned int pid = atoi(argv[1]);

    printf("pid=%d\n", pid);
    printf("pcpu=%f\n", GetProcCpu(pid));
    printf("procmem=%llu\n", GetProcMem(pid));
    printf("virtualmem=%llu\n", GetProcVirtualmem(pid));
    return 0;
}
#endif
