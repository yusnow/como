# rpcStress：可持续跑的 RPC 压测

一个二进制、两种角色，用来把一个「很多服务、很多调用者」的场面跑上几十分钟：

```
rpcStress --mode=service --port=N --name=NAME [--alias=NAME]
rpcStress --mode=client --seed=S --duration=SEC --services=a,b,c
          [--threads=MIN,MAX] [--delay=MINUS,MAXUS] [--only=N]
          [--churn=0|1] [--release=0|1]
```

* `--mode=service` 用一个自己的端口、自己的名字把 `CService` 立起来，来什么答什么。
  同时可以起很多个，于是调用者面前不止一个 peer。
* `--mode=client` 一直打。打谁、调哪个方法、传什么参数、几个调用者一起打、两次调用之间
  歇多久、什么时候换一个 peer —— 全由一个种子决定，而种子会打印出来（`STRESS-SEED`），
  所以跑过的那一轮可以原样再跑一遍。

## 为什么叫 rpcStress 而不叫 test*

`tools/runAllTests.sh` 是按 `-name 'test*'` 收集二进制的，一个要跑二十分钟的东西
不能进套件 —— 进去就只会被报成 TIMEOUT。所以它是 `rpcStress`，建好之后手工驱动。

## 怎么跑

目录只在 `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable` 的树里登记，先确认环境变量带上了：

```
source build/envsetup.sh
como_linux_x64                              # 或 como_linux_x64_aubsan
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
cd $OUT_PATH && cmake . && make -j16 rpcStress
```

跑的时候要先有 servicemanager，再起服务，最后起客户端：

```
setsid nohup $OUT_PATH/servicemanager/exe/linux/servicemanager &
$OUT/test/runtime/rpc/stressRpc/rpcStress --mode=service --port=8091 --name=ServiceA &
$OUT/test/runtime/rpc/stressRpc/rpcStress --mode=service --port=8092 --name=ServiceB &
$OUT/test/runtime/rpc/stressRpc/rpcStress --mode=client --seed=1 \
      --duration=600 --services=ServiceA,ServiceB --threads=2,8
```

## 看什么

* `STRESS-ANOMALY` —— 答的不是问的那个（回声不是回声、反转回来的数组不是反的、
  不合法的枚举值居然被收下）。这是**要追的东西**，它会带上种子和线程。
* `STRESS-ECODE` —— 调用没打成的 ECode 直方图。peer 不在了不算异常，只算「这次没打成」。
* `STRESS-TICK` —— 每 10 秒一行：调用数、每秒调用数、手上还有几个 peer、其中几个已经不在。
* `STRESS-DONE` —— 收尾：调用数、建过的对象数、peer 数与其中已经不在的。

要测的不是吞吐，是「答的是不是问的」和「长时间跑下去会不会出现答不上来的局面」。
