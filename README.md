# Reverse Polish Notation Calculator (RPNC)

This is an add-in based on [this add-in](https://github.com/BenoitP1403/RPN)
by @BenoitP1403. It is designed mainly for the *Casio fx-9860GII (USB POWER
GRAPHIC 2)*, but with slight modifications it should work on other models
as well.

I have wanted to own an RPN calculator for a while now. Not too long ago I got
my hands on these two old Casio calculators. As soon as I found out that
I could make by own add-ins for them, I started this project.

Generative AI was used to create the Nix flake, as I did not want to spend too
much time just setting up my development environment. Other than that, no
generative AI was used for the coding.

# Commands

Enter the development shell for most of the following commands:
```bash
nix develop
```
Note that this usually takes a while the first time, as the Planèt Casio Git
servers are quite slow, and some of the builds take some time.

To build the application:
```bash
nix build -L
```

To send the file to the calculator:
```bash
sudo p7 send -f ./result/RPNC.g1a
```
Before this, make sure that the calculator is in receiving mode.

To get a nice overview of available bindings:
```bash
nvim $GINT_HEADERS
```

# Resources

  - [Planèt Casio](https://www.planet-casio.com/Fr)
  - [`BenoitP1403/RPN`](https://github.com/BenoitP1403/RPN)
  - [Font: Kirby Super Star Spring Breeze](https://fontstruct.com/fontstructions/show/2978273/kirby-super-star-spring-breeze)
  - [Cahute](https://github.com/cahute/cahute)
  - [Piskel](https://www.piskelapp.com/)

## Games

Just for your and my convenience.

  - [Wolfenstein](https://www.planet-casio.com/Fr/programmes/programme1967-last-wolfenstein-3d-kelli-jeux-add-ins.html)
  - [2048 Delux](https://www.planet-casio.com/Fr/programmes/programme2597-last-2048-delux-kirafi-jeux-add-ins.html)

## AI Chats

  - [Gemini](https://share.gemini.google/nLKH8GqwKgpa)
  - [Gemini](https://share.gemini.google/tyAAkOXeQO6x)
  - [Gemini](https://share.gemini.google/TWDx5rQ0NLuA)
