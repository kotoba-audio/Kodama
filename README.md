# Kodama

Delay stéréo / ping-pong en VST3 (et AU / Standalone) par **Kotoba Audio**.

Kodama répète le signal en écho, en stéréo ou en ping-pong (les répétitions alternent entre la gauche et la droite). Le temps se règle librement en millisecondes ou se cale sur le tempo de l'hôte. La boucle de réinjection passe par un filtre passe-bas (**Tone**), un passe-haut fixe à 60 Hz et une saturation douce : à 100 % de feedback, l'écho tourne indéfiniment sans saturer brutalement. Un changement de temps glisse comme sur une bande magnétique.

- Entrée stéréo ou mono (le mono est dupliqué sur les deux côtés), sortie stéréo.
- Latence : 0 échantillon.
- Sans tempo fourni par l'hôte (ou en Standalone), la synchronisation prend 120 BPM.

L'algorithme est celui du delay du synthé [Nami](https://github.com/kotoba-audio/Nami), repris sans modification : le traitement est identique échantillon par échantillon.

![Interface de Kodama](docs/interface.png)

## Paramètres

| Paramètre | Plage | Défaut | Rôle |
|---|---|---|---|
| Time | 1 à 2000 ms | 375 ms | Temps de l'écho quand Sync est coupé |
| Sync | Off / On | On | Cale le temps sur le tempo de l'hôte |
| Division | 8 bars … 1/32 (pointées D et triolets T compris) | 1/8 D | Valeur rythmique quand Sync est actif |
| Feedback | 0 à 1 | 0,40 | Quantité réinjectée (1 = écho infini) |
| Ping-Pong | Off / On | On | Les répétitions alternent entre la gauche et la droite |
| Tone | 500 à 20 000 Hz | 8000 Hz | Coupure du passe-bas dans la réinjection |
| Mix | 0 à 1 | 0,30 | Dosage entre le signal sec et l'écho |
| Output | -24 à +12 dB | 0 dB | Gain de sortie |

Le bypass est celui de l'hôte.

## Interface
L'interface suit le design system Kotoba Audio (papier crème, encre, filets, angles droits ; Unageo pour les mots, JetBrains Mono pour les valeurs). Sous le bandeau `KODAMA コダマ`, trois modules numérotés dans l'ordre du signal :
- **01 Time** : sélecteur **Free / Sync**, potard Time et liste **Division**. En Sync, le potard Time est grisé et la liste de divisions s'active (l'inverse en Free).
- **02 Feedback** : potards Feedback et Tone, interrupteur **Ping-pong** (vert quand il est actif).
- **03 Output** : potards Mix et Output.
- **Potards** : glisser verticalement pour régler (Maj pour un réglage fin), molette, flèches du clavier, double-clic (ou Origine) pour revenir à la valeur par défaut. La valeur et son unité s'affichent sous chaque potard.
- **Division** : clic (ou Entrée / Espace) pour ouvrir la liste, molette et flèches pour passer d'une valeur à l'autre.
- Le bouton **About** du bandeau ouvre la page de crédits ; il devient **Close** (ou Échap) pour la refermer.
- La fenêtre est redimensionnable de 75 à 200 % (proportions conservées) et se souvient de sa taille.

![Page de crédits](docs/credits.png)

## Compiler

### Prérequis
- CMake ≥ 3.25, un compilateur C++20 (GCC 11+, Clang 14+, MSVC 2022, Xcode 15+), Ninja recommandé.
- JUCE 8.0.15 et Catch2 sont téléchargés automatiquement par CMake (`FetchContent`).
- Le design system Kotoba Audio (module JUCE `kotoba_ui` et ses polices) est pris dans `../DesignSystem` s'il est présent à côté du dépôt, sinon téléchargé depuis `github.com/kotoba-audio/DesignSystem`. Option `KOTOBA_DESIGN_SYSTEM_DIR` pour un autre chemin.
- **Linux** : dépendances système de JUCE.
  - Debian/Ubuntu :
    ```sh
    sudo apt install libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev \
      libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev \
      libxrender-dev libgtk-3-dev libglu1-mesa-dev mesa-common-dev
    ```
  - Fedora :
    ```sh
    sudo dnf install cmake alsa-lib-devel freetype-devel fontconfig-devel libX11-devel \
      libXcomposite-devel libXcursor-devel libXext-devel libXinerama-devel libXrandr-devel \
      libXrender-devel gtk3-devel mesa-libGL-devel
    ```

### Build
```sh
cmake -S . -B build -G Ninja && cmake --build build
ctest --test-dir build --output-on-failure
```

Pour une version optimisée, ajouter `-DCMAKE_BUILD_TYPE=Release` à la configuration. macOS Universal : ajouter `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"`.

Les binaires sont dans `build/Kodama_artefacts/` (sous-dossier `Release` en mode Release), dans `VST3`, `AU` et `Standalone`.

| Option CMake | Défaut | Rôle |
|---|---|---|
| `KODAMA_BUILD_TESTS` | `ON` | Compile la suite de tests Catch2 |
| `KOTOBA_DESIGN_SYSTEM_DIR` | `../DesignSystem` | Dossier du design system Kotoba Audio |

Les captures `docs/interface.png` et `docs/credits.png` sont produites par les tests : `KODAMA_SNAPSHOT_DIR=/chemin ctest --test-dir build -R Editor` écrit `editor_100.png`, `credits_100.png` (et les variantes 200 % et thème sombre) dans ce dossier.

## Installation
Chaque push sur `main` lance le workflow GitHub Actions *Build VST3*. Il compile le plugin pour Windows, macOS et Linux, puis publie une [release](https://github.com/kotoba-audio/Kodama/releases) `v<version>-build.<n>` (la version vient de `CMakeLists.txt`) avec `Kodama-VST3-Windows-x64.zip`, `Kodama-VST3-macOS-Universal.zip` et `Kodama-VST3-Linux-x64.zip`. Le Launcher Kotoba Audio installe ces releases automatiquement.

À la main : dézipper l'archive et copier le dossier `Kodama.vst3` dans le dossier VST3 du système :
- Windows : `C:\Program Files\Common Files\VST3`
- macOS : `~/Library/Audio/Plug-Ins/VST3`
- Linux : `~/.vst3`

## Licences
- Code : licence MIT, voir `LICENSE`.
- JUCE est sous licence AGPLv3 ou licence commerciale JUCE ; Catch2 (tests uniquement) sous licence Boost 1.0.
- Les polices intégrées (Unageo, JetBrains Mono, Kotoba Kana dérivée de Noto Sans CJK JP) viennent du design system Kotoba Audio et sont sous licence SIL Open Font License 1.1. Voir `fonts/` dans le dépôt DesignSystem.
