# Shoot Killers .V1

**Criado por:** Rodrigo Perez Mattiolli  
*Trabalho 3D de Computação Gráfica, professor Thiago Oliveira dos Santos*  
*Departamento de Informática - UFES*

**Desenvolvido em:** C++ - OpenGL e GLUT

---

## 📖 Descrição

O jogo consiste em um FPS Player vs Player, ambos iniciando com 03 vidas. Aquele que acabar com todas as vidas do adversário primeiro, ganha.

## 🏟️ Especificações da Arena

A arena é importada de um arquivo SVG, permitindo inúmeras opções de cenário para o jogo. Porém, é necessário respeitar algumas regras:

- A arena no arquivo SVG sempre deverá ter a cor azul;
- Obstáculos sempre círculos pretos;
- Personagens sempre um vermelho e outro verde.

Para modificar texturas, basta incluir na pasta do jogo arquivos Bitmap de 24 bits, salvos como:
- `grass.bmp` (para textura no chão da arena)
- `bricks.bmp` (para textura nos obstáculos)
- `background.bmp` (para background da arena)

## ⚙️ Instalação e Execução

Para instalar, tenha um ambiente Linux com Make disponível. Rode o seguinte comando:

```bash
make all
```

Isso criará o arquivo `trabalhocg`. Para iniciar o jogo, rode:

```bash
./trabalhocg nome_arquivo.svg
```

## 🎮 Controles do Jogo

### Jogador 1 - Verde
| Ação              | Comando          |
|-------------------|------------------|
| Mover para frente | W                |
| Mover para trás   | S                |
| Mover para lado direito | D            |
| Mover para lado esquerdo | A          |
| Pular             | X                |
| Atirar            | Botão esquerdo do mouse |
| Mirar             | Mouse            |

### Jogador 2 - Vermelho
| Ação              | Comando          |
|-------------------|------------------|
| Mover para frente | Seta para cima   |
| Mover para trás   | Seta para baixo  |
| Mover para lado direito | Seta para direita |
| Mover para lado esquerdo | Seta para esquerda |
| Pular             | . (Ponto)        |
| Atirar            | M                |
| Mirar             | 8 e 2            |

### Controles Gerais
| Ação              | Comando          |
|-------------------|------------------|
| Modo noturno      | N                |
| Pause             | P                |
| Visão em 1ª pessoa| V                |
| Visão em 3ª pessoa| B                |
| Zoom 3ª pessoa    | + e -            |
| Rodar câmera      | Botão direito do mouse |
| Restart           | R                |
| Exit              | ESC              | 