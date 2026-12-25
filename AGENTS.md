# Genisis development contract

Read [Axiom Core v2](AXIOMS.md), pinned from d15781e31eddd539d9e4401082613640931a6444 in README.md. Apply AX-01 through AX-09 to planning, implementation and delegation.

1. Before editing, identify the requested player outcome, existing owner, save and offline impact, and a test that would expose failure. Preserve unrelated work.
2. Keep rules and progression in the portable simulation, serialization in Journal and Storage, provider behavior in the decision layer, rendering in Grove and interactions in StormView and UI. Derive displays from those rules. Keep independent systems in named modules.
3. Give delegates the revision, requirements, boundaries and checks. Review their integrated changes. Update README controls and extend the relevant Tools fixture when behavior changes.
4. Run Tools/Check.ps1 and build GenisisEditor for shared changes. Exercise affected flows in a fresh source build, including offline play and save reload when relevant. Report passed, failed, blocked and untested behavior separately. Existing packages and historical captures cannot verify new code.
