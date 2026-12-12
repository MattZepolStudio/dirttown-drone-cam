# Drone Cam — Dirt Town

**[English](#english) · [Français](#français)**

A camera drone for Dirt Town's camera tool, with realistic flight physics, a stabilized mode and an FPV mode. It shows the game's own panel style and follows the game language.

![Drone Cam](docs/banner.jpg)

<!-- More screenshots: put images in docs/ and add them here, e.g. ![Drone panel](docs/panel.png) -->

---

## English

### What it does

- Take out the **camera** (belt slot 8) and launch a drone from it. The view flies away from your character, and the character stays still.
- **Stabilized mode** (default) flies like a camera drone. It accelerates and brakes smoothly, banks into its moves, drifts in light gusts of wind and holds its position.
- **FPV mode** (acro) flies like a racing drone. Thrust follows the drone's tilt, you manage gravity yourself, and flips are possible.
- The camera panel turns into a **DRONE** panel in the game's own style. It shows altitude, ground level, height above ground and speed. Green status rows show the active mode and fast mode.
- **Photos from the drone**: RB or P saves what the drone sees, like the game's own camera, into `Pictures\Dirt Town`. The character doesn't move, and a game notification confirms each photo.
- The drone never goes below the ground.
- Works with **keyboard and mouse** and with an **Xbox controller**. Change the drone's keys and buttons in the game's own **Settings → Controls**, in a DRONE section.
- Text in 14 languages, following the game's language setting.

### Requirements

- Dirt Town, **Steam build 27290801** (current) or 27184849. On any other build, the mod turns itself off and the game runs normally.
- **One** of these mod loaders (they can't be installed together):
  - RaresKeY's **Dirt Town mod loader**, v0.6.9 or later: **<https://github.com/RaresKeY/dirt-town-mods/releases>**
  - veilednet's **Dirt Town Mod Loader**, v2.4.0 or later: **<https://github.com/veilednet/DirtTownModLoader/releases>**

### Install

Download the zip that matches your loader from the [Releases](../../releases) page, or from **[Nexus Mods](https://www.nexusmods.com/dirttown/mods/211)**. Don't unzip it. Close the game first.

**RaresKeY's loader:** `drone-cam-<version>-b27290801-RaresKeY-loader.zip`
1. Open the mod loader → **Import Mod ZIP** → choose the zip.
2. Tick **Drone Cam** → **Apply to Steam**, then start the game from Steam.
3. To uninstall, untick Drone Cam and **Apply to Steam** again.

**veilednet's Dirt Town Mod Loader:** `drone-cam-<version>-b27290801-DirtTownModLoader.zip`
1. Drop the zip into `Dirt Town\mods\`, then start the game.
2. To turn it off, put `_` in front of the zip's name, or delete it.

### Controls

These are the default keys. To change them, open the game's **Settings → Controls** and scroll to the **DRONE** section, after PHOTO MODE. Click a binding, then press a key or a button (or a combination, like L3 + R3). Esc cancels, Delete clears, and the round arrow restores the default. Your keys are saved in `%APPDATA%\Dirt Town\drone_cam.ini`.

Hold the camera (slot 8), then:

| Action | Keyboard | Xbox controller |
|---|---|---|
| Launch / land the drone | **F7** | **L3 + R3** (click both sticks) |
| Switch stabilized ↔ FPV | **F3** | **View** |
| Take a photo | **P** | **RB** |
| Hide / show HUD (the game's own toggle) | **H** | **D-pad up** |

**Stabilized mode**

| Action | Keyboard | Xbox controller |
|---|---|---|
| Move | Your walk keys (WASD / ZQSD) | Left stick |
| Up / down | Space / Left Ctrl | RT / LT (analog) |
| Fast | Shift | L3 |
| Look | Mouse | Right stick |

**FPV mode**

| Action | Keyboard | Xbox controller |
|---|---|---|
| Throttle | Space / Left Ctrl (raise / lower, it stays set) | RT (hover ≈ 31 %) |
| Pitch / roll | Walk keys (WASD / ZQSD) | Right stick |
| Yaw | Q / E (A / E on AZERTY) | Left stick, left/right |

While the drone flies, the game doesn't receive the drone's keys and buttons, so the character doesn't walk, jump or switch tools. If you hid the HUD during the flight, it comes back when you land.

### Known limits

- The drone's keys don't follow the game's walking keys: change them in the DRONE section. Sticks and triggers can't be changed. The DRONE section is set with the mouse. It only appears on build 27290801; on 27184849, the keys saved in `drone_cam.ini` still apply.
- Supports only the game builds listed in Requirements. After a game update, the mod stays off until a new version is released.
- Multiplayer is untested. The mod only changes your own view, so other players don't need it and don't see a drone. They see your character standing still with the camera.

### Build from source

You need Visual Studio 2022 with *Desktop development with C++*.

```powershell
git clone https://github.com/RaresKeY/dirt-town-mods third_party/dirt-town-mods   # SDK header dt_mod_api.h
.\build.ps1 -Package      # -> dist\drone_cam.dll + one zip per loader
```

The game addresses used by the mod (RVAs for builds 27184849 and 27290801) are in the `kBuilds` table at the top of [`src/drone_cam.cpp`](src/drone_cam.cpp).

### Credits

- **RaresKeY**, for the Dirt Town mod loader and SDK. Some addresses (the ImGui render hook, keyboard reading and drawing functions) come from the loader's *ingame-control* mod.
- **veilednet**, for Dirt Town Mod Loader and its `HookCall` API. `include/modloader.h` is theirs (MIT, see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)).
- Drone Cam by **MattZepolStudio**.

Drone Cam is a fan-made mod. It isn't affiliated with or endorsed by the developers of Dirt Town.

### License

[MIT](LICENSE)

---

## Français

### Ce que fait le mod

- Sors l'**appareil photo** (emplacement 8 de la ceinture) et fais décoller un drone. La vue s'envole et le personnage reste immobile.
- **Mode stabilisé** (par défaut), comme un drone photo. Il accélère et freine en douceur, s'incline dans ses déplacements, dérive un peu avec le vent et tient sa position.
- **Mode FPV** (acro), comme un drone de course. La poussée suit l'inclinaison du drone, tu gères toi-même la gravité, et les flips sont possibles.
- Le panneau de l'appareil photo devient un panneau **DRONE**, dans le style du jeu. Il affiche l'altitude, le niveau du sol, la hauteur au-dessus du sol et la vitesse. Des lignes vertes indiquent le mode actif et le mode rapide.
- **Photos depuis le drone** : RB ou P enregistre ce que voit le drone, comme l'appareil photo du jeu, dans `Images\Dirt Town`. Le personnage ne bouge pas, et une notification du jeu confirme chaque photo.
- Le drone ne passe jamais sous le sol.
- Fonctionne au **clavier et à la souris** et à la **manette Xbox**. Les touches et boutons du drone se changent dans **Paramètres → Commandes** du jeu, dans une section DRONE.
- Textes en 14 langues, selon la langue choisie dans le jeu.

### Prérequis

- Dirt Town, **build Steam 27290801** (actuel) ou 27184849. Sur un autre build, le mod se désactive tout seul et le jeu fonctionne normalement.
- **Un** de ces mod loaders (ils ne peuvent pas être installés ensemble) :
  - le **mod loader Dirt Town** de RaresKeY, version 0.6.9 ou plus récente : **<https://github.com/RaresKeY/dirt-town-mods/releases>**
  - le **Dirt Town Mod Loader** de veilednet, version 2.4.0 ou plus récente : **<https://github.com/veilednet/DirtTownModLoader/releases>**

### Installation

Télécharge le zip qui correspond à ton loader dans les [Releases](../../releases), ou sur **[Nexus Mods](https://www.nexusmods.com/dirttown/mods/211)**. Ne le décompresse pas. Ferme d'abord le jeu.

**Loader de RaresKeY :** `drone-cam-<version>-b27290801-RaresKeY-loader.zip`
1. Ouvre le mod loader → **Import Mod ZIP** → choisis le zip.
2. Coche **Drone Cam** → **Apply to Steam**, puis lance le jeu depuis Steam.
3. Pour désinstaller, décoche Drone Cam puis **Apply to Steam**.

**Dirt Town Mod Loader de veilednet :** `drone-cam-<version>-b27290801-DirtTownModLoader.zip`
1. Dépose le zip dans `Dirt Town\mods\`, puis lance le jeu.
2. Pour le désactiver, mets `_` devant le nom du zip, ou supprime-le.

### Commandes

Voici les touches par défaut. Pour les changer, ouvre **Paramètres → Commandes** dans le jeu et descends jusqu'à la section **DRONE**, après MODE PHOTO. Clique sur une case, puis appuie sur une touche ou un bouton (ou une combinaison, comme L3 + R3). Échap annule, Suppr efface, et la flèche en cercle remet le réglage par défaut. Tes touches sont enregistrées dans `%APPDATA%\Dirt Town\drone_cam.ini`.

Appareil photo en main (emplacement 8), puis :

| Action | Clavier | Manette Xbox |
|---|---|---|
| Faire décoller / ranger le drone | **F7** | **L3 + R3** (clic des deux joysticks) |
| Passer de stabilisé à FPV et inversement | **F3** | **View** |
| Prendre une photo | **P** | **RB** |
| Cacher / afficher le HUD (commande du jeu) | **H** | **Croix haut** |

**Mode stabilisé**

| Action | Clavier | Manette Xbox |
|---|---|---|
| Se déplacer | Touches de marche (ZQSD / WASD) | Joystick gauche |
| Monter / descendre | Espace / Ctrl gauche | RT / LT (progressif) |
| Rapide | Maj | L3 |
| Regarder | Souris | Joystick droit |

**Mode FPV**

| Action | Clavier | Manette Xbox |
|---|---|---|
| Gaz | Espace / Ctrl gauche (monte ou baisse, et reste réglé) | RT (vol stationnaire ≈ 31 %) |
| Tangage / roulis | Touches de marche (ZQSD / WASD) | Joystick droit |
| Lacet (tourner) | A / E (Q / E en QWERTY) | Joystick gauche, gauche/droite |

Pendant le vol, le jeu ne reçoit pas les touches et boutons du drone : le personnage ne marche pas, ne saute pas et ne change pas d'outil. Si tu as caché le HUD pendant le vol, il revient quand tu ranges le drone.

### Limites connues

- Les touches du drone ne suivent pas les touches de marche du jeu : change-les dans la section DRONE. Les joysticks et les gâchettes ne se changent pas. La section DRONE se règle à la souris. Elle n'apparaît que sur le build 27290801 ; sur 27184849, les touches enregistrées dans `drone_cam.ini` s'appliquent quand même.
- Seuls les builds du jeu indiqués dans les prérequis sont pris en charge. Après une mise à jour du jeu, le mod reste désactivé jusqu'à la sortie d'une nouvelle version.
- Le multijoueur n'a pas été testé. Le mod ne change que ta propre vue : les autres joueurs n'en ont pas besoin et ne voient pas de drone. Ils voient ton personnage immobile, l'appareil photo en main.

### Compiler

Il faut Visual Studio 2022 avec *Développement Desktop en C++*.

```powershell
git clone https://github.com/RaresKeY/dirt-town-mods third_party/dirt-town-mods   # en-tête du SDK dt_mod_api.h
.\build.ps1 -Package      # -> dist\drone_cam.dll + one zip per loader
```

Les adresses du jeu utilisées par le mod (RVA pour les builds 27184849 et 27290801) sont dans la table `kBuilds` en tête de [`src/drone_cam.cpp`](src/drone_cam.cpp).

### Crédits

- **RaresKeY**, pour le mod loader Dirt Town et son SDK. Certaines adresses (accroche du rendu ImGui, lecture du clavier et fonctions de dessin) viennent de son mod *ingame-control*.
- **veilednet**, pour Dirt Town Mod Loader et son API `HookCall`. `include/modloader.h` vient de son projet (MIT, voir [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)).
- Drone Cam par **MattZepolStudio**.

Drone Cam est un mod de fan. Il n'est ni affilié aux développeurs de Dirt Town, ni approuvé par eux.

### Licence

[MIT](LICENSE)
