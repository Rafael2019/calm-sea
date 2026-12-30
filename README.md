# Calm Sea

![A diver swimming up, legs in dark water with a shark, chest already in calm blue water](cover.png)

A small single-player mod for GTA VI, for people who are afraid of deep water.

I wanted the dive missions, but the open sea made my heart race. So this mod takes away what scares: the murk, the animals, and the feeling of being stuck down there. With an early version I cleared three shipwrecks.

*[Português abaixo](#mar-calmo)*

## What it does

- **Clear water.** You see far and bright while diving. It fades in, no sudden change.
- **No animals near you.** Sharks, fish and everything else within 140 m are moved 400 m away, also while you are still on the boat.
- **A way out.** Press `B` and you are back on your boat. With no boat near, you go up to the surface.
- **A menu** with everything in one place: `Ctrl` + `M`, mouse or arrow keys. Each option says what it does. English or Portuguese, with a switch at the top.
- **On and off** whenever you like. Off means the game's own sea, untouched.

![The menu, in English and in Portuguese](images/menu.png)

## Before a sea mission, read this

**If a mission needs a fish, a shark or any other sea animal, it can get stuck while the mod is on.** By default the mod moves every animal away, the ones a mission needs too.

- Mission asks for an animal? Press `Ctrl` + `N` before you start it, and again when you finish.
- Want help and still keep mission animals? In the menu, set **Mission creatures** to *stay*.
- Already stuck? Turn the mod off and restart from the last checkpoint.

I have not tested every mission. If one gets stuck, open an issue with its name.

## Keys

| Key | Where | Does |
|---|---|---|
| `Ctrl` + `M` | anywhere | opens the menu |
| `Ctrl` + `N` | anywhere | turns the mod on or off |
| `B` | in the water | back to the boat |
| `N` | in the water | water: aquarium, clear or normal |

A good first try: stand on your boat, wait a few seconds, dive in shallow water, press `B` once to see that it works. Then go deeper.

## Install

1. You need [ViceHook](https://github.com/0x000NULL/vicehook) 0.16.0 or newer.
2. Put `CalmSea.asi` and `CalmSea.ini` in the `mods` folder, next to `ViceHook.dll`.
3. Start the game. If it is running, reload the mods (`Home`).

To remove it, delete the two files. The mod writes nothing to your save.

## Where it was tested

One PC only, in story mode:

| | |
|---|---|
| Game build | 1.0.2.1 |
| Launcher | VIctory (AMD) v3.2.0 |
| ViceHook | 0.16.0 |

On another game build the water stays as the game made it, and the mod says so in `ViceHook.log`. It was not tested with NVIDIA or with other launchers. If you try it there, open an issue and say how it went, good or bad.

## Good to know

- Scenery stays. The kraken sculpture and the big skeletons are not animals, so the mod cannot move them.
- After a lot of use, an area can stay empty for a while. Go 1 or 2 km away and come back.
- If VISE or another mod already changes the water, the clear water may stay off. The rest still works. `ViceHook.log` says why, on the lines with `[CalmSea]`.
- This is a game mod, not a treatment. Go at your own pace.

## Build

`pip install ziglang`, then `./build.sh`. The whole mod is `src/calmsea.cpp`.

## Credits

- [ViceHook](https://github.com/0x000NULL/vicehook) by Ethan Aldrich (MIT): the plugin host, and where the game applies its visual values.
- [VISE](https://github.com/letilav0/VISE) by letilav0 (MIT): the names of those values and the point of the frame where they can be set.

The code was written with the help of Claude, an AI by Anthropic, and tested in the game by me. The cover picture was made with AI too.

Free, single-player only, no game files inside. Not affiliated with or endorsed by Rockstar Games or Take-Two Interactive. [MIT License](LICENSE).

---

# Mar Calmo

Um mod pequeno pro modo história do GTA VI, pra quem tem medo de fundo do mar.

Eu queria fazer as missões de mergulho, mas o mar aberto me deixava com o coração na boca. Então ele tira o que assusta: a água turva, os bichos e a sensação de ficar preso lá embaixo. Com uma das primeiras versões eu limpei três naufrágios.

- **Água limpa:** dá pra enxergar longe, e ela clareia aos poucos, sem susto.
- **Nenhum bicho perto:** tubarão, peixe e o resto, num raio de 140 m, vão pra 400 m dali. Vale até com você ainda no barco.
- **Uma saída:** `B` te põe de volta no barco. Sem barco por perto, você sobe pra superfície.
- **`Ctrl` + `M`** abre o menu, com mouse ou setas. Cada opção explica o que faz. Ele vem em inglês: pra mudar, clique em **PT** no alto do menu.
- **`Ctrl` + `N`** liga e desliga em qualquer lugar. **`N`**, dentro d'água, troca a água: aquário, clara ou normal.

**Instalar:** precisa do [ViceHook](https://github.com/0x000NULL/vicehook) 0.16.0 ou mais novo. Coloque `CalmSea.asi` e `CalmSea.ini` na pasta `mods`, do lado do `ViceHook.dll`, e abra o jogo (ou aperte `Home` se já estiver aberto). Pra remover, apague os dois. Ele não grava nada no save.

**Antes de uma missão no mar:** se ela depender de peixe, tubarão ou outro bicho, pode travar com o mod ligado, porque de fábrica ele afasta todos, até os da missão.

- A missão pede um bicho? Aperte `Ctrl` + `N` antes de começar e de novo quando terminar.
- Quer a ajuda sem mexer nos bichos da missão? No menu, ponha **Criaturas de missão** em *ficam*.
- Já travou? Desligue o mod e recomece do último checkpoint.

Não testei todas as missões. Se alguma travar, abra uma issue com o nome dela.

**Onde foi testado:** num PC só, no modo história, com o jogo na versão 1.0.2.1, VIctory (AMD) v3.2.0 e ViceHook 0.16.0. Em outra versão do jogo a água fica normal. Não testei com NVIDIA nem com outros launchers: se você testar, abra uma issue e conte como foi.

**Bom saber:** cenário, como a escultura do kraken e as ossadas, continua lá.
