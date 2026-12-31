# Regional fruit

Each Blender 5.3.1 file contains a plant and a separate crop sharing a ground pivot. Woody plants also have a matching cut stump displayed off to the side. The exporter resets its position before writing FBX. Work in centimetres and preserve the Paint corner colours. The game places the crop only while the simulation reports ripe stock. The fruit count on a mesh is illustrative.

From a checkout with GenisisEditor built, run `./Tools/Ecology/Orchard/Assets.ps1` to export the saved scenes and import only the orchard packages into Unreal 5.9.0. The command reopens each package to check its material, vertex colours, pivot bounds, UVs and three levels of detail. Use `-ReadBack` for verification alone or `-BakeOnly -Preview` for four views in `Saved/Ecology/Orchard`. Select one plant with `-Species Apple`.

Use `-Generate` only to replace selected editable scenes from the generators. This discards manual changes. The scripts use the existing Lakeside forms and leaves, with local seeds for each plant. The import keeps the existing M_WoodPaint and the Riverbank screen sizes. The protected Riverbank and Lakeside generators and packages stay unchanged.
