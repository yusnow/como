//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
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

#include "como.core.CString.h"
#include "como.core.CStringBuffer.h"
#include "como.core.ICharSequence.h"
#include "como.core.IStringBuffer.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <initializer_list>
#include <limits.h>
#include <string.h>

using namespace como;
using namespace como::core;

static AutoPtr<IStringBuffer> NewStringBuffer()
{
    AutoPtr<IStringBuffer> sb;
    ECode ec = CStringBuffer::New(IID_IStringBuffer, (IInterface**)&sb);
    EXPECT_EQ(NOERROR, ec);
    return sb;
}

/** The text a string buffer holds. */
static String TextOf(
    /* [in] */ IStringBuffer* sb)
{
    String str;
    EXPECT_EQ(NOERROR, sb->ToString(str));
    return str;
}

static Integer LengthOf(
    /* [in] */ IStringBuffer* sb)
{
    Integer length = -1;
    EXPECT_EQ(NOERROR, sb->GetLength(length));
    return length;
}

/**
 * CStringBuffer is created through the factory the code generator
 * emits for the coclass, and it starts out empty.
 */
TEST(StringBufferTest, TestIsRegisteredAsStringBuffer)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(0, LengthOf(sb));
    EXPECT_STREQ("", TextOf(sb).string());
}

/**
 * Every constructor of the contract: the empty one, the one that
 * reserves a capacity, and the two that start out with a text.
 */
TEST(StringBufferTest, TestEveryConstructor)
{
    AutoPtr<IStringBuffer> plain;
    EXPECT_EQ(NOERROR, CStringBuffer::New(IID_IStringBuffer,
            (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());
    EXPECT_EQ(0, LengthOf(plain));

    AutoPtr<IStringBuffer> sized;
    EXPECT_EQ(NOERROR, CStringBuffer::New(64, IID_IStringBuffer,
            (IInterface**)&sized));
    ASSERT_NE(nullptr, sized.Get());
    EXPECT_EQ(0, LengthOf(sized));

    Integer capacity = 0;
    EXPECT_EQ(NOERROR, sized->GetCapacity(capacity));
    EXPECT_GE(capacity, 0);

    AutoPtr<IStringBuffer> fromString;
    EXPECT_EQ(NOERROR, CStringBuffer::New(String("como"), IID_IStringBuffer,
            (IInterface**)&fromString));
    ASSERT_NE(nullptr, fromString.Get());
    EXPECT_EQ(4, LengthOf(fromString));
    EXPECT_STREQ("como", TextOf(fromString).string());

    AutoPtr<ICharSequence> csq;
    EXPECT_EQ(NOERROR, CString::New(String("como"), IID_ICharSequence,
            (IInterface**)&csq));
    ASSERT_NE(nullptr, csq.Get());

    AutoPtr<IStringBuffer> fromSequence;
    EXPECT_EQ(NOERROR, CStringBuffer::New(csq, IID_IStringBuffer,
            (IInterface**)&fromSequence));
    ASSERT_NE(nullptr, fromSequence.Get());
    EXPECT_STREQ("como", TextOf(fromSequence).string());
}

/**
 * A buffer grows as it is appended to, whatever the type of what is
 * appended.
 */
TEST(StringBufferTest, TestAppend)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(NOERROR, sb->Append(String("como")));
    EXPECT_EQ(4, LengthOf(sb));

    EXPECT_EQ(NOERROR, sb->Append(String(" is ")));
    EXPECT_EQ(NOERROR, sb->Append((Char)'a'));
    EXPECT_EQ(NOERROR, sb->Append((Boolean)true));
    EXPECT_EQ(NOERROR, sb->Append((Integer)42));
    EXPECT_EQ(NOERROR, sb->Append((Long)7LL));
    EXPECT_EQ(16, LengthOf(sb));
    EXPECT_STREQ("como is atrue427", TextOf(sb).string());

    // the same text can be appended twice, the buffer holds both
    EXPECT_EQ(NOERROR, sb->Append(String("-como")));
    EXPECT_EQ(21, LengthOf(sb));
    EXPECT_STREQ("como is atrue427-como", TextOf(sb).string());
}

/**
 * A buffer can be changed in the middle: what is inserted pushes the
 * rest to the right, and a deleted char closes the gap.
 */
TEST(StringBufferTest, TestInsertAndDeleteCharAt)
{
    AutoPtr<IStringBuffer> sb;
    ASSERT_EQ(NOERROR, CStringBuffer::New(String("como"), IID_IStringBuffer,
            (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());

    EXPECT_EQ(NOERROR, sb->Insert(0, String("The ")));
    EXPECT_STREQ("The como", TextOf(sb).string());

    EXPECT_EQ(NOERROR, sb->Insert(8, (Char)'!'));
    EXPECT_STREQ("The como!", TextOf(sb).string());
    EXPECT_EQ(9, LengthOf(sb));

    EXPECT_EQ(NOERROR, sb->DeleteCharAt(0));
    EXPECT_STREQ("he como!", TextOf(sb).string());
    EXPECT_EQ(8, LengthOf(sb));
}

/**
 * The text of a buffer is readable and writable one char at a time.
 */
TEST(StringBufferTest, TestGetCharAtAndSetCharAt)
{
    AutoPtr<IStringBuffer> sb;
    ASSERT_EQ(NOERROR, CStringBuffer::New(String("abcdef"), IID_IStringBuffer,
            (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());

    Char c = 0;
    EXPECT_EQ(NOERROR, sb->GetCharAt(0, c));
    EXPECT_EQ((Integer)'a', (Integer)c);

    EXPECT_EQ(NOERROR, sb->GetCharAt(5, c));
    EXPECT_EQ((Integer)'f', (Integer)c);

    EXPECT_EQ(NOERROR, sb->SetCharAt(0, (Char)'x'));
    EXPECT_STREQ("xbcdef", TextOf(sb).string());

    EXPECT_EQ(NOERROR, sb->GetCharAt(0, c));
    EXPECT_EQ((Integer)'x', (Integer)c);

    // an index outside of the text is a bug of the caller
    EXPECT_NE(NOERROR, sb->GetCharAt(-1, c));
    EXPECT_NE(NOERROR, sb->GetCharAt(6, c));
}

/**
 * The text of a buffer is searchable from both of its ends, and a text
 * that is not in it is answered with -1.
 */
TEST(StringBufferTest, TestIndexOf)
{
    AutoPtr<IStringBuffer> sb;
    ASSERT_EQ(NOERROR, CStringBuffer::New(String("como como"),
            IID_IStringBuffer, (IInterface**)&sb));
    ASSERT_NE(nullptr, sb.Get());

    Integer idx = -1;
    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), idx));
    EXPECT_EQ(0, idx);

    EXPECT_EQ(NOERROR, sb->IndexOf(String("java"), idx));
    EXPECT_EQ(-1, idx);

    // a search may start at the index a client gives
    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), 1, idx));
    EXPECT_EQ(5, idx);

    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), 5, idx));
    EXPECT_EQ(5, idx);

    EXPECT_EQ(NOERROR, sb->IndexOf(String("como"), 6, idx));
    EXPECT_EQ(-1, idx);

    // and the text is searchable from its end, too
    EXPECT_EQ(NOERROR, sb->LastIndexOf(String("como"), idx));
    EXPECT_EQ(5, idx);

    EXPECT_EQ(NOERROR, sb->LastIndexOf(String("como"), 4, idx));
    EXPECT_EQ(0, idx);

    EXPECT_EQ(NOERROR, sb->LastIndexOf(String("java"), idx));
    EXPECT_EQ(-1, idx);
}

