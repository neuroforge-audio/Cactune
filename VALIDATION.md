# Validation locale — 7 novembre 2026

Version 0.1.0, Linux x86_64, GCC 14.2, CMake 3.31.6, JUCE local 9.0.5, Release.

## Résultats obtenus

- Compilation CMake + Unix Makefiles : VST3, Standalone et deux exécutables de tests construits. Ninja est absent ; le générateur Ninja est documenté, pas exécuté ici.
- `ctest --test-dir build --output-on-failure` : **2/2 suites réussies**.
- Suite DSP : **1 998 489 vérifications** lors du rendu avec capture ; MIDI/fréquence, formants, oscillateurs, stabilité numérique, glide, délai et profondeur du vibrato, enveloppe, sustain, mono, polyphonie/vol de voix, Panic, presets utilisateur/usine, restauration APVTS, précision de l'arrivée de note et silence après release.
- Instrumentation Linux : zéro allocation détectée par les interceptions de `new`, `malloc`, `calloc`, `realloc` dans les 100 blocs audio instrumentés, avec entrée SysEx ignorée et pitch bend. Cela couvre le scénario testé, pas une preuve exhaustive sur tous les hôtes.
- Matrice DSP : 44 100 / 48 000 / 96 000 Hz × buffers 64 / 128 / 256 / 512 / 1024.
- Hôte VST3 natif : `dlopen`, ModuleEntry, factory, instanciation, bus audio/MIDI, note on/off, rendu fini/borné et silence après release. Les mêmes 15 combinaisons ont réussi sur le véritable `.so` généré.
- Standalone : lancement réel sous Xvfb hors du bac à sable (les sockets X11 étaient bloqués dans celui-ci), fenêtre CACTUNE trouvée, application toujours active après démarrage, capture inspectée.
- Installation CMake : bundle copié avec succès vers `/tmp/cactune-install/CACTUNE.vst3`. Aucune installation dans `~/.vst3` n'a été effectuée par cette tâche.
- Capture de l'éditeur inspectée : formatage numérique, unités, caractères et disposition corrigés. Capture de la vraie fenêtre Standalone inspectée également.

## Artefacts

Consulter `build/artifacts-Release.txt` pour les chemins résolus par CMake.

- `build/Cactune_artefacts/Release/VST3/CACTUNE.vst3`
- `build/Cactune_artefacts/Release/Standalone/CACTUNE`
- `build/demo.wav` : douze secondes, PCM 16 bits mono, 48 kHz, phrase MIDI avec changements de voyelles.
- `build/preview.png` : capture hors ligne de l'éditeur.
- `build/standalone.png` : capture de l'application lancée dans Xvfb.

## Limites et vérifications restantes

La validation native VST3 ne remplace pas pluginval ni un DAW. `pluginval` était absent. Le scan dans un DAW, une sauvegarde/réouverture de session dans ce DAW, l'entrée MIDI matérielle et la sortie vers un périphérique audio réel n'ont pas été vérifiés. Aucun test d'écoute humaine n'a été réalisé.

La sortie stéréo est dual mono. La saturation n'est pas suréchantillonnée. Les animations sont procédurales simples. Le nom du preset n'est pas sauvegardé avec les paramètres DAW. Le chemin de récupération JUCE 8.0.6 via FetchContent n'a pas été exécuté ; seule la version locale JUCE 9.0.5 a été compilée. Cette livraison constitue une première version fonctionnelle, pas une certification prête à distribuer publiquement.

## Correctif du clavier ordinateur

Le clavier JUCE avait son focus explicitement désactivé et le VST3 ne déclarait pas son besoin de recevoir les touches. Le focus est maintenant activé, les événements clavier de l'éditeur sont transmis au clavier musical, et les champs de texte sont exclus. La perte de focus relâche les notes. La base du clavier ordinateur est MIDI 60 (touche A).

Validation après recompilation du Standalone et du VST3 :

- `ctest --test-dir build --output-on-failure` : 2/2 suites réussies.
- `python3 Tests/computer_keyboard_test.py`, exécuté sous Xvfb hors du bac à sable : événements X11 A enfoncé/relâché puis S enfoncé/changement de fenêtre. Deux déclenchements et deux extinctions constatés ; sortie audio non nulle (crête 0,116836), aucune voix active à la fin.
- Le test utilise le véritable éditeur avec un rendu audio hors ligne, sans dépendre d'une carte son.

## Interface du cactus chanteur de référence

Le personnage vectoriel initial est remplacé par huit couches texturées, générées avec l'outil imagegen intégré à partir de la référence fournie, sur un décor de désert. Le résultat est une interprétation proche de la référence, pas une reproduction pixel à pixel ni un modèle 3D temps réel. Les PNG finaux et les prompts sont documentés dans `Assets/ARTWORK.md`.

Mouvements adaptés : bouche indépendante modulée par enveloppe, ouverture et voyelle ; corps élastique suivant le vibrato audio et le pitch bend ; sombrero avec ressort amorti ; bras et maraca réactifs au chant et à la polyphonie ; clignement ; épines élastiques. Pot et micro restent ancrés dans le décor. Le sommet du chapeau est maintenu à l'intérieur du cadre aux valeurs extrêmes. Les coordonnées des gestes suivent le redimensionnement et la transformation du corps.

Les deux images sont embarquées dans les binaires par `juce_add_binary_data`. Décodage et découpage de l'atlas s'effectuent sur le thread graphique. Aucun changement des identifiants de paramètres ni du moteur audio.

Validation finale :

- Build Release du VST3 et du Standalone réussi.
- CTest : **2/2 suites réussies**.
- Test DSP avec capture : **1 998 499 vérifications**. Dix nouvelles vérifications couvrent bouche, épines, pot, arrosoir, redimensionnement, fermeture de la bouche et stabilité du ressort du sombrero.
- Test X11 réel : deux déclenchements, deux extinctions, sortie audio non nulle, zéro voix active à la fin. Captures prises pendant la première note et après relâchement. Le délai du probe graphique est porté à cinq secondes pour laisser le temps aux captures.
- Standalone lancé sous Xvfb, fenêtre trouvée et capture inspectée.
- Bundle installé avec succès dans `/tmp/cactune-install`, images comprises dans le binaire.
- Aperçus finaux inspectés : `build/cactus-singer-preview.png`, `build/cactus-singer-playing.png`, `build/cactus-singer-idle.png`. `build/preview.png` et `build/standalone.png` sont actualisés.

Les limites de validation DAW/pluginval décrites précédemment restent applicables.

## Correction du placement du sombrero

Le sombrero est dessiné derrière le front, avec un pivot au point de contact de la tête et une rotation indépendante limitée à ±0,012 radian. Il suit toujours la transformation du corps. Le haut du visage et les sourcils restent visibles.

VST3 et Standalone recompilés ; 2/2 suites CTest et le test clavier X11 réussis. Captures au repos et pendant le chant inspectées. Aperçu : `build/hat-corrected-preview.png`.
