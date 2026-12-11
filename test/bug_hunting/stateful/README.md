# stateful — after a story has been told, is the container still where it ought to be

## 1. It asks a question the other probes cannot reach

The probes on the same level (`collections`, `core`, `nio`…) all ask about "this one call", and `libcoreargs` asks about "every parameter at its worst value". They are all sound, and each has a blind spot of its own: **a container is not only "each call answers correctly by itself"; it is the state those calls leave behind**. And a mistake inside a container is often visible only inside one particular story — insert at the end first, then delete a value of which there are two inside, then ask an index that was right before the previous step and is already wrong now.

So what is done here is this: a random story is told to a container (hundreds to thousands of steps), and beside it sits a model of "what it ought to be now" (`std::vector` / `std::map`). **After every step** the two are asked once whether they still say the same thing. It is not one question asked only after the story is finished — a state that went wrong and happened to walk back is wrong just the same, and for one that went wrong and did not walk back, catching it one step earlier means knowing one step earlier which step did it.

## 2. Criterion: check at every step, rather than once at the end

What is compared after each step (leave any one of these out, and this probe ran for nothing):

| Question | Criterion |
|---|---|
| How many there are | `GetSize` == the size of the model |
| Whether it is empty | `IsEmpty` == whether the model is empty |
| What the i-th one is | `Get(i)` == the i-th of the model, every one from start to end |
| Whether some value is present, and at which place | `Contains` / `IndexOf` / `LastIndexOf` == the model |
| Which keys it has (map) | the count from `GetKeySet`, and the keys walked out one by one |
| Empty slots and empty values | "this key is absent" and "this key is present, and there is nothing under it" must be kept apart |

The last one is the easiest to mix together: these two kinds of "nothing there" are the same answer as far as `Get` is concerned (an empty object), and only `ContainsKey` can separate them. So it uses `ContainsKey` to judge "whether it is there", and `Get` to judge "what it is".

## 3. What the story does

Lists (ArrayList, Vector):

* Append / insert at an index / change an index / delete an index / delete a value;
* Indices **deliberately** taken from outside: `-1`, `size+1`, and the minimum and the maximum of `Integer` — these must be refused, and after the refusal not a single thing is allowed to move;
* Cut a slice out (`SubList`), with both ends likewise deliberately reversed, and out of range;
* Walk once (the iterator): each one exactly once, in the same order, **and it does stop** (a walk that does not finish is wanted by nobody);
* Add itself to itself (`AddAll(itself)`): reading and writing at the same time, either it finishes and the contents are exactly two copies, or it is refused;
* Put in an element that is "nothing at all": that is an element too, and it is a different matter from "this position is not in the table".

Maps (HashMap, TreeMap):

* Put the same key repeatedly (overwrite), `PutIfAbsent`, delete a key, get a value, `ContainsKey` / `ContainsValue`;
* Put a value that is "nothing at all": the key is present, and there is nothing under it;
* Put a key that is "nothing at all": HashMap accepts one (the same as Java), and TreeMap refuses (0x80010102) — both are answers that can be used, and a half-acceptance is not allowed;
* Walk the key set once.

One further case talks only about `Vector::SetSize`: a negative number, and a number up against the upper bound of `Integer`, are refused; shrinking leaves the first few; what growing fills in are empty slots; after it is brought back to zero, asking any one of them is refused.

## 4. How to run

```bash
cd "$OUT_PATH" && make -j16 testBugHuntStateful
cd test/bug_hunting/stateful
export LD_LIBRARY_PATH="$OUT_PATH:$OUT_PATH/system:$BIN_PATH"

./testBugHuntStateful                          # about 1 second
STATEFUL_SEED=90210 ./testBugHuntStateful      # tell that one specified story
STATEFUL_SEED=90210 STATEFUL_STEPS=20000 ./testBugHuntStateful   # tell a longer one
```

The seed is printed on stdout (`STATEFUL_SEED=…`), so any finding can be taken out again from the seed — this is not "a random wander"; it is "reproducible randomness". The default seed is `20261004`, and the default is 3000 steps.

## 5. What it found

* **Five scalar overloads of `CoreUtils::Unbox()` read a null pointer.** In the same file, `Unbox(ICharSequence*)` and `Unbox(IArray*)` both ask "is there something", and only these five, `Char / Boolean / Integer / Long / Double`, read as soon as they receive it. So "the container was given an element that is nothing at all" → walk once → `Unbox(nullptr)` → SIGSEGV. The fix matches those two overloads: if there is nothing, answer with the value "nothing at all". The regression case is `CoreUtilsUnbox.NothingHandedOverIsAnsweredWithNothing` in `test/bug_hunting/core`; before the change it is SIGSEGV (rc=139), and after the change all 43 cases pass.
* Beyond that: ArrayList / Vector / HashMap / TreeMap, across stories of 7 seeds × 2500 steps, match at every step — slices, walks, adding to self, empty keys and empty values, overwrite and `PutIfAbsent`. No second place was found.

## 6. Places it does not cover (people who use it need to know)

* **Only these four have been told a story**: LinkedList, Stack, HashSet, Hashtable, and TreeSet have not had one told yet, not one of them;
* **No concurrency**: the story is told on a single thread. A container under more than one thread is another kind of problem (see also `concurrency/`);
* **No RPC**: the containers here are all local objects. Serialization and deserialization at the proxy/stub layer are in `rpcproto/`;
* **The model is written "according to Java's semantics"**, and two places have already been checked against COMO's actual answers (an empty key, and `PutIfAbsent` meeting an empty value). When an inconsistency is found, first ask "was the model written wrong, or is the implementation wrong", and do not change the criterion outright.
