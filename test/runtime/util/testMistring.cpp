#include <comosp.h>
#include <comoobj.h>
#include <mistring.h>
#include <gtest/gtest.h>
#include <iostream>

using namespace como;
using namespace std;

TEST(Mistring, testWordBreak1)
{
    char* str = nullptr;
    char* word[256];
    char br[256];
    int num = 5;
    strcpy(br, "-");
    //test when str == nullptr
    char *ret = MiString::WordBreak(str, num, word, br);
    EXPECT_EQ(ret, nullptr);

    //test when word == nullptr
    char ** word1 = nullptr;
    char str1[256] = "187-1778-9376";
    ret = MiString::WordBreak(str1, num, word1, br);
    EXPECT_EQ(ret, nullptr);

    //test when breakChar == nullptr
    char *word2[256];
    char str2[256] = "187-1778-9376";
    char* br2 = nullptr;
    ret = MiString::WordBreak(str2, num, word2, br2);
    EXPECT_EQ(ret, nullptr);
}

TEST(Mistring, testWordBreak2)
{
    //test when str is ""
    char str[256] = "";
    char *word[256];
    char br[256] = "_";
    int num = 5;
    MiString::WordBreak(str, num, word, br);
    EXPECT_EQ(num, 0);
    EXPECT_STREQ(word[0], "");

    //test when num <= 0
    strcpy(str, "hello_world");
    num = 0;
    MiString::WordBreak(str, num, word, br);
    EXPECT_STREQ(word[0], "hello");

    num = -25;
    MiString::WordBreak(str, num, word, br);
    EXPECT_STREQ(word[0], "hello");

    //test space conditions
    num = 10;
    strcpy(str, "Tiger in me, sniff  the   rose");
    strcpy(br, ",");
    MiString::WordBreak(str, num, word, br);
    EXPECT_EQ(num, 6);
}

TEST(Mistring, testWordBreak3)
{
    char str[256] = "  name: lsx_email: 1215291835@qq.com_phone-number: 187-1778-9376";
    char *word[256];
    char br[256] = "_:";
    int num = 10;
    MiString::WordBreak(str, num, word, br);
    EXPECT_EQ(num, 6);
    EXPECT_STREQ(word[0], "name");
    EXPECT_STREQ(word[1], "lsx");
    EXPECT_STREQ(word[2], "email");
    EXPECT_STREQ(word[3], "1215291835@qq.com");
    EXPECT_STREQ(word[4], "phone-number");
    EXPECT_STREQ(word[5], "187-1778-9376");
}

TEST(Mistring, testWordBreak4)
{
    char str[256] = "____123:_:_:2333:__::qwerr";
    char *word[256];
    char br[256] = "_:";
    int num = 10;

    //printf("%s\n", str);
    MiString::WordBreak(str, num, word, br);
    //printf("%s\n%s\n%s\n", word[0], word[1], word[2]);
    EXPECT_EQ(num, 3);
}

TEST(Mistring, testSeperateStr1)
{
    // test when str has nothing
    char str[256] = "";
    int volume;
    char** ret = MiString::SeperateStr(str, '-', nullptr, volume);
    EXPECT_NE(ret, nullptr);
    EXPECT_EQ(volume, 1);

    //test when str == nullptr
    char *str1 = nullptr;
    ret = MiString::SeperateStr(str1, '-', nullptr, volume);
    EXPECT_EQ(ret, nullptr);
    EXPECT_EQ(volume, 0);
}

TEST(Mistring, testSeperateStr2)
{
    char str[256] = "-12-34-5678-90-";
    int volume;

    //cout << str << endl;
    char** ret = MiString::SeperateStr(str, '-', nullptr, volume);
    /*
    for (int i = 0; i < volume; i++) {
        cout << ret[i] << endl;
    }
    */

    EXPECT_EQ(volume, 4);
}

TEST(Mistring, testSeperateStr3)
{
    char str[256] = "---12-34--5678--90--";
    int volume;
    char** ret = MiString::SeperateStr(str, '-', nullptr, volume);
    EXPECT_EQ(volume, 4);
}

TEST(Mistring, testSeperateStr4)
{
    char str[256] = "--12-34-----56-78---90";
    Integer limit = 5;
    Array<String>* arr = new Array<String>();
    auto ret = MiString::SeperateStr(str, '-', limit, arr);
    EXPECT_EQ(ret, NOERROR);
}

TEST(Mistring, testShrink1)
{
    //test when src == nullptr
    char buf[256];
    // const char* str = nullptr;
    // MiString::shrink(buf, 256, str);

    //test when dst == nullptr


    //test when src is composed with space
    const char *str1 = "           ";
    MiString::shrink(buf, 256, str1);
    EXPECT_STREQ(buf, "");

    //test when dstSize is not enough
    const char* str2 = "t  e  s  t   c a   s    e";
    MiString::shrink(buf, 5, str2);
    EXPECT_STREQ(buf, "test");
}

TEST(Mistring, testShrink2)
{
    char buf[256];
    const char str[256] = "   abd 123 544   1d3 &&  @#$  iiol 57123**";
    MiString::shrink(buf, 256, str);
    EXPECT_STREQ(buf, "abd1235441d3&&@#$iiol57123**");
}

