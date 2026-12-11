# rpcStress: an RPC stress test that can keep running

One binary, two roles, used to run a scene of "many services, many callers" for several tens of minutes:

```
rpcStress --mode=service --port=N --name=NAME [--alias=NAME]
rpcStress --mode=client --seed=S --duration=SEC --services=a,b,c
          [--threads=MIN,MAX] [--delay=MINUS,MAXUS] [--only=N]
          [--churn=0|1] [--release=0|1]
```

* `--mode=service` stands `CService` up with a port of its own and a name of its own, and answers whatever comes. Many of them can be started at the same time, so there is more than one peer in front of the caller.
* `--mode=client` keeps hitting. Whom to hit, which method to call, what parameters to pass, how many callers hit together, how long to rest between two calls, and when to switch to another peer — all of it is decided by one seed, and the seed is printed (`STRESS-SEED`), so the round that was run can be run again as it was.

## Why it is called rpcStress and not test*

`tools/runAllTests.sh` collects binaries by `-name 'test*'`. Something that has to run for twenty minutes cannot enter the suite — once inside, it would only be reported as TIMEOUT. So it is `rpcStress`, and after it is built it is driven by hand.

## How to run

The directory is registered only in a tree where `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable`. Confirm first that the environment variable is set:

```
source build/envsetup.sh
como_linux_x64                              # or como_linux_x64_aubsan
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
cd $OUT_PATH && cmake . && make -j16 rpcStress
```

When running, servicemanager has to be there first, then the services are started, and the client is started last:

```
setsid nohup $OUT_PATH/servicemanager/exe/linux/servicemanager &
$OUT/test/runtime/rpc/stressRpc/rpcStress --mode=service --port=8091 --name=ServiceA &
$OUT/test/runtime/rpc/stressRpc/rpcStress --mode=service --port=8092 --name=ServiceB &
$OUT/test/runtime/rpc/stressRpc/rpcStress --mode=client --seed=1 \
      --duration=600 --services=ServiceA,ServiceB --threads=2,8
```

## What to look at

* `STRESS-ANOMALY` — the answer is not the one that was asked (the echo is not an echo, the array that came back reversed is not reversed, and an illegal enumeration value was actually accepted). This is **what has to be chased**, and it carries the seed and the thread.
* `STRESS-ECODE` — a histogram of the ECodes of calls that did not land. A peer that is gone does not count as an anomaly; it only counts as "this one did not land".
* `STRESS-TICK` — one line every 10 seconds: the call count, the calls per second, how many peers are still in hand, and how many of those are already gone.
* `STRESS-DONE` — the close: the call count, the number of objects that were created, the peer count and how many of them are already gone.

What is to be measured is not the throughput. It is "is the answer the one that was asked" and "if it keeps running for a long time, does a situation appear in which it cannot answer".
