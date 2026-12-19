# Metro 2033 Redux VR Beta 10

## Controls

- **Trolley Combat** now follows the direction of both hands together. Look around freely while keeping your hands still. The turn stick takes priority. In **Controls**, turn off **Trolley Body Turn** for stick-only steering. **Trolley Turn Sensitivity** defaults to 100% for immediate response. Lower values smooth the same turn. **Trolley Stick Speed** is separate.
- The mounted view stays centered horizontally during body turns. Vertical movement still works. Returning to the game and recentering should keep the seat facing its previous direction.
- Press, hold or tap either grip for scripted Grip prompts. Equipment grabs and choices tied to a specific hand keep their own controls.
- Manual reloads use **Grip** by default. For trigger grabs, enable **Reload → Trigger Reload Grabs**. This affects both magazine removal and supply grabs. If the stick click ejects a magazine but Grip does nothing, check that setting.
- The launcher has a **Skip intro** option. In-game tips and control diagrams reflect the new controls.

## Fit and equipment

- **World Scale** now changes how large the surroundings look. If you adjusted it previously, start at **1.00 X**. Under **Picture**, use **Hand Size** and **Gun Size** separately or move both together with **Hand and Gun Size**. The linked slider preserves their difference.
- The standard Kalash is 12% larger and the Tikhar is 10% smaller at the same gun setting. The AKSU and Kalash 2012 keep their previous sizes. Large differences between hand and gun sizes can leave gaps or overlap.
- Equipment and backpack grabs follow the visible items across scale changes. When eligible items overlap, the closer one wins. Fixed a first-use charger failure after loading.
- Hold Grip at your face with either free hand and pull about 9 cm. The mask comes away facing you. Keep holding to carry it, bring it back to put it on or release to stow it.
- The throwing knife count sits on the handle or empty holder. Fixed duplicate arms during the D6 folder scene in Archives.

## Checkpoints and troubleshooting

- Loading a checkpoint clears stored lean that could leave the view displaced. The falling train in Lost Tunnels can still be tricky. One player got through by crouching and walking through the car before jumping. Recenter if the view is displaced after dying.
- For crash investigation, the mod can save recent events and an additional private dump locally. The launcher excludes both from **Send Logs**. See the included README for filenames, privacy and removal.
- Checkpoint crashes remain under investigation. Desktop mirror cropping and ultrawide checks remain open.

## Installation

Use the included README for installation, manual setup and removal. Beta 9 installer-managed copies can use the launcher's update option once the release is available. For a ZIP update, close Metro and its launcher, extract everything, run the new Uninstall.cmd, keep settings, then run Install.cmd. For an existing manual installation, follow the previous version's manual removal instructions first.
