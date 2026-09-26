#include <CpuCoreUtils.h>
#include <gtest/gtest.h>

#include <cstdio>
#include <cstring>
#include <unistd.h>

namespace {

/**
 * A throwaway file for nobody to remove. What is looked at below is whether a
 * shell was asked to remove it.
 */
const char* const MARKER = "/tmp/como_bughunt_util_let_alone";

void PutTheMarkerBack()
{
    FILE* marker = fopen(MARKER, "w");
    if (nullptr == marker) {
        return;
    }
    fputs("here it stands\n", marker);
    fclose(marker);
}

bool TheMarkerIsStillWhereItWasPut()
{
    FILE* marker = fopen(MARKER, "r");
    if (nullptr == marker) {
        return false;
    }
    fclose(marker);
    return true;
}

} // namespace

/**
 * What the runtime has to say about processes, it mostly reads out of /proc.
 * GetPidByNameAndUser() does not: it builds a line for `pgrep` and hands it to
 * popen(), which is to say to a shell - and it built that line with sprintf(),
 * which is told nothing about the size of what it is writing into, and answers
 * nothing about what it wanted. Two things were therefore up to whoever handed
 * the name in:
 *
 *  - how much line it needs: there were 512 bytes on that stack, and what went
 *    past them was nobody's to ask after;
 *  - and what else it says: a ';' in a name is not part of a name, it is command
 *    enough for a shell.
 */
TEST(RuntimeUtils, AProcessNameLongerThanTheLineItIsBuiltIn)
{
    char name[600];
    memset(name, 'A', sizeof(name));
    name[sizeof(name) - 1] = '\0';

    EXPECT_EQ(0, como::CpuCoreUtils::GetPidByNameAndUser(name))
              << "a name that does not fit in the line it is asked in was asked"
              << " in it anyway";

    char user[600];
    memset(user, 'B', sizeof(user));
    user[sizeof(user) - 1] = '\0';

    EXPECT_EQ(0, como::CpuCoreUtils::GetPidByNameAndUser("sleep", user))
              << "a user that does not fit in the line it is asked in was asked"
              << " in it anyway";
}

/**
 * And what goes through a shell is what a shell makes of it: it does as it is
 * asked, and a name asking for a file to be removed names no program anybody is
 * asking after.
 */
TEST(RuntimeUtils, AProcessNameThatIsACommand)
{
    PutTheMarkerBack();

    char name[256];
    snprintf(name, sizeof(name), "nosuchprocess%ld; rm -f %s",
                                                    (long)getpid(), MARKER);

    EXPECT_EQ(0, como::CpuCoreUtils::GetPidByNameAndUser(name));
    EXPECT_TRUE(TheMarkerIsStillWhereItWasPut())
              << "what stood behind the name was run: the marker it asked to"
              << " have removed is gone";

    PutTheMarkerBack();

    char user[256];
    snprintf(user, sizeof(user), "nosuchuser%ld; rm -f %s",
                                                    (long)getpid(), MARKER);

    EXPECT_EQ(0, como::CpuCoreUtils::GetPidByNameAndUser("sleep", user));
    EXPECT_TRUE(TheMarkerIsStillWhereItWasPut())
              << "what stood behind the user was run: the marker it asked to"
              << " have removed is gone";

    remove(MARKER);
}

/**
 * A name that is a name is still looked up, which is all this is for: our own
 * name out of /proc, the way pgrep will read it, comes back with the pid of a
 * program of that name behind it.
 */
TEST(RuntimeUtils, AProcessNameThatIsAName)
{
    char name[64] = {0};
    FILE* comm = fopen("/proc/self/comm", "r");
    ASSERT_NE(nullptr, comm);
    ASSERT_NE(nullptr, fgets(name, sizeof(name), comm));
    fclose(comm);

    size_t len = strlen(name);
    if ((len > 0) && ('\n' == name[len - 1])) {
        name[len - 1] = '\0';
    }
    ASSERT_NE('\0', name[0]) << "own name is not to be had out of /proc/self/comm";

    int pid = como::CpuCoreUtils::GetPidByNameAndUser(name);
    ASSERT_GT(pid, 0) << "a name that is a name was looked up and nothing was"
                      << " found: " << name;

    /**
     * And whose pid it is: a program asked after by name is what was asked
     * after, so a program of that name is what it has to be.
     */
    char itsComm[64] = {0};
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/comm", pid);
    FILE* itsCommFile = fopen(path, "r");
    ASSERT_NE(nullptr, itsCommFile) << "no process answers to pid " << pid;
    ASSERT_NE(nullptr, fgets(itsComm, sizeof(itsComm), itsCommFile));
    fclose(itsCommFile);

    size_t itsLen = strlen(itsComm);
    if ((itsLen > 0) && ('\n' == itsComm[itsLen - 1])) {
        itsComm[itsLen - 1] = '\0';
    }
    EXPECT_STREQ(name, itsComm)
              << "what answered was no program of the name asked after";
}
