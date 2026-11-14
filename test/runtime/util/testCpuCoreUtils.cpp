/*
 * What the numbers that are read out of /proc are, and what they are not.
 *
 * Every one of these is read out of a file the kernel writes, and what is in
 * that file is looked for by counting: the fourteenth item of a line, the
 * seventeenth line of a file. A line that is not as long as it is looked for,
 * or a file that is not, used to be answered with whatever the reading was
 * holding before it began - a struct nobody had written into, added up and
 * handed out as though it were the time of something - and with the file left
 * open on the way out.
 *
 * What is asked here is therefore what those answers can be held against: that
 * what is read out of a process that is there is a number of the right kind,
 * that a process that is not there is answered with nothing, and that no place
 * for an open file is left behind by any of it, however often it is asked.
 */

#include <comosp.h>
#include <comoobj.h>
#include <CpuCoreUtils.h>
#include <gtest/gtest.h>

#include <dirent.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/wait.h>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>

using namespace como;

namespace {

/**
 * How many places for an open file this process is holding. It is asked of the
 * kernel rather than of this process' own counting, because what is being
 * looked for is a file that was opened and never given back, and nothing of
 * ours is holding it any more.
 */
int HowManyFilesAreOpen()
{
    int n = 0;
    DIR* dir = opendir("/proc/self/fd");
    if (nullptr == dir) {
        return -1;
    }

    while (nullptr != readdir(dir)) {
        n++;
    }
    closedir(dir);
    return n;
}

/**
 * A pid that is not one: there is no such process, so there is no such file to
 * open, and the answer is asked of every one of these.
 */
unsigned int APidThereIsNoProcessFor()
{
    /**
     * The largest number a pid can be on this machine, and one past the end of
     * it - see /proc/sys/kernel/pid_max. Nothing that is running has it.
     */
    FILE* fd = fopen("/proc/sys/kernel/pid_max", "r");
    unsigned int pidMax = 0;
    if (nullptr != fd) {
        if (1 != fscanf(fd, "%u", &pidMax)) {
            pidMax = 0;
        }
        fclose(fd);
    }
    if (0 == pidMax) {
        pidMax = 4194304;
    }
    return pidMax + 1;
}

/**
 * What the kernel says this process has spent on itself, in clock ticks, read
 * here rather than asked of anything being tested - it is what the answer below
 * is held against.
 *
 * The name is skipped by going past the ')' that ends it, not by counting
 * spaces: the name can hold spaces and even a ')' of its own, and counting was
 * what used to put a thread group id where an amount of time was looked for.
 */
unsigned long TicksOfProcess(
    /* [in] */ unsigned int pid)
{
    char path[64];
    snprintf(path, sizeof(path), "/proc/%u/stat", pid);
    FILE* fd = fopen(path, "r");
    if (nullptr == fd) {
        return 0;
    }
    char line[1024] = {0};
    if (nullptr == fgets(line, sizeof(line), fd)) {
        fclose(fd);
        return 0;
    }
    fclose(fd);

    const char* after = strrchr(line, ')');
    if (nullptr == after) {
        return 0;
    }

    /* Utime and stime are the fourteenth and fifteenth items, twelve along past
     * the end of the name. */
    const char* item = after + 1;

    /**
     * Walked over by hand rather than asked of scanf. Telling scanf to skip a
     * field (`*`) while also telling it how large that field is (`%*lu`) is
     * answered with a warning every time this is compiled - it is not a thing
     * every library is obliged to answer alike - and nothing here wants any of
     * what those twelve say. Two scanf asks for what is actually kept, which
     * is the one shape nobody argues about.
     */
    for (int which = 3; which < 14; ++which) {   /* state ... cmajflt */
        while (' ' == *item) {
            item++;
        }
        while ('\0' != *item && ' ' != *item) {
            item++;
        }
    }

    unsigned long utime = 0;
    unsigned long stime = 0;
    if (2 != sscanf(item, "%lu %lu", &utime, &stime)) {
        return 0;
    }
    return utime + stime;
}

/**
 * The machine's own total, read out of the first line of /proc/stat the same
 * way the whole running sum is made: user, nice, system and idle together.
 */
unsigned long TicksOfTheMachine()
{
    FILE* fd = fopen("/proc/stat", "r");
    if (nullptr == fd) {
        return 0;
    }
    char line[1024] = {0};
    if (nullptr == fgets(line, sizeof(line), fd)) {
        fclose(fd);
        return 0;
    }
    fclose(fd);

    char name[64] = {0};
    unsigned long user = 0;
    unsigned long niceTime = 0;
    unsigned long system = 0;
    unsigned long idle = 0;
    if (5 != sscanf(line, "%63s %lu %lu %lu %lu", name, &user, &niceTime,
                    &system, &idle)) {
        return 0;
    }
    return user + niceTime + system + idle;
}

} // namespace

