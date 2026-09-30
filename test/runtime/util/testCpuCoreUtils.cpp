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

#include <cstdio>
#include <cstdlib>
#include <cstring>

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
    const int rss = CpuCoreUtils::GetProcMem((unsigned int)getpid());
    const int vms = CpuCoreUtils::GetProcVirtualmem((unsigned int)getpid());

    /**
     * Read here, out of the same file, and not through these: the name, and the
     * number behind it.
     */
    int rssSaid = -1;
    int vmsSaid = -1;
    FILE* fd = fopen("/proc/self/status", "r");
    ASSERT_NE(nullptr, fd);
    char line[512] = {0};
    while (nullptr != fgets(line, sizeof(line), fd)) {
        if (0 == strncmp(line, "VmRSS:", 6)) {
            rssSaid = atoi(line + 6);
        }
        else if (0 == strncmp(line, "VmSize:", 7)) {
            vmsSaid = atoi(line + 7);
        }
    }
    fclose(fd);

    ASSERT_LT(0, rssSaid);
    ASSERT_LT(0, vmsSaid);

    /**
     * This process is using memory, and more of it in the asking than it was
     * when the file above was read; a half again as much - or a megabyte,
     * whichever is more - is as close as these are held to be.
     */
    EXPECT_LT(0, rss) << "what is resident of this process was answered as none";
    EXPECT_LT(0, vms) << "what is virtual of this process was answered as none";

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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