TEST(Mistring, testShrink3)
{
    char buf[256];
    memset(buf, '\0', sizeof buf);
    const char str[256] = "  abc  bc a";
    MiString::shrink(buf, 11, str);
    EXPECT_STREQ(buf, "abcbca");
}

TEST(Mistring, testcnStrToStr)
{
    char t[256], s[256];
    strcpy(s, "abd_t_n");
    MiString::cnStrToStr(t, s, '_', 256);
    EXPECT_STREQ(t, "abd\t\n");
}

TEST(Mistring, teststrZcpy)
{
    char t[256], s[256];
    strcpy(s, "hello world!");
    MiString::strZcpy(t, s, 256);
    EXPECT_STREQ(t, "hello world!");
    EXPECT_EQ(strlen(t), 12);

    //test when s == nullptr
    // char t1[256];
    // char *s1 = nullptr;
    // MiString::strZcpy(t1, s1, 256);
    // EXPECT_EQ(strlen(t1), 0);

    //test when s == ""
    char t2[256], s2[256];
    strcpy(s2, "");
    MiString::strZcpy(t2, s2, 256);
    EXPECT_EQ(strlen(t2), 0);
}

TEST(Mistring, testMemNewBlockOnce)
{
    char *s1, *s2, *s3, *s4, *s;
    size_t poolSize;
    s = MiString::MemNewBlockOnce(nullptr, &poolSize, &s1, 10, &s2, 20, &s3, 30, &s4, 40, nullptr);
    EXPECT_NE(s, nullptr);

    poolSize = 4096;
    char buf[4096];
    s = MiString::MemNewBlockOnce(buf, &poolSize, &s1, 10, &s2, 20, &s3, 30, &s4, 40, nullptr);
    EXPECT_NE(s, nullptr);

    poolSize = 8;
    s = MiString::MemNewBlockOnce(buf, &poolSize, &s1, 10, &s2, 20, &s3, 30, &s4, 40, nullptr);
    EXPECT_EQ(s, nullptr);
}

TEST(Mistring, memGetBlockOnce)
{
    char *s;
    int  i;
    char buf[4096];
    char buf_s1[32];

    int  stored = 4800;

    strcpy(buf, "tongji");
    /**
     * The four bytes go where MemGetBlockOnce() takes them from, which is
     * right after the string: buf[7] is not an address an int can be stored
     * at, so they are copied there.
     */
    memcpy(buf + 7, &stored, sizeof(stored));
    s = MiString::MemGetBlockOnce(buf, 4096, buf_s1, -32, (char*)&i, sizeof(int), nullptr);
    EXPECT_NE(s, nullptr);

    //printf("===: %s %d\n", buf_s1, i);
    EXPECT_STREQ("tongji", (char*)buf_s1);
    EXPECT_EQ(4800, i);
}

/**
 * More words than the array holds.
 *
 * num is both "this is how much room there is" and "this is how many were
 * taken", so the second must never be more than the first: writing the word
 * that does not fit wrote a pointer one past the end of the array. The array
 * here is exactly two pointers long and the string holds four words, so what
 * is written past it lands in the stack redzone.
 */
TEST(Mistring, testWordBreakTakesNoMoreThanTheArrayHolds)
{
    char str[256] = "a b c d";
    char* held[2];
    char br[16] = " ";
    int num = 2;

    held[0] = nullptr;
    held[1] = nullptr;

    MiString::WordBreak(str, num, held, br);

    EXPECT_LE(num, 2) << "num is how many were taken, and there was room for 2";
    ASSERT_NE(nullptr, held[0]);
    EXPECT_STREQ("a", held[0]);
    ASSERT_NE(nullptr, held[1]);
    EXPECT_STREQ("b", held[1]);

    // and the same when there is room for one word only
    char str1[256] = "hello world";
    char* one[1];
    int num1 = 1;

    one[0] = nullptr;

    MiString::WordBreak(str1, num1, one, br);

    EXPECT_LE(num1, 1);
    ASSERT_NE(nullptr, one[0]);
    EXPECT_STREQ("hello", one[0]);
}

/**
 * The first block of MemSetBlockOnce stands at the beginning of the pool, and
 * it was the only one whose size was never asked against what the pool holds
 * - the ones after it are, and so is the string branch of the first. What does
 * not fit is answered with nothing, not written past the pool.
 */
TEST(Mistring, memSetBlockOncePutsNothingInAPoolThatIsTooSmall)
{
    char pool[16];
    memset(pool, 0, sizeof(pool));

    char* got = MiString::MemSetBlockOnce(pool, sizeof(pool),
                                          (char*)"0123456789abcdef", 1000,
                                          nullptr);
    EXPECT_EQ(nullptr, got);
}

/**
 * The other half: what does fit is put in, and every block after the first
 * stands where the ones before it end.
 */
TEST(Mistring, memSetBlockOncePutsEachBlockWhereItBelongs)
{
    char pool[64];
    memset(pool, 0, sizeof(pool));

    char* got = MiString::MemSetBlockOnce(pool, sizeof(pool),
                                          (char*)"one", 4,
                                          (char*)"two", 0,
                                          (char*)"three", 6,
                                          nullptr);
    ASSERT_NE(nullptr, got);
    EXPECT_STREQ("one", pool);
    EXPECT_STREQ("two", pool + 4);
    EXPECT_STREQ("three", pool + 8);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
