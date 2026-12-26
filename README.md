# xTree

<div align="center">
  <img src="src/0.png" alt="xTree" width="300"/>
  <img src="src/ok.gif" alt="xTree" width="300"/>
</div>

<div align="center">
    <img src="https://img.shields.io/badge/C%2B%2B-single--file-blue?style=flat-square" alt="C++ single file"/>
    <img src="https://img.shields.io/badge/render-nexFrame-brightgreen?style=flat-square" alt="nexFrame based generation"/>
    <img src="https://img.shields.io/badge/license-see%20repo-lightgrey?style=flat-square" alt="license"/>
    <img src="https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black" alt="Linux"/>
    <img src="https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white" alt="macOS"/>
    <img src="https://img.shields.io/badge/Windows-0078D6?style=flat-square&logo=windows&logoColor=white" alt="Windows"/>
</div>

a cross platform transparent ascii x-mas tree cli application and a library for working with it.. c and c++ only..

## why i made it?
i were watching different kind of ascii xmas trees, most were just ai bullshit and i don't wanted that. but almost every other tree was just a simple triangle with a trunk, i wanted to make something more complex and realistic but same time easy to work with..

i saw a transparent tree in a photo and it remind of a tree i saw in life earlier on - light on it reflecting beautifully, so i got my eyes on it..

## how to use it?
in simple words it's

```
clone repo -> scroll below on readme -> execute the commands (3-4) -> then just launch application from anywhere
```

## how to use the library?

```
#include "xTree.cpp"
xTree tree(); // create a tree object and render it in single shot

now helper functios are easy
addLedAtPosition(row, col, color); // add led at position with color
clearAllLeds(); // clear all leds from the tree
render(); // render everything to the terminal
```

## how to build it?

i recomend use the direct vs code and just run it.. why getting head ache of build? it's just a lib.. use it as a lib into main and build main and use #inlcude xTree.cpp into main.cpp and build it.. simple as that..

# cli version
it's older code that i posted on reddit to showcase.. so here is command list below - use it to install and run the cli version of xTree

---
## how to install CLI screen-saver?

the whole CLI screen saver is in demoCodes/main.cpp, so if you want to edit something - go there and edit it, then recompile it.
it's most customizable version i can get to make till now.

<img src="src/ok.gif" alt="xTree"/>

**how to activate it**: xTree

**how to close it**: ctrl+c 

---

### for linux and macOS users

execute the following command in your terminal:

```
# 1. From the repo root (where demoCodes/ lives):
chmod +x install.sh
./install.sh          # asks for your password once (installs to /usr/local/bin)

# 2. Load the new alias into your current shell:
source ~/.bashrc      # bash users
# source ~/.zshrc     # zsh users

# 3. Test:
xTree
```

---
### for windows users

as much i understand it support latest windows 10 and 11:

```
REM From repo root (where demoCodes\main.cpp lives) or say the entry point of repo:
install.bat

REM Then open a NEW cmd / PowerShell window (PATH change needs restart)
xTree
```

---