/**
 * The capacity is what the buffer has room for: a client can ask for
 * more room, and can give the unused room back.
 */
TEST(StringBufferTest, TestCapacity)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());

    Integer capacity = 0;
    EXPECT_EQ(NOERROR, sb->GetCapacity(capacity));
    EXPECT_GE(capacity, 16);

    EXPECT_EQ(NOERROR, sb->EnsureCapacity(128));
    EXPECT_EQ(NOERROR, sb->GetCapacity(capacity));
    EXPECT_GE(capacity, 128);

    EXPECT_EQ(NOERROR, sb->Append(String("como")));
    EXPECT_EQ(NOERROR, sb->TrimToSize());
    EXPECT_EQ(NOERROR, sb->GetCapacity(capacity));
    EXPECT_GE(capacity, 4);
    EXPECT_LE(capacity, 128);

    // the text is what it was, whatever the room around it is
    EXPECT_STREQ("como", TextOf(sb).string());
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
/**
 * A length nobody could hold.
 *
 * A character of this buffer is one place in its length and three bytes in
 * its memory. Given a new length of seven characters, SetLength works out
 * in an Integer how many bytes that asks for: three already there, plus
 * six characters still to be filled, is nine, which is fine. Given a new
 * length at the top of what an Integer holds it is not fine - three bytes
 * plus two billion characters is over what an Integer holds, and what
 * comes out of that addition is a negative number. EnsureCapacityInternal
 * is then asked whether a negative request is more than the buffer has;
 * it is not, so no room is made and nothing is answered, and the memset
 * that follows begins inside the buffer and writes two billion bytes past
 * its end.
 *
 * Nothing in the metadata says a length like that cannot be given.
 */
