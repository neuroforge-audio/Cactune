# CACTUNE

![alt text](image.png)

**CACTUNE** — instrument vocal synthétique en C++ et JUCE, VST3 et Standalone pour Linux x86_64. Aucun échantillon préenregistré, aucun DSP propriétaire.

## Compilation

Dépendances Ubuntu/Kubuntu (à installer si absentes) :

```sh
sudo apt install build-essential cmake ninja-build pkg-config libasound2-dev \
  libfreetype6-dev libfontconfig1-dev libx11-dev libxext-dev libxinerama-dev \
  libxrandr-dev libxcursor-dev libgl1-mesa-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
```

CMake utilise `~/JUCE` s'il existe. Pour une autre installation : `-DJUCE_DIR=/chemin/vers/JUCE`. Sans JUCE local, FetchContent récupère la version **8.0.6**, ce qui nécessite le réseau. Le développement local utilise **JUCE 9.0.5**. Ninja étant absent de cet environnement, le build livré a été compilé avec Unix Makefiles dans `build`. La récupération de JUCE 8 n'a pas été testée ici.

Sans Ninja, utiliser un autre dossier :

```sh
cmake -S . -B build-make -G 'Unix Makefiles' -DCMAKE_BUILD_TYPE=Release
cmake --build build-make --parallel 2
```

Deux tâches simultanées limitent la consommation de mémoire pendant la compilation des gros modules JUCE. CMake est la référence. Le projet Projucer original est conservé et adapté ; régénérer ses exports avant de l'utiliser, les anciens fichiers `Builds/` et `JuceLibraryCode/` sont historiques.

## Binaires et installation

Le fichier `build/artifacts-Release.txt`, généré à partir des propriétés des cibles JUCE/CMake, indique les chemins réels. Avec le build Release local :

- Standalone : `build/Cactune_artefacts/Release/Standalone/CACTUNE`
- Bundle : `build/Cactune_artefacts/Release/VST3/CACTUNE.vst3`
- Binaire VST3 : `build/Cactune_artefacts/Release/VST3/CACTUNE.vst3/Contents/x86_64-linux/CACTUNE.so`

```sh
./build/Cactune_artefacts/Release/Standalone/CACTUNE
cmake --install build --prefix "$HOME/.vst3"
```

Adapter `build` au dossier choisi. L'installation copie le bundle désigné par JUCE, sans supposer le chemin de son binaire interne. Refaire un scan des instruments dans le DAW. Dans le Standalone, sélectionner le périphérique audio et l'entrée MIDI dans les réglages audio. Le clavier à l'écran est également jouable à la souris.

Identité temporaire stable : **Prickly Audio**, fabricant `Prky`, plugin `Cctn`, bundle `audio.prickly.cactune`, version 0.1.0. Ces identifiants devront être conservés pour la compatibilité des sessions ou remplacés avant la première distribution officielle.

## Jouer

- **Bouche** : glisser horizontalement parcourt A → E → I → O → U ; verticalement règle l'intensité des formants. Double-clic : bouche neutre.
- **Épines** : les trois groupes règlent brillance, saturation et pente spectrale. Tirer vers le haut augmente le paramètre.
- **Corps** : glisser latéralement règle la profondeur du vibrato.
- **Pot** : glisser verticalement règle la résonance et horizontalement le mix. Maintenir Shift au début du geste remplace le mix par la fréquence centrale.
- **Arrosoir** : maintenir le clic pour arroser ; relâcher ramène Water à zéro. L'eau augmente le glide, adoucit le vibrato et ralentit le morphing. Le paramètre Water peut aussi être réglé durablement ou automatisé avec son curseur.
- **Voice blend** : mélange continu saw (0), pulse (1), triangle (2), source glottale simplifiée (3).
- **Mono** : priorité à la dernière note, retour à la note encore tenue. Glide Always utilise aussi la dernière hauteur jouée ; Legato glisse seulement lorsque des notes se chevauchent.
- Pitch bend ±2 demi-tons par défaut, plage 1–24 ; Mod Wheel ajoute jusqu'à 100 cents de vibrato, profondeur totale plafonnée à 200 cents. CC64, CC123 et CC120 sont gérés par canal. PANIC éteint toutes les voix et le résonateur.

Les contrôles classiques ont des attachments APVTS. Les gestes du personnage encadrent les changements avec `beginChangeGesture` / `endChangeGesture`. L'ADSR et les paramètres sensibles réagissent à l'automation.

## Presets et sessions

Les douze presets d'usine se sélectionnent dans la barre supérieure. Leurs valeurs sont définies en XML lisible dans `Source/Presets/PresetManager.cpp` ; les paramètres non spécifiés reviennent aux valeurs par défaut. Save / Load enregistrent et chargent des fichiers XML `.cactune`, hors du thread audio. Les fichiers utilisateur sont validés avant chargement.

