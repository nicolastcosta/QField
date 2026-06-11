# Ambiente Android no Windows

Este guia descreve como montar o ambiente usado para desenvolver, compilar,
executar e depurar o QField Android pelo VS Code no Windows.

O fluxo foi preparado para um emulador Android `x86_64`, build em
`C:\qfb\x64` e aplicativo de debug `ch.opengis.qfield_debug`.

## Ferramentas necessarias

Instale:

- Git;
- Visual Studio Code;
- CMake;
- Visual Studio Build Tools com as ferramentas C++;
- Android Studio;
- Android SDK Platform 36;
- Android SDK Build-Tools 36.0.0;
- Android SDK Command-line Tools;
- Android Emulator;
- Android NDK 29.0.14206865;
- CMake 3.31.6 pelo SDK Manager;
- Ninja;
- JDK incluido no Android Studio.

No VS Code, instale as extensoes recomendadas quando o editor solicitar. A
extensao principal para o debug nativo e a `CodeLLDB`.

## Clonar o repositorio

Abra o PowerShell:

```powershell
New-Item -ItemType Directory -Force C:\Users\$env:USERNAME\source\repos
Set-Location C:\Users\$env:USERNAME\source\repos
git clone <URL_DO_SEU_FORK> QField
Set-Location QField
git switch codex/new-app-base
```

Para criar uma base nova diretamente do projeto original, use:

```powershell
git clone https://github.com/opengisch/QField.git QField
Set-Location QField
git switch -c codex/new-app-base
```

## Configurar Android Studio

No SDK Manager, confirme a instalacao dos componentes listados acima.

No Device Manager, crie um emulador com:

- nome: `QField_Pixel_9_API_36`;
- arquitetura: `x86_64`;
- API: 36.

Os arquivos em `.vscode` esperam o SDK em
`%LOCALAPPDATA%\Android\Sdk`, que e o local padrao do Android Studio.

## Variaveis de ambiente

Execute no PowerShell antes da primeira configuracao:

```powershell
$env:ANDROID_HOME = "$env:LOCALAPPDATA\Android\Sdk"
$env:ANDROID_SDK_ROOT = $env:ANDROID_HOME
$env:ANDROID_NDK_HOME = "$env:ANDROID_HOME\ndk\29.0.14206865"
$env:JAVA_HOME = "C:\Program Files\Android\Android Studio\jbr"
$env:Path = "C:\Program Files\CMake\bin;$env:ANDROID_HOME\platform-tools;$env:ANDROID_HOME\emulator;$env:JAVA_HOME\bin;$env:Path"
```

O VS Code tambem define essas variaveis nos terminais e tarefas do workspace.

## Configurar e compilar

Use um caminho de build curto para evitar problemas de limite de caminho:

```powershell
Set-Location C:\Users\$env:USERNAME\source\repos\QField

cmake.exe -S . -B C:\qfb\x64 -G Ninja `
  -D VCPKG_TARGET_TRIPLET=x64-android `
  -D ANDROID_NDK_VERSION=29.0.14206865 `
  -D ANDROID_SDK_ROOT="$env:ANDROID_SDK_ROOT" `
  -D ANDROID_TARGET_PLATFORM=35 `
  -D ANDROID_BUILD_TOOLS_VERSION=36.0.0

cmake.exe --build C:\qfb\x64 --target qfield_make_apk
```

A primeira compilacao baixa e compila muitas dependencias e pode demorar
bastante. O APK gerado fica em:

```text
C:\qfb\x64\src\app\android-build\qfield.apk
```

## Abrir e executar pelo VS Code

Abra o repositorio:

```powershell
code C:\Users\$env:USERNAME\source\repos\QField
```

Use `Terminal > Run Task`:

- `QField: Start Emulator`: inicia o emulador;
- `QField: Build APK`: compila o APK;
- `QField: Build + Install + Launch`: compila, instala e abre o aplicativo;
- `QField: Logcat`: acompanha mensagens do QField e QML.

## Depurar C++ pelo VS Code

Abra `Run and Debug` e use uma destas configuracoes:

- `QField: Build + Install + Launch + Attach C++ (CodeLLDB)`: use depois de
  alterar C++; recompila, instala, abre e conecta o debugger;
- `QField: Attach Only - Running App (CodeLLDB)`: conecta ao QField que ja
  esta aberto, sem recompilar;
- `QField: Attach Only - Break on Cloud Sign In`: conecta e cria um
  breakpoint automatico em `QFieldCloudConnection::login`.

Para um attach manual:

1. Inicie o emulador.
2. Abra o QField de debug.
3. Coloque um breakpoint em uma linha C++.
4. Selecione `QField: Attach Only - Running App (CodeLLDB)`.
5. Pressione `F5`.

Os scripts copiam o `lldb-server` para o aplicativo, conectam pela porta
`5039` e ajustam o endereco real de `libqfield_x86_64.so`. Esse ultimo passo
e necessario por causa do ASLR do Android; sem ele, os breakpoints aparecem
mas nao sao atingidos.

Ao encerrar com `Shift+F5`, o script remove o servidor LLDB e retoma o
processo do QField.

## Breakpoint no login da nuvem

O botao de login QML chama o metodo C++ abaixo:

```text
src/core/qfieldcloud/qfieldcloudconnection.cpp
QFieldCloudConnection::login(QString const&)
```

Um bom local para breakpoint e a linha inicial executavel do metodo. Tambem
e possivel usar a configuracao `QField: Attach Only - Break on Cloud Sign In`.

O CodeLLDB depura C++. Breakpoints colocados diretamente em arquivos `.qml`
nao sao suportados por esse fluxo. Para observar QML, use a tarefa
`QField: Logcat` e mensagens como `console.log()`.

## Comandos uteis

```powershell
adb devices
adb shell pidof ch.opengis.qfield_debug
adb install -r C:\qfb\x64\src\app\android-build\qfield.apk
adb shell am start -n ch.opengis.qfield_debug/.QFieldActivity
adb logcat
```

Se `adb` ou `cmake` nao forem reconhecidos, abra um novo terminal integrado
do VS Code ou execute novamente o bloco de variaveis de ambiente.

## Solucao de problemas

### `Failed to connect to 127.0.0.1:5039`

Encerre o debug com `Shift+F5` e inicie novamente. A tarefa de attach limpa
servidores e redirecionamentos antigos antes de criar a nova sessao.

### `Connection shut down by remote side`

Execute a tarefa `QField: Cleanup C++ Debug`, confirme que o aplicativo esta
aberto e tente o attach novamente.

### O breakpoint nao para

Confirme que:

- o APK foi recompilado e reinstalado depois da alteracao;
- o breakpoint esta em codigo C++, nao em QML;
- o circulo do breakpoint aparece preenchido durante o debug;
- a saida da tarefa informa `Simbolos QField preparados`;
- o emulador e o APK usam a arquitetura `x86_64`.

### O debugger abre codigo assembly

Isso acontece quando o processo para dentro de uma biblioteca Android sem
simbolos locais. Pressione `F5` para continuar ate um breakpoint do QField.
