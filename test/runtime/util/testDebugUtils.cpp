#include <comosp.h>
#include <comoobj.h>
#include <gtest/gtest.h>
#include <DebugUtils.h>

TEST(DebugUtils, testDebugUtils1)
{
    como::LinuxMemInfo memInfo;
    como::DebugUtils::GetMemoryInfo(memInfo);

    printf("MemTotal:    %ld kB\n", memInfo.memTotal);
    printf("MemFree:     %ld kB\n", memInfo.memFree);
    printf("MemAvailable: %ld kB\n", memInfo.memAvailable);
    printf("Buffers:     %ld kB\n", memInfo.buffers);
    printf("Cached:      %ld kB\n", memInfo.cached);
    printf("SwapTotal:   %ld kB\n", memInfo.swapTotal);
    printf("SwapFree:    %ld kB\n", memInfo.swapFree);
}

/**
 * A disk there is no answer about.
 *
 * statvfs() writes what it was asked for only when it has an answer: on a path
 * there is no such file for it answers -1 and leaves the struct exactly as this
 * stack left it. That its answer was never asked is why what was then divided by
 * was whatever it happened to be holding - and zero is among the figures it may
 * have been holding.
 *
 * The root disk is asked about first and kept: the two calls go into the same
 * place, so what a following failure leaves unwritten stands a good chance of
 * being the figures of the disk asked about before it. That is the worst of it:
 * what comes back looks like a share of a real disk, reckoned out of one nobody
 * was asked about.
 */
TEST(DebugUtils, ADiskThereIsNoAnswerAbout)
{
    float rootUsage = como::DebugUtils::GetDiskUsage("/");
    EXPECT_GE(rootUsage, 0.0f);
    EXPECT_LE(rootUsage, 1.0f);

    const float usage = como::DebugUtils::GetDiskUsage("/no/such/disk/exists");

    EXPECT_LT(usage, 0.0f)
              << "what came back was reckoned out of figures nobody wrote, and"
              << " it looks no worse than a real disk's: " << usage;
    EXPECT_NE(usage, rootUsage)
              << "what came back is the usage of the disk asked about just"
              << " before it: " << usage;
}

/**
 * And a disk there is an answer about is reckoned from that answer: what share
 * of it is taken is some part of it, not more.
 */
TEST(DebugUtils, ADiskThereIsAnAnswerAbout)
{
    const float usage = como::DebugUtils::GetDiskUsage("/");

    EXPECT_GE(usage, 0.0f);
    EXPECT_LE(usage, 1.0f);
}

/**
 * Every figure in it is one /proc/meminfo has a line for, and those it has none
 * for it does not write. Asked for after being filled with a number that is no
 * memory at all, each one comes back either said by the file or said as none -
 * not as what the caller happened to have there.
 */
TEST(DebugUtils, EveryFigureInTheMemoryInfoIsOneThatWasWritten)
{
    const long NOT_A_FIGURE = 0x7e7e7e7eL;

    como::LinuxMemInfo memInfo;
    memset(&memInfo, 0x7e, sizeof(memInfo));

    como::DebugUtils::GetMemoryInfo(memInfo);

    EXPECT_LT(memInfo.memTotal, NOT_A_FIGURE) << memInfo.memTotal;
    EXPECT_LT(memInfo.memFree, NOT_A_FIGURE) << memInfo.memFree;
    EXPECT_LT(memInfo.memAvailable, NOT_A_FIGURE) << memInfo.memAvailable;
    EXPECT_LT(memInfo.buffers, NOT_A_FIGURE) << memInfo.buffers;
    EXPECT_LT(memInfo.cached, NOT_A_FIGURE) << memInfo.cached;
    EXPECT_LT(memInfo.swapTotal, NOT_A_FIGURE) << memInfo.swapTotal;
    EXPECT_LT(memInfo.swapFree, NOT_A_FIGURE) << memInfo.swapFree;
}

TEST(DebugUtils, testDebugUtils2)
{
    const char *str = "// Pad out last line if not exactly 16 characters.// Pad "
    "out last line if not exactly 16 characters.// Pad out last line if not "
    "exactly 16 characters. \t\n\r// Pad out last line if not exactly 16 characters.";

    char bufStr[4096];
    int i = como::DebugUtils::HexDump(bufStr, 4096, (void*)str, strlen(str));
    printf("%d\n%s", i, bufStr);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}