L'état complet APVTS est sérialisé pour les sessions DAW. Le nom affiché du preset est indicatif et n'est pas enregistré dans cet état ; à la réouverture, les réglages sonores restaurés font foi. Les presets d'usine sont sélectionnés dans l'éditeur, pas par messages MIDI Program Change.

## Architecture et temps réel

- `PluginProcessor` : bus mono/stéréo sans entrée audio, paramètres APVTS, événements MIDI aux positions d'échantillons, état et communication atomique vers l'interface.
- `DSP/CactuneEngine.h` : huit voix en tableau fixe, gestion MIDI et mono, enveloppes JUCE ADSR, glide, vibrato et pot. Vol de voix avec transition de 64 échantillons.
- `DSP/VocalOscillator.h` : saw/pulse PolyBLEP, triangle intégré et source glottale harmonique.
- `DSP/FormantFilter.h` : trois bandpass à variables d'état, interpolation des cinq voyelles, formant nasal. Coefficients recalculés tous les 32 échantillons, fréquences limitées selon Nyquist.
- `UI/` : assemblage des huit couches du personnage, décor embarqué, timer graphique 40 Hz, ressorts et gestes souris ; aucune animation dans le moteur sonore. `Assets/ARTWORK.md` décrit les images et les prompts utilisés.
- `Presets/` : chargements et sauvegardes sur le thread de message.

Aucun conteneur extensible, verrou explicite, accès disque ou appel graphique dans `processBlock`. Le clavier graphique transmet les notes via une file SPSC préallouée de 256 événements ; si elle sature, un panic évite une note bloquée. Les SysEx sont ignorés pour éviter leur allocation. Les paramètres DSP sont lus via pointeurs atomiques mis en cache ; les indicateurs sont atomiques. Les contrôles UI doivent rester sur le thread de message. Un `ScopedNoDenormals` protège le traitement.

La sortie stéréo est actuellement **dual mono**. La saturation et le limiteur doux ne sont pas suréchantillonnés : un repliement spectral reste possible avec beaucoup de drive et des notes aiguës. Le personnage utilise des animations procédurales simples ; il n'y a pas de simulation physique avancée des épines. Ce sont des limites de cette première version, pas des fonctions de production validées.

## Tests et rendu hors ligne

```sh
ctest --test-dir build --output-on-failure
./build/CactuneTests_artefacts/Release/CactuneTests demo.wav
# Capture hors ligne de l'éditeur, sans serveur graphique requis ici :
./build/CactuneTests_artefacts/Release/CactuneTests demo.wav preview.png
# Démarrage de la vraie application dans un écran virtuel (Xvfb, xdotool, ImageMagick) :
python3 Tests/standalone_smoke.py
# Régression du clavier ordinateur : événements X11, rendu et perte de focus
python3 Tests/computer_keyboard_test.py
```

Tests : fréquences MIDI, limites du bend, interpolation des formants, oscillateurs et filtres bornés, glide monotone, ADSR et extinction, sustain, priorité mono, All Sound Off, restauration APVTS et rendu des douze presets. Les rendus du processeur vérifient 44,1 / 48 / 96 kHz avec des buffers de 64 / 128 / 256 / 512 / 1024 échantillons. Le WAV de démonstration dure douze secondes. Sous Linux, une instrumentation de `new`, `malloc`, `calloc` et `realloc` vérifie aussi l’absence d’allocations pendant les blocs testés, y compris en présence de SysEx. Une seconde suite charge le binaire VST3 via son interface native et vérifie ses bus, ses notes MIDI, son rendu et son extinction dans les quinze combinaisons fréquence/buffer. Le test Standalone utilise le dossier `build` par défaut et nécessite l’autorisation de créer un socket X11.

Si pluginval est installé :

```sh
pluginval --strictness-level 5 --validate build/Cactune_artefacts/Release/VST3/CACTUNE.vst3
```

Le démarrage réel du Standalone et son affichage ont été vérifiés sous Xvfb. La reconnaissance et la restauration dans un véritable DAW doivent être vérifiées sur la station cible. `pluginval` n’est pas installé dans cet environnement. Les tests hors ligne ne remplacent ni cette vérification ni une validation pluginval.

## Distribution

Le choix d'une licence pour le code CACTUNE reste à faire par l'auteur. Vérifier les conditions de la version de JUCE réellement utilisée et les notices de ses dépendances avant toute distribution publique. Aucun droit de marque n'est revendiqué sur le nom d'éditeur temporaire.
