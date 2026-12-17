# Dev256 conversation scheduling

## Gameplay change

An observer can start another conversation synchronously when it receives
Action_Complete. The original ConversationMgrClass::Think loop counts
entries once, then decrements that count when removing a finished entry.
The previous port retained a reference across callbacks and located the
finished entry by identity, but it recomputed the loop count from the
live list. This let a newly appended entry advance one frame too soon.

The reentrant patch now retains the local reference and identity check.
It decrements the original count for a normal removal, clamps to the live
list size and ends the pass when a reset has discarded the guarded entry.
The key dialogue preemption path is unchanged.

In original Code/Scripts/Mission01.cpp near line 11565, the intro
completion adds the prisoner objective and starts the objectives tutorial
conversation. This is an authored example of the callback pattern. The
tests below cover dispatch and timing with synthetic definitions. They
do not establish in-game timing or M01 completion.

## Reproduction

An empty conversation with a null orator progresses through waiting,
talking and finished. The new tests use the real manager and a script
observer. Both builds used the same probe object in the isolated comparison.

| Callback | At start | End of callback frame | Next frame |
| --- | --- | --- | --- |
| Dev255 ordinary | Waiting | Talking | Finished |
| Dev256 ordinary | Waiting | Waiting | Talking |
| Both with synchronous reset | Waiting | Waiting | Talking |

The original eight cases still check key priority, survival and list
ownership. The two new cases also require exactly one callback. See
`build/dev255-ci/next/before.log` and `check.log` in the same directory.

## Source identity

Reversing the later preemption patch against dev255 reproduced the
existing preimage digest. The same operation on the isolated correction
provided the revised digest. Full staging applied 645 ordered patches
and reproduced the tested manager byte for byte. The incremental merge
changed one combat file. Candidate inputs and host evidence are under
`build/dev256-ci/`.

The 74 ASan/UBSan probes with leak detection, 1,690 Python contracts
and 583 canonical tests passed. All 697 ARM steps completed. The build
mapped 685 inputs including 635 original units with zero unmapped staged
inputs. The 18 manifest entries and 16 diagnostic files verified. The
installed Vita3K SELF matched the VPK. No launch or physical deployment.
The integrated host log is retained from dev211.