/**
 * The whole machine: what it has spent on everything is more than nothing, and
 * it is not less the second time it is asked - a clock that only goes forward.
 */
TEST(CpuCoreUtils, TheTimeOfTheWholeMachineIsAForwardGoingNumber)
{
    unsigned long first = CpuCoreUtils::GetCpuTotalOccupy();
    EXPECT_LT(0u, first);

    unsigned long second = CpuCoreUtils::GetCpuTotalOccupy();
    EXPECT_LE(first, second);
}

/**
 * This process: it has been given time, and the time it has been given is
 * within the time the whole machine has been given.
 */
TEST(CpuCoreUtils, TheTimeOfThisProcessIsWithinTheTimeOfTheMachine)
{
    unsigned long proc = CpuCoreUtils::GetCpuProcOccupy((unsigned int)getpid());
    unsigned long total = CpuCoreUtils::GetCpuTotalOccupy();

    EXPECT_LE(proc, total + 1000u);
}

/**
 * A percent of something is a percent: not less than none of it, and not more
 * than all of it - allowing one core for each of the processors there are,
 * which is the most a single process can be given.
 */
TEST(CpuCoreUtils, AUsagePercentIsAPercent)
{
    long ncpus = sysconf(_SC_NPROCESSORS_ONLN);
    if (ncpus < 1) {
        ncpus = 1;
    }

    float pcpu = CpuCoreUtils::GetProcCpuUsagePercent((unsigned int)getpid());
    EXPECT_GE(pcpu, 0.0f);
    EXPECT_LE(pcpu, 100.0f * (float)ncpus);
}

/**
 * A process that is not there is answered with nothing - not with a number
 * nobody wrote, and not with a reading of a file that could not be opened.
 */
TEST(CpuCoreUtils, AProcessThatIsNotThereIsAnsweredWithNothing)
{
    const unsigned int nobody = APidThereIsNoProcessFor();

    EXPECT_EQ(0u, CpuCoreUtils::GetCpuProcOccupy(nobody));
    EXPECT_EQ(0u, CpuCoreUtils::GetProcMem(nobody));
    EXPECT_EQ(0u, CpuCoreUtils::GetProcVirtualmem(nobody));
}

/**
 * What /proc says about this process' memory is what these two are asked to
 * say, so the two are held against each other: the number behind the name in
 * that file, read here, and the number these answer with.
 *
 * Which line of that file those names stand on is not a number that is the same
 * on every machine, and it used to be counted to instead of looked for - which
 * is how a thread group id came back out of one of these as kilobytes of
 * virtual memory, and a flag as kilobytes of resident memory.
 */
