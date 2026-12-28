# Pack inventory

The contributor keeps carrying an offered batch until another settler collects it. Free stock pays for work, meals and gifts. Carried stock includes the batch for pack space, load and ownership. [Construction](../Source/Genisis/Construction/Inventory.inl) still accounts for stand reservations, transit and installed boards. The pack cannot offer those boards, upgrade supplies already in use or fitted materials.

The simulation accepts stable resident IDs. A contributor names permitted recipients, a recipient reserves the whole batch and the two must meet for collection. Collection checks consent, capacity and the specific claim again. An owner may revoke the offer. An uncollected offer returns after 60 world seconds. Spoiled food is discarded. An existing food gift makes an immediate transfer after its social checks.

## Reproduce

Run `./Tools/Check.ps1`. The [inventory fixture](../Tools/InventoryTest.cpp) exercises these cases.

| Case | Expected observation |
| --- | --- |
| #23 AC1 | Two permitted recipients compete for a single oak stick. The second claim fails and the owner cannot spend the reserved stick on joinery. |
| #23 AC2 | A stand falls from six units to five. One stick moves from the gatherer to a recipient, then joinery consumes it. Reload before and after the handoff preserves oak provenance, construction deliveries and fittings. |
| #23 AC3 | Wrong, missing, distant and full recipients leave stock untouched. An unauthorized actor cannot claim the batch. Withdrawing consent blocks collection. |

The replay starts with a live reservation and runs through timeout. A historical projection returns pending goods to their contributor in the exported copy. Restoring an invalid claimant or unrelated species record must leave the running camp intact.