TEST(StringBufferTest, ALengthNobodyCouldHoldIsRefusedRatherThanWritten)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    ASSERT_EQ(NOERROR, sb->Append(String("中")));
    EXPECT_STREQ("中", TextOf(sb).string());

    Integer length = -1;
    EXPECT_EQ(NOERROR, sb->GetLength(length));
    ASSERT_EQ(1, length);

    ECode ec = sb->SetLength(INT_MAX);
    EXPECT_TRUE(FAILED(ec)) << "a length of " << INT_MAX
                            << " characters was said to have been set";

    /**
     * Refused, and nothing else: whatever there was is still there, and the
     * buffer still answers what it is asked.
     */
    EXPECT_STREQ("中", TextOf(sb).string());

    length = -1;
    EXPECT_EQ(NOERROR, sb->GetLength(length));
    EXPECT_EQ(1, length);
}

TEST(StringBufferTest, ALengthUnderNothingIsRefusedAndChangesNothing)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    ASSERT_EQ(NOERROR, sb->Append(String("中")));

    EXPECT_TRUE(FAILED(sb->SetLength(-1)));
    EXPECT_TRUE(FAILED(sb->SetLength(INT_MIN)));
    EXPECT_STREQ("中", TextOf(sb).string());
}

TEST(StringBufferTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CStringBuffer, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CStringBuffer", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    EXPECT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    Boolean found = false;
    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        if (strcmp(interfaceName.string(), "IStringBuffer") == 0) {
            found = true;
        }
    }
    EXPECT_TRUE(found);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//--------------------------------------------------------------------------
// The same bookkeeping the builder was found to get wrong (round 66): a
// StringBuffer is an AbstractStringBuilder behind a lock, so it went the
// same way. The expectations are what Java answers for the same calls.
//--------------------------------------------------------------------------

static Array<Char> BufCharsOf(
    /* [in] */ std::initializer_list<Char> chars)
{
    Array<Char> array((Integer)chars.size());
    Integer i = 0;
    for (Char c : chars) {
        array[i++] = c;
    }
    return array;
}

static void BufExpectChars(
    /* [in] */ IStringBuffer* sb,
    /* [in] */ const Array<Char>& expected)
{
    Integer length = -1;
    ASSERT_EQ(NOERROR, sb->GetLength(length));
    ASSERT_EQ((Integer)expected.GetLength(), length);

    for (Integer i = 0;  i < expected.GetLength();  i++) {
        Char c = (Char)0xFFFF;
        ASSERT_EQ(NOERROR, sb->GetCharAt(i, c)) << "index " << i;
        EXPECT_EQ((Integer)expected[i], (Integer)c) << "index " << i;
    }
}

TEST(StringBufferTest, ASetCharacterLeavesTheTextAroundItWhole)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    ASSERT_EQ(NOERROR, sb->Append((Char)'a'));
    ASSERT_EQ(NOERROR, sb->Append((Char)0x4E2D));
    ASSERT_EQ(NOERROR, sb->Append((Char)'b'));

    EXPECT_EQ(NOERROR, sb->SetCharAt(0, (Char)0x4E2D));
    BufExpectChars(sb, BufCharsOf({ (Char)0x4E2D, (Char)0x4E2D, (Char)'b' }));
    EXPECT_EQ(NOERROR, sb->Append((Char)'z'));
    BufExpectChars(sb, BufCharsOf({ (Char)0x4E2D, (Char)0x4E2D, (Char)'b', (Char)'z' }));
}

TEST(StringBufferTest, PuttingInAStringThatIsNotTherePutsInWhatItStandsFor)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    ASSERT_EQ(NOERROR, sb->Append((Char)'a'));
    ASSERT_EQ(NOERROR, sb->Append((Char)'b'));

    String nothing;
    ASSERT_TRUE(nothing.IsNull());
    EXPECT_EQ(NOERROR, sb->Insert(0, nothing));
    BufExpectChars(sb, BufCharsOf({ (Char)'n', (Char)'u', (Char)'l', (Char)'l',
                                    (Char)'a', (Char)'b' }));
}

TEST(StringBufferTest, NULsTheTextGrewByAreCharactersOfIt)
{
    AutoPtr<IStringBuffer> sb = NewStringBuffer();
    ASSERT_NE(nullptr, sb.Get());
    ASSERT_EQ(NOERROR, sb->Append((Char)'a'));
    ASSERT_EQ(NOERROR, sb->Append((Char)'b'));
    ASSERT_EQ(NOERROR, sb->SetLength(4));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)0, (Char)0 }));

    ASSERT_EQ(NOERROR, sb->Insert(3, String("X")));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)0, (Char)'X', (Char)0 }));

    /* "ab\0X\0" shortened to four characters is "ab\0X". */
    ASSERT_EQ(NOERROR, sb->SetLength(4));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)0, (Char)'X' }));

    ASSERT_EQ(NOERROR, sb->Replace(2, 3, String("X")));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)'X', (Char)'X' }));

    ASSERT_EQ(NOERROR, sb->DeleteCharAt(2));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)'X' }));

    EXPECT_EQ(como::core::E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION, sb->DeleteCharAt(3));
    BufExpectChars(sb, BufCharsOf({ (Char)'a', (Char)'b', (Char)'X' }));
}