TEST(CpuCoreUtils, WhatTheseSayOfThisProcessIsWhatProcSaysOfIt)
{
    const unsigned long long rss = CpuCoreUtils::GetProcMem((unsigned int)getpid());
    const unsigned long long vms =
            CpuCoreUtils::GetProcVirtualmem((unsigned int)getpid());

    /**
     * Read here, out of the same file, and not through these: the name, and the
     * number behind it. Read as wide as it is written, for the same reason the
     * answer is: what stands there is kilobytes of an address space that does
     * not fit in an int.
     */
    unsigned long long rssSaid = 0;
    unsigned long long vmsSaid = 0;
    FILE* fd = fopen("/proc/self/status", "r");
    ASSERT_NE(nullptr, fd);
    char line[512] = {0};
    while (nullptr != fgets(line, sizeof(line), fd)) {
        if (0 == strncmp(line, "VmRSS:", 6)) {
            rssSaid = strtoull(line + 6, nullptr, 10);
        }
        else if (0 == strncmp(line, "VmSize:", 7)) {
            vmsSaid = strtoull(line + 7, nullptr, 10);
        }
    }
    fclose(fd);

    ASSERT_LT(0ULL, rssSaid);
    ASSERT_LT(0ULL, vmsSaid);

    /**
     * This process is using memory, and more of it in the asking than it was
     * when the file above was read; a half again as much - or a megabyte,
     * whichever is more - is as close as these are held to be.
     */
    EXPECT_LT(0ULL, rss) << "what is resident of this process was answered as none";
    EXPECT_LT(0ULL, vms) << "what is virtual of this process was answered as none";

    EXPECT_GE(rss, rssSaid / 2);
    EXPECT_LE(rss, rssSaid + rssSaid / 2 + 1024);
    EXPECT_GE(vms, vmsSaid / 2);
    EXPECT_LE(vms, vmsSaid + vmsSaid / 2 + 1024);

    /**
     * What is virtual of a process is never less than what is resident of it,
     * however little of it there is: a number that is less than that is a
     * number out of another field of that file altogether.
     */
    EXPECT_GE(vms, rss);
}

/**
 * An address space wider than an int counts to, answered in full.
 *
 * VmSize holds kilobytes of a 64 bit address space, and what these answer with
 * is kilobytes too: past four tebibytes the number stops fitting in 32 bits at
 * all, and past two it stops fitting in an int. Every reading of it used to go
 * through an int, so what came back was the number modulo 2^32. A process built
 * with the address sanitizer has twenty one terabytes of it, and 21475256536 KB
 * came back as 420056 KB - four hundred and ten megabytes, which is less than
 * the same process had resident, and that is how this was found.
 *
 * The reservation is made here rather than a sanitizer being required: what is
 * wanted is a process whose address space is past four tebibytes, and any
 * process can be one for as long as the reservation is held. Where even that
 * fails - and where the process is not already past the ceiling - the two
 * readings are still held against each other, and the case says it could not
 * make its point.
 */
