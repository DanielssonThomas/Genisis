# Craft 3D handover · Genisis 3.1

[General lessons](#general-lessons) · [Genisis implementation](#genisis-implementation) · [Failure and recovery index](#failure-and-recovery-index) · [Review evidence](#review-evidence)

Independent review pending. This is a project handover. The installed skill and plugin are unchanged.

## General lessons

* Pair a quiet speaker and an outgoing speaker on the same intention. Judge the turn with the text hidden. Inspect the listener through the handoff, including the still frames. Time the second hand separately. Keep the head response independent when a hand is occupied.
* Evaluate a held pose in context. A clip with an authored entrance and exit can lose its important silhouette under a second bell-shaped weight. Gate the ends, preserve the middle and inspect the near and far arm in profile.
* Check a one-shot lift at the point where it hands off to the carry loop. Compare final wrist positions against the loop entry, not against the lift's own first frame. A long endpoint displacement is expected for a non-looping action.
* Verify an interaction with the actual grip origin, visible edge and receiving surface. Local joint measurements help locate a fault. A skin seam ratio, contact proxy or clear projected silhouette alone cannot establish volume or contact.
* Keep the original bind immutable when only new actions are needed. Reopen the working scene, test wardrobe variants, import animation only, then inspect the cooked game. A rest-pose match cannot show a cloth intersection mid-gesture.

## Genisis implementation

Base `1a239b7`, runtime `3600576`. [Editing guide](../Art/Motion/README.md#milestone-31) · [poses](../Art/Motion/dialogue.py) · [handling](../Art/Motion/handling.py) · [phrase selection](../Source/Genisis/Motion/Phrasing.h) · [mask and grips](../Source/Genisis/Motion/Settler.inl).

Blender 5.3.1, original 17-bone Mara rig, centimetres, +X forward, +Z up. Legacy FBX animation-only export to Unreal 5.7.4 at 30 fps. Use one explicit action slot at a time. Dialogue and Handling use separate editable scenes. No M1, M3 gait or animal rebake. The dot eyes, brows and fingers have no independent performance controls. Only use head, chest, arm and posture cues here.

## Failure and recovery index

| ID | Trigger and observation | Resolution and evidence |
| --- | --- | --- |
| M31-01 | A proposal quoting “Really?” selected disbelief. The old resolver checked folded speech before the job. | Structured fields first. [Red log](../Saved/Expression/Red.log) and [fixture](../Tools/MotionTest.cpp). Speech hints remain fallible on unstructured lines. |
| M31-02 | The broader offer could read as almost no movement from the side in [prototype 17](../Saved/Lake/Proto17.mp4) around 4.3 s. | Give the outgoing speaker a forward indication or offer. Compare [final 17](../Saved/Lake/After17.mp4). Do not change the shoulders. |
| M31-03 | A tool owner chopped dropped inventory. A sustained bend restarted on grant in the baseline. | Distinguish dropped slots from standing timber and keep a single lift phase across the grant. [Red](../Saved/Expression/WorkRed.log), [old](../Saved/Lake/Before18.mp4) and [new](../Saved/Lake/After18.mp4), frames 54–96. Stock and held representations differ in size. |
| M31-04 | [First Drive](../Saved/Lake/WorkProto18.mp4) put the edge about 4.6 cm inside a nominal 12 cm cylinder at peak. | Derive the stance from the edge and post, cap the approach adjustment. [Final](../Saved/Lake/After18.mp4), frames 218–233. Estimated penetration under 1 cm on this sample. The actual faceted post, rock and tree are separate visual checks. |
| M31-05 | The roof hides the hands of the [generated builder](../Saved/Lake/AfterCamp.mp4). | Keep the ordinary view as evidence of the limitation. See [tool study](../Saved/Lake/After7.mp4) at 6–9 s for the unobstructed action. No change to building visibility or camera rules. |

## Review evidence

[Paired viewer](../Saved/Lake/Expression.html) · [film](../Saved/Lake/Genisis-M31.mp4) · [measurements and recovery](Expression-3.1.md) · [shoulder exposure](../Saved/Expression/Tools.log) · [alternate skins](../Saved/Expression/ToolsWardrobe.log) · [group](../Saved/Lake/AfterFieldRun.mp4).

Retain the original protected checks and the negative wildlife fixture. Use a separate worktree at the previous checkpoint if a later variant regresses. Axiom evidence establishes tested conditions. The owner's visual decision is still required.
