/*
 * Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/**
 * The room a service hands objects out of, and an object nobody asks about any
 * more.
 *
 * What an object handed out over a channel is answered from is a worker of the
 * pool that answers for exported objects, and there are a hundred of them
 * (ComoConfig::MAX_SIZE_WorkerList) - one place each. The place is given back
 * when the caller says it is through with the object, with Object_Release. A
 * caller that never says - because it dropped the proxy, or because it went
 * away - leaves the place taken, and a hundred such callers leave the service
 * unable to hand out another object for the rest of its life: from then on
 * every StartListening() fails, every object handed out comes back empty, and
 * nothing gives any of it back.
 *
 * This is its own binary and not one more case among the others, because what
 * it does is fill the pool: a pool left filled, or one whose oldest worker was
 * given up in the making of room, takes with it the thing every other case
 * begins by putting up.
 */

#include "como.util.CStringTokenizer.h"
#include "como.util.IStringTokenizer.h"
#include <comoapi.h>
#include <comorpc.h>
#include <comosp.h>
#include <gtest/gtest.h>

#include <unistd.h>
#include <ComoConfig.h>

#include <string>

using namespace como;
using como::util::CStringTokenizer;
using como::util::IID_IStringTokenizer;
using como::util::IStringTokenizer;

namespace {

/** An endpoint of this process' own: nothing has to answer on it for what is
 * asked here, which is only whether there is room to hand an object out. */
static const std::string ENDPOINT { "tcp://127.0.0.1:8085" };

/**
 * Handing an object over: what puts up the stub and the worker that stands for
 * it, see CoCreateStub(). Says whether there was room for one.
 */
Boolean HandAnObjectOut()
{
    AutoPtr<IStringTokenizer> object;
    ECode ec = CStringTokenizer::New(String("a b c"), String(" "), false,
                            IID_IStringTokenizer, (IInterface**)&object);
    if (FAILED(ec) || (nullptr == object)) {
        Logger::E("HandAnObjectOut", "no object to hand out, ec: 0x%X", ec);
        return false;
    }

    AutoPtr<IInterfacePack> pack;
    ec = CoMarshalInterface(object, RPCType::Remote, pack);
    if (FAILED(ec) || (nullptr == pack)) {
        return false;
    }
    return true;
}

} // namespace

TEST(ZeroMQWorkerList, AnObjectNobodyHasAskedForGivesItsPlaceBack)
{
    /**
     * Both are given back: the wait, because thirty seconds is too long to sit
     * for, and the size of the pool, because what this case does is fill it.
     * Thirty-two is enough to come up against the limit.
     */
    Long savedExpires = ComoConfig::TPZA_TASK_EXPIRES;
    int savedMax = ComoConfig::MAX_SIZE_WorkerList;
    ComoConfig::TPZA_TASK_EXPIRES = 1000000000LL;    // ns, 1s
    ComoConfig::MAX_SIZE_WorkerList = 32;

    std::string taken = ComoConfig::AddZeroMQEndpoint(std::string("localhost"),
                                                    std::string(ENDPOINT));
    ASSERT_EQ(std::string("localhost"), taken);

    /**
     * As many objects as the pool has places, and then some: what is wanted is
     * to come up against the limit, because the question is what happens once
     * it is reached.
     */
    int made = 0;
    Boolean refused = false;
    for (int i = 0;  i < ComoConfig::MAX_SIZE_WorkerList + 8;  i++) {
        if (HandAnObjectOut()) {
            made++;
        }
        else {
            refused = true;
            break;
        }
    }

    printf("%d objects were handed out and then one was refused\n", made);
    fflush(stdout);

    EXPECT_TRUE(refused) << "every object was accepted, " << made << " of them:"
                         << " the limit was not reached, so nothing here asks"
                         << " what happens at it";
    ASSERT_GT(made, 0) << "not one object could be handed out: nothing here to"
                       << " hand one out from";

    /** Long enough for what nobody is asking about to have gone quiet. */
    usleep((useconds_t)(ComoConfig::TPZA_TASK_EXPIRES * 3 / 2 / 1000));

    Boolean roomAgain = HandAnObjectOut();

    ComoConfig::TPZA_TASK_EXPIRES = savedExpires;
    ComoConfig::MAX_SIZE_WorkerList = savedMax;

    EXPECT_TRUE(roomAgain) << "the place of an object nobody has asked for was"
                           << " not taken back: out of a hundred places, a"
                           << " caller that let go of an object without saying"
                           << " so has taken away the giving out of objects for"
                           << " good";
}
