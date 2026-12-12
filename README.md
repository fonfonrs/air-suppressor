# Air Exciter

Plugin VST3 de código aberto (MIT) para dar brilho às altas frequências.

Controles:
- **Mid Air**: realce suave de 4 kHz (até +6 dB).
- **High Air**: prateleira de altas em 10 kHz (até +6 dB) e excitador paralelo com harmônicos, que aumenta conforme o controle sobe.

Escrito do zero com JUCE. Não contém código de nenhum produto proprietário.

## Compilar (Windows ou macOS)

Pré-requisitos: CMake 3.22+, compilador C++17 (Visual Studio 2022 ou Xcode) e Git.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

O plugin fica em `build/AirExciter_artefacts/Release/VST3/Air Exciter.vst3`.
Copie a pasta para o diretório de VST3 do seu sistema:
- Windows: `C:\Program Files\Common Files\VST3\`
- macOS: `~/Library/Audio/Plug-Ins/VST3/`

## Observações
- Não use o nome "Fresh Air" nem marcas da Slate Digital para distribuir a versão derivada.
- Testado apenas na compilação de referência; teste com áudio real antes de usar em projeto.