TEST(CpuCoreUtils, AnAddressSpaceWiderThanAnIntCountsToIsAnsweredInFull)
{
    // 2^32 - 1 kilobytes: the widest number a 32 bit count of kilobytes holds.
    const unsigned long long ceilingKB = 4294967295ULL;
    const size_t reservation = (size_t)6 * 1024 * 1024 * 1024 * 1024;

    void* block = mmap(nullptr, reservation, PROT_NONE,
                       MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (MAP_FAILED == block) {
        block = nullptr;
    }

    unsigned long long vmsSaid = 0;
    FILE* fd = fopen("/proc/self/status", "r");
    ASSERT_NE(nullptr, fd);
    char line[512] = {0};
    while (nullptr != fgets(line, sizeof(line), fd)) {
        if (0 == strncmp(line, "VmSize:", 7)) {
            vmsSaid = strtoull(line + 7, nullptr, 10);
        }
    }
    fclose(fd);

    const unsigned long long answered =
            CpuCoreUtils::GetProcVirtualmem((unsigned int)getpid());

    if (nullptr != block) {
        munmap(block, reservation);
    }

    ASSERT_LT(0ULL, vmsSaid);
    EXPECT_EQ(vmsSaid, answered);

    if (vmsSaid <= ceilingKB) {
        GTEST_SKIP() << "this process' address space is under 4 TiB, so a 32 "
                     << "bit count of its kilobytes would have held it: only "
                     << "the agreement of the two readings is asked here";
    }
}

/**
 * The four CPU times of a process, read out of its own line here and not asked
 * of CpuCoreUtils - which is the thing being held against what it should say.
 *
 * The kernel writes the name between parentheses, and a name may hold spaces,
 * so what is counted here is items and not spaces: the line is walked to the
 * parenthesis that closes the name, and what follows it is written one item
 * after another - the state of the process, and then thirteen numbers, the
 * last four of which are the times that are being asked about.
 *
 * How many spaces there were in the name is answered as well, since that is
 * what makes the difference between a line that can tell a right answer from a
 * wrong one and a line that cannot.
 *
 * Nothing read at all is answered as (unsigned long)-1: no process has that
 * many ticks to its name.
 */
unsigned long TicksOutOfTheLineOf(unsigned int pid, int& spacesInName)
{
    char path[64] = {0};
    snprintf(path, sizeof(path), "/proc/%u/stat", pid);

    FILE* fd = fopen(path, "r");
    if (nullptr == fd) {
        return (unsigned long)-1;
    }

    char line[1024] = {0};
    if (nullptr == fgets(line, sizeof(line), fd)) {
        fclose(fd);
        return (unsigned long)-1;
    }
    fclose(fd);

    const char* openName = strchr(line, '(');
    const char* closeName = (nullptr == openName) ? nullptr
                                                  : strrchr(openName, ')');
    EXPECT_NE(nullptr, openName) << "there is no process name in that line";
    EXPECT_NE(nullptr, closeName) << "the process name in that line is not"
                                  << " closed";
    if ((nullptr == openName) || (nullptr == closeName)) {
        return (unsigned long)-1;
    }

    const std::string name(openName + 1, closeName);
    for (size_t i = 0;  i < name.length();  i++) {
        if (' ' == name[i]) {
            spacesInName++;
        }
    }

    /**
     * Items 3 to 17. The four asked about are the last four: utime, stime,
     * cutime, cstime.
     */
    char state = 0;
    unsigned long item[14] = {0};
    const int read = sscanf(closeName + 1,
            " %c %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu",
            &state, &item[0], &item[1], &item[2], &item[3], &item[4], &item[5],
            &item[6], &item[7], &item[8], &item[9], &item[10], &item[11],
            &item[12], &item[13]);
    EXPECT_EQ(15, read) << "not every number after the name was read";
    if (15 != read) {
        return (unsigned long)-1;
    }

    return item[10] + item[11] + item[12] + item[13];
}

/**
 * A child of fork is given back whatever becomes of the asking below: one left
 * behind stays in /proc, and keeps being asked about.
 */
class AChildThatIsGivenBack
{
public:
    explicit AChildThatIsGivenBack(pid_t pid)
        : mPid(pid)
    {}

    ~AChildThatIsGivenBack()
    {
        if (0 < mPid) {
            kill(mPid, SIGKILL);
            int status = 0;
            while ((waitpid(mPid, &status, 0) < 0) && (EINTR == errno)) {
            }
        }
    }

private:
    pid_t mPid;
};

/**
 * This process, held against its own line: what is answered for it is what
 * stands there, to within the tick or two it was given between the two
 * readings. The name of this process has no space in it, so what this asks is
 * the counting itself - that item fourteen is where item fourteen is asked
 * for.
 */
TEST(CpuCoreUtils, WhatIsAnsweredOfThisProcessIsWhatStandsInItsLine)
{
    const long ticksPerSecond = sysconf(_SC_CLK_TCK);
    ASSERT_LT(0, ticksPerSecond);

    const unsigned int me = (unsigned int)getpid();
    int spacesInName = 0;
    const unsigned long ticksSaid = TicksOutOfTheLineOf(me, spacesInName);
    ASSERT_NE((unsigned long)-1, ticksSaid);

    const unsigned long said = ticksSaid * 1000 / (unsigned long)ticksPerSecond;
    const unsigned long answered = CpuCoreUtils::GetCpuProcOccupy(me);

    /**
     * This process is being given time between the two readings, and this is
     * not a process asleep: a second of them is as close as these are held to
     * be, and a wrong item would be further than that by far.
     */
    const unsigned long apart = (answered > said) ? (answered - said)
                                                  : (said - answered);
    EXPECT_LE(apart, (unsigned long)ticksPerSecond)
            << "answered " << answered << " ms, the line says " << said;
}

/**
 * The name is the second item of the line and it may hold spaces of its own,
 * which is why the kernel writes it between parentheses: counting spaces
 * counted those too, and every number looked for after the name - the four CPU
 * times included - came out of an item as many places too early as the name had
 * spaces in it.
 *
 * So a child is made whose name has seven spaces in it, given time to spend
 * and then laid down to sleep, and what is answered for it is held against
 * what its own line says. Measured as it stood: a process whose line says 980
 * ms of it, answered 41943950 ms - the flags of that process standing seven
 * items early and read as though they were ticks.
 */
TEST(CpuCoreUtils, WhatIsAnsweredOfAProcessWhoseNameHasSpacesInItIsItsOwnTime)
{
    const long ticksPerSecond = sysconf(_SC_CLK_TCK);
    ASSERT_LT(0, ticksPerSecond);
    const unsigned long msPerTick = 1000 / (unsigned long)ticksPerSecond;

    pid_t child = fork();
    ASSERT_NE(-1, child);

    if (0 == child) {
        /**
         * A child of fork may be asked nothing of streams, nothing of the
         * heap, and nothing of gtest: it names itself, spends a second of its
         * own going round in circles, and then sleeps until it is given back.
         */
        prctl(PR_SET_NAME, (unsigned long)"a b c d e f g h", 0, 0, 0);

        struct timespec until;
        clock_gettime(CLOCK_MONOTONIC, &until);
        until.tv_sec += 1;
        while (true) {
            struct timespec now;
            clock_gettime(CLOCK_MONOTONIC, &now);
            if ((now.tv_sec > until.tv_sec) ||
                    ((now.tv_sec == until.tv_sec) &&
                                             (now.tv_nsec >= until.tv_nsec))) {
                break;
            }
        }

        while (true) {
            struct timespec nap = { 1, 0 };
            nanosleep(&nap, nullptr);
        }
    }

    AChildThatIsGivenBack givenBack(child);

    /**
     * Long enough for it to have named itself, spent what it was given and
     * lain down: once it lies down the clock finds it almost never, and the
     * two readings below are of the same numbers.
     */
    struct timespec wait = { 2, 0 };
    nanosleep(&wait, nullptr);

    int spacesInName = 0;
    const unsigned long ticksSaid = TicksOutOfTheLineOf((unsigned int)child,
                                                                spacesInName);

    /**
     * That the name really does have spaces in it is what this whole asking
     * rests on: named otherwise, the line would have no way of telling a right
     * answer from a wrong one.
     */
    ASSERT_LT(0, spacesInName)
            << "the name of the child has no space in it - nothing was proved";
    ASSERT_NE((unsigned long)-1, ticksSaid);
    ASSERT_LT(0u, ticksSaid) << "the child was given no time at all";

    const unsigned long said = ticksSaid * 1000 / (unsigned long)ticksPerSecond;
    const unsigned long answered = CpuCoreUtils::GetCpuProcOccupy(
                                                        (unsigned int)child);

    const unsigned long apart = (answered > said) ? (answered - said)
                                                  : (said - answered);
    EXPECT_LE(apart, msPerTick + 1)
            << "answered " << answered << " ms of a process whose own line"
            << " says " << said << " ms (" << spacesInName
            << " spaces in its name)";
}

/**
 * Nothing is left open. Every one of these opens a file of /proc and reads it,
 * and the ways out of them used to leave it open: a way out taken before the
 * reading was finished - a file with fewer lines in it than was being looked
 * for - gave nothing back and kept what it had opened. Asked often enough, a
 * process that does that runs out of places for open files, and everything it
 * asks for after that is answered with nothing at all - including the files
 * this is asking about.
 */
TEST(CpuCoreUtils, NothingIsLeftOpenHoweverOftenItIsAsked)
{
    const unsigned int me = (unsigned int)getpid();
    const unsigned int nobody = APidThereIsNoProcessFor();

    /**
     * Once before, so that whatever the first call of anything opens for good -
     * a stream of its own, say - is already open and is not counted as a leak
     * of this asking.
     */
    (void)CpuCoreUtils::GetCpuTotalOccupy();
    (void)CpuCoreUtils::GetCpuProcOccupy(me);
    (void)CpuCoreUtils::GetProcMem(me);
    (void)CpuCoreUtils::GetProcVirtualmem(me);

    const int filesBefore = HowManyFilesAreOpen();
    ASSERT_LE(0, filesBefore);

    for (int i = 0;  i < 200;  i++) {
        (void)CpuCoreUtils::GetCpuTotalOccupy();
        (void)CpuCoreUtils::GetCpuProcOccupy(me);
        (void)CpuCoreUtils::GetCpuProcOccupy(nobody);
        (void)CpuCoreUtils::GetProcMem(me);
        (void)CpuCoreUtils::GetProcMem(nobody);
        (void)CpuCoreUtils::GetProcVirtualmem(me);
        (void)CpuCoreUtils::GetProcVirtualmem(nobody);
    }

    EXPECT_EQ(filesBefore, HowManyFilesAreOpen());
}

/**
 * A percent is two readings divided by each other, and a division means nothing
 * if the two are not in the same unit. They were not: GetCpuProcOccupy() hands
 * back milliseconds (ticks * 1000 / CLK_TCK, which is ten times the ticks at
 * CLK_TCK 100) while GetCpuTotalOccupy() hands back the ticks of /proc/stat
 * exactly as it read them, so every answer came out ten times the load it was
 * reporting - four percent of the machine looking like forty.
 *
 * Nothing about the unit itself is asserted here. What holds whatever the unit
 * turns out to be is the ratio: whatever these answer for a process that is
 * steadily burning, asked against what the kernel says that process took of the
 * machine over the same stretch. A factor of ten is nowhere near explained by
 * the two windows not quite lining up, and a factor of three is allowed for it
 * on top of that.
 *
 * Why the existing AUsagePercentIsAPercent above cannot see this: its bound is
 * 100 * the number of cores, which on this machine is room enough for anything.
 */
TEST(CpuCoreUtils, WhatIsAnsweredAsAPercentIsThePercentStandingInProc)
{
    /**
     * Something that is burning cpu for the whole of the asking, so that the
     * stretch these measure and the stretch this measures are stretches of the
     * same thing. A child rather than a second thread, so that what is measured
     * is one process' own account and nothing of gtest's is in it.
     */
    const pid_t child = fork();
    ASSERT_LE(0, child);
    if (0 == child) {
        volatile double sink = 1.0;
        while (true) {
            sink *= 1.000000001;             /* not foldable, not asked twice */
        }
        _exit(0);
    }

    usleep(300000);                          /* let it be found burning */

    double answered = 0.0;
    double truth = 0.0;
    int rounds = 0;

    for (int round = 0;  round < 3;  round++) {
        const unsigned long before = TicksOfProcess((unsigned int)child);
        const unsigned long machineBefore = TicksOfTheMachine();

        const float percent = CpuCoreUtils::GetProcCpuUsagePercent(
                                                    (unsigned int)child);

        const unsigned long after = TicksOfProcess((unsigned int)child);
        const unsigned long machineAfter = TicksOfTheMachine();

        if ((machineAfter > machineBefore) && (after >= before)) {
            truth += 100.0 * (double)(after - before) /
                     (double)(machineAfter - machineBefore);
            answered += (double)percent;
            rounds++;
        }
    }

    kill(child, SIGKILL);
    int status = 0;
    waitpid(child, &status, 0);

    ASSERT_LT(0, rounds);
    truth /= rounds;
    answered /= rounds;

    printf("        (asked %.2f %%, in /proc %.2f %%, %d round(s))\n",
           answered, truth, rounds);

    EXPECT_GT(answered, truth * 0.3);
    EXPECT_LT(answered, truth * 3.0);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
