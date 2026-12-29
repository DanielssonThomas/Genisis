# Campfire expansion plan

> This historical plan covers the Campfire expansion. Its schema 12 notes, checks and open items describe that milestone. See [current issues](https://github.com/DanielssonThomas/Genisis/issues) for live work and [saves and migration](docs/saves.md) for compatibility.

| Order | Owner | Acceptance check |
| --- | --- | --- |
| 1 | Integration | Audit current ownership against AXIOMS.md. Preserve existing edits and read legacy saves. |
| 2A | Setup | Discover usable providers before setup, handle offline failure, verify Hermes availability, edit a single roster member and confirm identity, stats and provider at spawn. |
| 2B | Interface | Check colored decisions, retained dialogue and reply links. Open, page and close a long thought without clipping. |
| 2C | Knowledge | Hover a branch for individual owners. Verify tools, storage, joint discovery, construction costs and exclusion of a third settler. Exercise farming and spoilage where implemented. |
| 2D | Wilderness | Explore from camp and reload. Test fleeing, armed and unarmed encounters, pause, recovery, voluntary aid and trapping. Defer settler deaths and grief. |
| 3 | Integration | Run portable checks, Unreal build and source UI tour. Record evidence and gaps before claiming conformance. |

The parallel tracks share one save revision. Keep simulation state authoritative and render it through existing views. Prioritize playable core paths over optional facilities.

## Integration review

- AX-01 to AX-03. Compared the local policy with the pinned Git object. Recipe definitions own branch names, progression and tool requirements. Journal owns schema 12 and maps older skill indexes. Grove and the Chronicle use one character palette.
- AX-04 to AX-06. Tools/Check.ps1 passed including wildlife, old schema, collaboration and soak checks. Replay compiled without a supplied tape. GenisisEditor built and the 1280 × 800 UI tour rendered setup, thoughts, chat, knowledge, fog and a bear encounter. Startup logged 16 provider entries. The Hermes 4B model returned a structured action. Other weights and mixed-provider games remain unverified.
- AX-07 to AX-09. Setup, knowledge and wilderness were delegated separately. Integration review caught premature setup rendering, solo progression failure and a redundant cabin restriction. AGENTS.md maps future work to owners and validation. Historical Evidence and the prior packaged build describe earlier states.
- Open work. Test full interactive editing and reload with real model overrides. Profile repeated Hermes loads and fog rendering in larger worlds. Separate farm buildings and additional weapon classes remain future work. This scoped review does not certify every repository artifact.
